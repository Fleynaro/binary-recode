// Module purpose: Verifies process-wide PSM admission is exclusive, nonblocking, and releases through RAII.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.tests.psm_build_admission;

import recode.runtime.program_analysis.psm_build_admission;
import std;

namespace recode::runtime::project::tests {

namespace program_analysis = recode::runtime::program_analysis;

TEST(ProgramAnalysisPsmBuildAdmission, HoldsOnlyOneProcessWideLeaseAndTransfersOwnership) {
    EXPECT_FALSE(program_analysis::ProcessPsmBuildAdmission::occupied());
    auto first = program_analysis::ProcessPsmBuildAdmission::try_acquire();
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(first->admitted());
    EXPECT_TRUE(program_analysis::ProcessPsmBuildAdmission::occupied());
    EXPECT_FALSE(program_analysis::ProcessPsmBuildAdmission::try_acquire().has_value());

    {
        auto transferred = std::move(*first);
        first.reset();
        EXPECT_TRUE(transferred.admitted());
        EXPECT_TRUE(program_analysis::ProcessPsmBuildAdmission::occupied());
        EXPECT_FALSE(program_analysis::ProcessPsmBuildAdmission::try_acquire().has_value());
    }
    EXPECT_FALSE(program_analysis::ProcessPsmBuildAdmission::occupied());
    EXPECT_TRUE(program_analysis::ProcessPsmBuildAdmission::try_acquire().has_value());
}

TEST(ProgramAnalysisPsmBuildAdmission, ConcurrentAttemptsNeverAdmitTwoBuilders) {
    constexpr std::size_t worker_count{16U};
    std::barrier start_gate{static_cast<std::ptrdiff_t>(worker_count + 1U)};
    std::barrier release_gate{static_cast<std::ptrdiff_t>(worker_count + 1U)};
    std::atomic_size_t admitted_count{};
    std::atomic_size_t active_count{};
    std::atomic_size_t maximum_active_count{};
    std::vector<std::jthread> workers;
    workers.reserve(worker_count);

    for (std::size_t worker{}; worker < worker_count; ++worker) {
        workers.emplace_back([&] {
            start_gate.arrive_and_wait();
            auto lease = program_analysis::ProcessPsmBuildAdmission::try_acquire();
            if (lease) {
                admitted_count.fetch_add(1U, std::memory_order_relaxed);
                const auto active = active_count.fetch_add(1U, std::memory_order_relaxed) + 1U;
                auto maximum = maximum_active_count.load(std::memory_order_relaxed);
                while (active > maximum &&
                       !maximum_active_count.compare_exchange_weak(maximum, active, std::memory_order_relaxed)) {}
            }
            release_gate.arrive_and_wait();
            if (lease)
                active_count.fetch_sub(1U, std::memory_order_relaxed);
        });
    }

    start_gate.arrive_and_wait();
    release_gate.arrive_and_wait();
    workers.clear();

    EXPECT_EQ(admitted_count.load(std::memory_order_relaxed), 1U);
    EXPECT_EQ(maximum_active_count.load(std::memory_order_relaxed), 1U);
    EXPECT_EQ(active_count.load(std::memory_order_relaxed), 0U);
    EXPECT_FALSE(program_analysis::ProcessPsmBuildAdmission::occupied());
}

} // namespace recode::runtime::project::tests
