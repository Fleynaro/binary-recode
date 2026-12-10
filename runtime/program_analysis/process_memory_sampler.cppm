// Module purpose: Samples backend-process memory during one PSM build span without claiming an allocation cap.
module;

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
// clang-format off
#include <windows.h>
#include <psapi.h>
// clang-format on
#endif

export module recode.runtime.program_analysis.process_memory_sampler;

import recode.observability.telemetry;
import std;

export namespace recode::runtime::program_analysis {

namespace telemetry = recode::observability::telemetry;

/// Coarse whole-program PSM phases used to attribute sampled memory high-water marks.
/// These are deliberately stable, bounded categories rather than per-function labels.
enum class ProcessPsmMemoryStage : std::uint8_t {
    admission,
    source_manifest,
    function_inventory,
    graph_handoff,
    semantic_build_and_snapshot,
    global_memory_transfers,
    memory_state_type_transfers,
    interprocedural_memory_type_transfers,
    derive_use_observations,
    graph_projection_release,
    query_index,
    snapshot_encoding,
    bundle_publication,
    count
};

inline constexpr std::array<std::string_view, static_cast<std::size_t>(ProcessPsmMemoryStage::count)>
    process_psm_memory_stage_names{"admission",
                                   "source_manifest",
                                   "function_inventory",
                                   "graph_handoff",
                                   "semantic_build_and_snapshot",
                                   "global_memory_transfers",
                                   "memory_state_type_transfers",
                                   "interprocedural_memory_type_transfers",
                                   "derive_use_observations",
                                   "graph_projection_release",
                                   "query_index",
                                   "snapshot_encoding",
                                   "bundle_publication"};

/// Keeps monotonic sampled private-growth and working-set high-water marks for each bounded runtime phase.
class ProcessPsmMemoryStagePeaks final {
public:
    /// Records one sample for a phase without retaining a history or allocating memory.
    void observe(ProcessPsmMemoryStage stage, std::uint64_t growth_bytes) noexcept {
        observe(stage, growth_bytes, 0U);
    }

    /// Records sampled process working set and private growth for one bounded phase.
    /// The working-set value is process-wide and absolute; it is not an allocation delta for this phase.
    void observe(ProcessPsmMemoryStage stage, std::uint64_t growth_bytes,
                 std::uint64_t working_set_bytes) noexcept {
        const auto index = static_cast<std::size_t>(stage);
        if (index >= peaks_.size())
            return;
        auto current = peaks_[index].load(std::memory_order_relaxed);
        while (growth_bytes > current &&
               !peaks_[index].compare_exchange_weak(current, growth_bytes, std::memory_order_relaxed)) {
        }
        current = working_set_peaks_[index].load(std::memory_order_relaxed);
        while (working_set_bytes > current &&
               !working_set_peaks_[index].compare_exchange_weak(current, working_set_bytes,
                                                                 std::memory_order_relaxed)) {
        }
    }

    /// Returns the maximum observed process-private growth for one phase.
    [[nodiscard]] std::uint64_t peak_growth_bytes(ProcessPsmMemoryStage stage) const noexcept {
        const auto index = static_cast<std::size_t>(stage);
        return index < peaks_.size() ? peaks_[index].load(std::memory_order_relaxed) : 0U;
    }

    /// Returns the maximum sampled process working set observed during one phase.
    [[nodiscard]] std::uint64_t peak_working_set_bytes(ProcessPsmMemoryStage stage) const noexcept {
        const auto index = static_cast<std::size_t>(stage);
        return index < working_set_peaks_.size() ? working_set_peaks_[index].load(std::memory_order_relaxed) : 0U;
    }

private:
    std::array<std::atomic<std::uint64_t>, static_cast<std::size_t>(ProcessPsmMemoryStage::count)> peaks_{};
    std::array<std::atomic<std::uint64_t>, static_cast<std::size_t>(ProcessPsmMemoryStage::count)>
        working_set_peaks_{};
};

/// Initial runtime envelope for additional process-private memory during the exclusive PSM build stage.
/// This deliberately leaves process baseline and interactive reads outside the reserved growth budget.
inline constexpr std::uint64_t runtime_psm_maximum_private_growth_bytes{6ULL * 1024ULL * 1024ULL * 1024ULL};
/// Available physical memory reserved for the operating system and interactive backend work during a PSM build.
/// The cooperative build ceiling is reduced when the host has less headroom than this reserve plus the configured
/// build envelope; the build is cancelled if a later sample crosses the reserve while analysis is running.
inline constexpr std::uint64_t runtime_psm_minimum_available_physical_reserve_bytes{4ULL * 1024ULL * 1024ULL * 1024ULL};

/// Detached graph projection payload admitted by the current runtime PSM build policy.
/// The sparse 200,000-function fan-in fixture estimates about 0.81 GiB for this payload; 1.5 GiB leaves room for
/// denser real inputs while the separate sampled process-growth envelope still bounds cooperative build admission.
inline constexpr std::uint64_t runtime_psm_maximum_graph_projection_bytes{1536ULL * 1024ULL * 1024ULL};
inline constexpr std::uint64_t runtime_psm_maximum_functions{200000U};
inline constexpr std::uint64_t runtime_psm_maximum_occurrences{100000000U};
inline constexpr std::uint64_t runtime_psm_maximum_work_items{100000000U};

/// Attaches the fixed runtime work envelope to the build span so a completed or partial result is explainable.
/// @param span Active durable PSM build span receiving the admission limits.
inline void annotate_runtime_psm_build_limits(telemetry::Span& span) noexcept {
    try {
        span.attribute("recode.program_analysis.psm_build.maximum_functions",
                       static_cast<std::int64_t>(runtime_psm_maximum_functions));
        span.attribute("recode.program_analysis.psm_build.maximum_graph_projection_bytes",
                       static_cast<std::int64_t>(runtime_psm_maximum_graph_projection_bytes));
        span.attribute("recode.program_analysis.psm_build.minimum_available_physical_reserve_bytes",
                       static_cast<std::int64_t>(runtime_psm_minimum_available_physical_reserve_bytes));
        span.attribute("recode.program_analysis.psm_build.maximum_occurrences",
                       static_cast<std::int64_t>(runtime_psm_maximum_occurrences));
        span.attribute("recode.program_analysis.psm_build.maximum_work_items",
                       static_cast<std::int64_t>(runtime_psm_maximum_work_items));
    } catch (...) {
        // Observability failures must not change the PSM task's admission or publication result.
    }
}

/// One bounded process-wide memory observation in bytes.
struct ProcessMemorySample final {
    std::uint64_t working_set_bytes{};
    std::uint64_t private_bytes{};
    /// Current host-wide available physical memory, or zero when the platform cannot provide the counter.
    std::uint64_t available_physical_bytes{};
};

/// Cooperative ceiling for additional process-private memory consumed by one whole-program PSM stage.
/// This is sampled admission, not allocator accounting: a build can exceed the limit between checkpoints or samples.
class ProcessPsmMemoryBudget final {
public:
    explicit ProcessPsmMemoryBudget(std::uint64_t maximum_growth_bytes = 0U,
                                    std::uint64_t minimum_available_physical_reserve_bytes = 0U) noexcept
        : maximum_growth_bytes_{maximum_growth_bytes},
          minimum_available_physical_reserve_bytes_{minimum_available_physical_reserve_bytes} {}

    /// Incorporates one process sample and returns whether the build has crossed its configured growth envelope.
    [[nodiscard]] bool observe(ProcessMemorySample sample) noexcept {
        std::uint64_t expected{};
        const bool captured_baseline =
            baseline_private_bytes_.compare_exchange_strong(expected, sample.private_bytes, std::memory_order_relaxed);
        if (captured_baseline)
            peak_growth_bytes_.store(0U, std::memory_order_relaxed);

        const auto baseline = baseline_private_bytes_.load(std::memory_order_relaxed);
        const auto growth = sample.private_bytes > baseline ? sample.private_bytes - baseline : 0U;
        if (!captured_baseline)
            record_maximum(peak_growth_bytes_, growth);

        std::uint64_t current_growth_limit = maximum_growth_bytes_;
        if (sample.available_physical_bytes != 0U) {
            host_headroom_sample_available_.store(true, std::memory_order_relaxed);
            record_minimum(minimum_available_physical_bytes_, sample.available_physical_bytes);
        }
        if (minimum_available_physical_reserve_bytes_ != 0U && sample.available_physical_bytes != 0U) {
            if (sample.available_physical_bytes <= minimum_available_physical_reserve_bytes_) {
                record_minimum(effective_growth_limit_bytes_, 0U);
                exceeded_.store(true, std::memory_order_release);
            } else {
                current_growth_limit = std::min(current_growth_limit, sample.available_physical_bytes -
                                                                          minimum_available_physical_reserve_bytes_);
                record_minimum(effective_growth_limit_bytes_, current_growth_limit);
            }
        }
        if (maximum_growth_bytes_ != 0U && growth > current_growth_limit)
            exceeded_.store(true, std::memory_order_release);
        return exceeded();
    }

    /// Reports whether any sample crossed the configured process-private growth ceiling.
    [[nodiscard]] bool exceeded() const noexcept {
        return exceeded_.load(std::memory_order_acquire);
    }
    /// Reports the largest sampled growth above the first process sample.
    [[nodiscard]] std::uint64_t peak_growth_bytes() const noexcept {
        return peak_growth_bytes_.load(std::memory_order_relaxed);
    }
    /// Reports when sampled process-private growth crossed the configured fixed ceiling, independent of host reserve.
    [[nodiscard]] bool hard_growth_limit_exceeded() const noexcept {
        return maximum_growth_bytes_ != 0U && peak_growth_bytes() > maximum_growth_bytes_;
    }
    /// Returns the current process-private growth relative to the first sample, or zero before baseline capture.
    [[nodiscard]] std::uint64_t growth_from_baseline(std::uint64_t private_bytes) const noexcept {
        const auto baseline = baseline_private_bytes_.load(std::memory_order_relaxed);
        return private_bytes > baseline ? private_bytes - baseline : 0U;
    }
    /// Reports the configured growth ceiling, or zero when observation-only mode is selected.
    [[nodiscard]] std::uint64_t maximum_growth_bytes() const noexcept {
        return maximum_growth_bytes_;
    }
    /// Returns the configured host-available-physical-memory reserve used to reduce the growth ceiling.
    [[nodiscard]] std::uint64_t minimum_available_physical_reserve_bytes() const noexcept {
        return minimum_available_physical_reserve_bytes_;
    }
    /// Returns the lowest host available-physical-memory sample, or zero when unavailable.
    [[nodiscard]] std::uint64_t minimum_available_physical_bytes() const noexcept {
        const auto value = minimum_available_physical_bytes_.load(std::memory_order_relaxed);
        return value == std::numeric_limits<std::uint64_t>::max() ? 0U : value;
    }
    /// Returns the lowest sampled effective growth limit, or zero when host headroom was unavailable.
    [[nodiscard]] std::uint64_t minimum_effective_growth_limit_bytes() const noexcept {
        const auto value = effective_growth_limit_bytes_.load(std::memory_order_relaxed);
        return value == std::numeric_limits<std::uint64_t>::max() ? 0U : value;
    }
    /// Reports whether at least one nonzero host available-physical-memory sample was observed.
    [[nodiscard]] bool has_host_headroom_sample() const noexcept {
        return host_headroom_sample_available_.load(std::memory_order_relaxed);
    }
    /// Reports whether a baseline sample has been recorded.
    [[nodiscard]] bool has_baseline() const noexcept {
        return baseline_private_bytes_.load(std::memory_order_relaxed) != 0U;
    }

private:
    /// Maintains a monotonic minimum without locks on the memory-sampling thread.
    static void record_minimum(std::atomic<std::uint64_t>& target, std::uint64_t sample) noexcept {
        auto current = target.load(std::memory_order_relaxed);
        while (sample < current && !target.compare_exchange_weak(current, sample, std::memory_order_relaxed)) {
        }
    }

    /// Maintains a monotonic high-water counter without locks on the memory-sampling thread.
    static void record_maximum(std::atomic<std::uint64_t>& target, std::uint64_t sample) noexcept {
        auto current = target.load(std::memory_order_relaxed);
        while (sample > current && !target.compare_exchange_weak(current, sample, std::memory_order_relaxed)) {
        }
    }

    std::uint64_t maximum_growth_bytes_{};
    std::uint64_t minimum_available_physical_reserve_bytes_{};
    std::atomic<std::uint64_t> baseline_private_bytes_{};
    std::atomic<std::uint64_t> peak_growth_bytes_{};
    std::atomic<std::uint64_t> minimum_available_physical_bytes_{std::numeric_limits<std::uint64_t>::max()};
    std::atomic<std::uint64_t> effective_growth_limit_bytes_{std::numeric_limits<std::uint64_t>::max()};
    std::atomic_bool host_headroom_sample_available_{};
    std::atomic_bool exceeded_{};
};

/// Reads current process memory counters when the host platform exposes them.
/// @return Working-set and private-commit bytes, or no value when sampling is unsupported or fails.
[[nodiscard]] inline std::optional<ProcessMemorySample> sample_current_process_memory() noexcept {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    auto* const base = reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), base, sizeof(counters)) == 0)
        return std::nullopt;
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    const auto available_physical_bytes =
        GlobalMemoryStatusEx(&status) != 0 ? static_cast<std::uint64_t>(status.ullAvailPhys) : 0U;
    return ProcessMemorySample{static_cast<std::uint64_t>(counters.WorkingSetSize),
                               static_cast<std::uint64_t>(counters.PrivateUsage), available_physical_bytes};
#else
    return std::nullopt;
#endif
}

/// Periodically samples process-wide memory while the owning PSM build span is active.
///
/// The reported peaks are the largest sampled current values, not an allocator-enforced limit and not a guarantee
/// that a transient shorter than the sampling interval was observed. The process-wide scope may include unrelated
/// concurrent backend work; the explicit span attribute makes that measurement boundary visible to consumers.
class ProcessMemorySpanSampler final {
public:
    /// Starts sampling immediately and then at a bounded interval until finish or destruction.
    /// @param span Span that receives the final compact observations.
    /// @param interval Sampling interval clamped to 10..1000 milliseconds.
    explicit ProcessMemorySpanSampler(telemetry::Span& span,
                                      std::chrono::milliseconds interval = std::chrono::milliseconds{100},
                                      std::uint64_t maximum_private_growth_bytes = 0U,
                                      std::uint64_t minimum_available_physical_reserve_bytes = 0U) noexcept
        : span_{&span}, interval_{std::clamp(interval, std::chrono::milliseconds{10}, std::chrono::milliseconds{1000})},
          memory_budget_{maximum_private_growth_bytes, minimum_available_physical_reserve_bytes} {
        observe();
#if defined(_WIN32)
        try {
            worker_ = std::jthread([this](std::stop_token stop) {
                while (!stop.stop_requested()) {
                    std::this_thread::sleep_for(interval_);
                    if (stop.stop_requested())
                        break;
                    observe();
                }
            });
            background_sampling_enabled_ = true;
        } catch (...) {
            // The synchronous start/end samples remain useful if the process cannot create a sampler thread.
            background_sampling_enabled_ = false;
        }
#endif
    }

    ProcessMemorySpanSampler(const ProcessMemorySpanSampler&) = delete;
    ProcessMemorySpanSampler& operator=(const ProcessMemorySpanSampler&) = delete;

    /// Indicates that a cooperative policy callback should stop the PSM stage after the sampled growth ceiling.
    [[nodiscard]] bool memory_budget_exceeded() const noexcept {
        return memory_budget_.exceeded();
    }
    /// Returns the sampled process-private growth above the build-stage baseline.
    [[nodiscard]] std::uint64_t peak_private_growth_bytes() const noexcept {
        return memory_budget_.peak_growth_bytes();
    }
    /// Distinguishes a repeatable fixed growth-limit breach from temporary host-headroom pressure.
    [[nodiscard]] bool hard_private_growth_limit_exceeded() const noexcept {
        return memory_budget_.hard_growth_limit_exceeded();
    }
    /// Returns the configured process-private growth ceiling.
    [[nodiscard]] std::uint64_t maximum_private_growth_bytes() const noexcept {
        return memory_budget_.maximum_growth_bytes();
    }
    /// Returns the lowest host available-physical-memory sample captured during this span.
    [[nodiscard]] std::uint64_t minimum_available_physical_bytes() const noexcept {
        return memory_budget_.minimum_available_physical_bytes();
    }
    /// Returns the lowest growth ceiling implied by all host-headroom samples captured during this span.
    [[nodiscard]] std::uint64_t minimum_effective_growth_limit_bytes() const noexcept {
        return memory_budget_.minimum_effective_growth_limit_bytes();
    }
    /// Indicates whether the host headroom policy was backed by at least one successful host memory query.
    [[nodiscard]] bool host_headroom_available() const noexcept {
        return memory_budget_.has_host_headroom_sample();
    }
    /// Takes an immediate sample at a cooperative checkpoint or before durable PSM publication.
    void sample_now() noexcept {
        observe();
    }

    /// Reports successful process samples observed so far, including the constructor's baseline sample.
    [[nodiscard]] std::uint64_t sample_count() const noexcept {
        return sample_count_.load(std::memory_order_relaxed);
    }

    /// Switches the attribution phase, sampling immediately on both sides of the boundary.
    /// The phases are process-wide observations and can include unrelated concurrent backend allocations.
    void set_stage(ProcessPsmMemoryStage stage) noexcept {
        if (finished_.load(std::memory_order_acquire))
            return;
        observe();
        current_stage_.store(stage, std::memory_order_release);
        observe();
    }

    /// Stops the sampler, takes a final sample, and writes bounded attributes to the live span.
    void finish() noexcept {
        if (finished_.exchange(true, std::memory_order_acq_rel))
            return;
        if (worker_.joinable()) {
            worker_.request_stop();
            worker_.join();
        }
        observe();
        if (span_ == nullptr)
            return;
        try {
            span_->attribute("recode.program_analysis.process_memory.scope", "backend_process_during_psm_stage");
            span_->attribute("recode.program_analysis.process_memory.available",
                             sample_available_.load(std::memory_order_relaxed));
            span_->attribute("recode.program_analysis.process_memory.background_sampling",
                             background_sampling_enabled_);
            span_->attribute("recode.program_analysis.process_memory.sample_interval_ms",
                             static_cast<std::int64_t>(interval_.count()));
            span_->attribute("recode.program_analysis.process_memory.sample_count",
                             bounded_integer(sample_count_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.start_working_set_bytes",
                             bounded_integer(start_working_set_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.peak_sampled_working_set_bytes",
                             bounded_integer(peak_working_set_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.end_working_set_bytes",
                             bounded_integer(end_working_set_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.start_private_bytes",
                             bounded_integer(start_private_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.peak_sampled_private_bytes",
                             bounded_integer(peak_private_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.end_private_bytes",
                             bounded_integer(end_private_bytes_.load(std::memory_order_relaxed)));
            span_->attribute("recode.program_analysis.process_memory.budget_enforced",
                             memory_budget_.maximum_growth_bytes() != 0U && memory_budget_.has_baseline());
            span_->attribute("recode.program_analysis.process_memory.budget_exceeded", memory_budget_.exceeded());
            span_->attribute("recode.program_analysis.process_memory.maximum_private_growth_bytes",
                             bounded_integer(memory_budget_.maximum_growth_bytes()));
            span_->attribute("recode.program_analysis.process_memory.peak_private_growth_bytes",
                             bounded_integer(memory_budget_.peak_growth_bytes()));
            span_->attribute("recode.program_analysis.process_memory.minimum_available_physical_reserve_bytes",
                             bounded_integer(memory_budget_.minimum_available_physical_reserve_bytes()));
            span_->attribute("recode.program_analysis.process_memory.host_headroom_available",
                             memory_budget_.has_host_headroom_sample());
            span_->attribute("recode.program_analysis.process_memory.minimum_available_physical_bytes",
                             bounded_integer(memory_budget_.minimum_available_physical_bytes()));
            span_->attribute("recode.program_analysis.process_memory.minimum_effective_growth_limit_bytes",
                             bounded_integer(memory_budget_.minimum_effective_growth_limit_bytes()));
            for (std::size_t index{}; index < process_psm_memory_stage_names.size(); ++index) {
                const auto stage = process_psm_memory_stage_names[index];
                const auto suffix = std::string{stage};
                span_->attribute(
                    "recode.program_analysis.process_memory.stage_peak_growth_bytes." + suffix,
                    bounded_integer(stage_peaks_.peak_growth_bytes(static_cast<ProcessPsmMemoryStage>(index))));
                span_->attribute(
                    "recode.program_analysis.process_memory.stage_peak_working_set_bytes." + suffix,
                    bounded_integer(stage_peaks_.peak_working_set_bytes(static_cast<ProcessPsmMemoryStage>(index))));
            }
        } catch (...) {
            // Measurement must never turn a valid or failed analysis result into a second task failure.
        }
    }

    /// Stops the observer before its span reference leaves scope.
    ~ProcessMemorySpanSampler() {
        finish();
    }

private:
    /// Converts unsigned process counters to the signed range supported by telemetry attributes.
    [[nodiscard]] static std::int64_t bounded_integer(std::uint64_t value) noexcept {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        return static_cast<std::int64_t>(std::min(value, maximum));
    }

    /// Maintains a monotonic high-water counter without locks on the sampling thread.
    static void record_maximum(std::atomic<std::uint64_t>& target, std::uint64_t sample) noexcept {
        auto current = target.load(std::memory_order_relaxed);
        while (sample > current && !target.compare_exchange_weak(current, sample, std::memory_order_relaxed)) {
        }
    }

    /// Records one sample using atomics so the worker never touches the OpenTelemetry span.
    void observe() noexcept {
        const auto sample = sample_current_process_memory();
        if (!sample)
            return;
        sample_available_.store(true, std::memory_order_relaxed);
        std::uint64_t expected{};
        if (sample_count_.compare_exchange_strong(expected, 1U, std::memory_order_relaxed)) {
            start_working_set_bytes_.store(sample->working_set_bytes, std::memory_order_relaxed);
            start_private_bytes_.store(sample->private_bytes, std::memory_order_relaxed);
        } else {
            auto count = sample_count_.load(std::memory_order_relaxed);
            while (count != std::numeric_limits<std::uint64_t>::max() &&
                   !sample_count_.compare_exchange_weak(count, count + 1U, std::memory_order_relaxed)) {
            }
        }
        end_working_set_bytes_.store(sample->working_set_bytes, std::memory_order_relaxed);
        end_private_bytes_.store(sample->private_bytes, std::memory_order_relaxed);
        record_maximum(peak_working_set_bytes_, sample->working_set_bytes);
        record_maximum(peak_private_bytes_, sample->private_bytes);
        static_cast<void>(memory_budget_.observe(*sample));
        const auto stage = current_stage_.load(std::memory_order_acquire);
        stage_peaks_.observe(stage, memory_budget_.growth_from_baseline(sample->private_bytes),
                             sample->working_set_bytes);
    }

    telemetry::Span* span_{};
    std::chrono::milliseconds interval_;
    ProcessPsmMemoryBudget memory_budget_;
    std::atomic_bool sample_available_{};
    std::atomic_bool finished_{};
    std::atomic<std::uint64_t> sample_count_{};
    std::atomic<std::uint64_t> start_working_set_bytes_{};
    std::atomic<std::uint64_t> peak_working_set_bytes_{};
    std::atomic<std::uint64_t> end_working_set_bytes_{};
    std::atomic<std::uint64_t> start_private_bytes_{};
    std::atomic<std::uint64_t> peak_private_bytes_{};
    std::atomic<std::uint64_t> end_private_bytes_{};
    std::atomic<ProcessPsmMemoryStage> current_stage_{ProcessPsmMemoryStage::admission};
    ProcessPsmMemoryStagePeaks stage_peaks_;
    bool background_sampling_enabled_{};
    std::jthread worker_;
};

} // namespace recode::runtime::program_analysis
