// Module purpose: Limits concurrent whole-program PSM builders in one backend process without blocking task workers.
export module recode.runtime.program_analysis.psm_build_admission;

import std;

export namespace recode::runtime::program_analysis {

/// Owns the process-wide admission slot for one whole-program PSM build.
///
/// This slot prevents several projects from multiplying the peak memory of a PSM build. It does not cap the memory
/// used by one build, bound unrelated backend work, or replace the build's per-product budgets and scale validation.
class ProcessPsmBuildAdmission final {
public:
    /// RAII ownership of the sole process-wide PSM build slot.
    class Lease final {
    public:
        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;

        Lease(Lease&& other) noexcept : owns_slot_{std::exchange(other.owns_slot_, false)} {}

        Lease& operator=(Lease&&) = delete;

        /// Releases the process slot when this admitted build leaves its PSM stage.
        ~Lease() {
            if (owns_slot_)
                ProcessPsmBuildAdmission::occupied_.clear(std::memory_order_release);
        }

        /// Indicates whether this lease owns the process-wide slot.
        [[nodiscard]] bool admitted() const noexcept { return owns_slot_; }

    private:
        friend class ProcessPsmBuildAdmission;

        explicit Lease(bool owns_slot) noexcept : owns_slot_{owns_slot} {}

        bool owns_slot_{};
    };

    /// Attempts admission without waiting so a blocked task can durably yield its worker slot.
    [[nodiscard]] static std::optional<Lease> try_acquire() noexcept {
        if (occupied_.test_and_set(std::memory_order_acquire))
            return std::nullopt;
        return std::optional<Lease>{Lease{true}};
    }

    /// Reports whether a whole-program PSM build currently owns the process slot.
    [[nodiscard]] static bool occupied() noexcept { return occupied_.test(std::memory_order_acquire); }

private:
    inline static std::atomic_flag occupied_{};
};

} // namespace recode::runtime::program_analysis
