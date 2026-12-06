// Module purpose: Covers bounded, deterministic MASM rendering for complete original data-like sections.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.masm_data_sections;

import recode.core;
import recode.source_materialization.masm.data_sections;
import recode.source_materialization.masm.reference_resolver;
import std;

namespace recode::services::source_materialization::tests {
namespace masm = recode::source_materialization::masm;
namespace data_sections = recode::source_materialization::masm::data_sections;

TEST(MasmDataSectionMaterialization, CapturesRuntimeStartsThatShareAnOwnedExclusiveEnd) {
    EXPECT_TRUE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::exclusive_function_end, true));
    EXPECT_FALSE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::exclusive_function_end, false));
}

TEST(MasmDataSectionMaterialization, IdentifiesRuntimeBeginAndEndFieldsByTheirPairedBoundary) {
    const core::Address begin{core::AddressSpaceId{"ram"}, 0x1000U};
    const core::Address end{core::AddressSpaceId{"ram"}, 0x1010U};
    masm::DataSectionReferenceCandidate begin_field;
    begin_field.target = begin;
    begin_field.runtime_function_end = end;
    EXPECT_TRUE(begin_field.is_runtime_function_begin());
    EXPECT_FALSE(begin_field.is_runtime_function_end());
    EXPECT_TRUE(begin_field.is_runtime_function_boundary());

    masm::DataSectionReferenceCandidate end_field;
    end_field.target = end;
    end_field.runtime_function_begin = begin;
    EXPECT_FALSE(end_field.is_runtime_function_begin());
    EXPECT_TRUE(end_field.is_runtime_function_end());
    EXPECT_TRUE(end_field.is_runtime_function_boundary());

    masm::DataSectionReferenceCandidate unrelated_field;
    unrelated_field.target = begin;
    EXPECT_FALSE(unrelated_field.is_runtime_function_begin());
    EXPECT_FALSE(unrelated_field.is_runtime_function_boundary());
}

TEST(MasmDataSectionMaterialization, TreatsRuntimeEndFieldsAsExclusiveEvenAfterInstructionPadding) {
    const auto runtime_end = masm::classify_address_taken_code_target_owner(false, 0U, false, true, false);
    EXPECT_EQ(runtime_end, masm::AddressTakenCodeTargetOwner::exclusive_function_end);
    EXPECT_FALSE(masm::should_capture_address_taken_code_target(runtime_end, false));

    const auto shared_begin_and_end =
        masm::classify_address_taken_code_target_owner(false, 0U, false, true, true);
    EXPECT_EQ(shared_begin_and_end, masm::AddressTakenCodeTargetOwner::none);
    EXPECT_TRUE(masm::should_capture_address_taken_code_target(shared_begin_and_end, true));
}

TEST(MasmDataSectionMaterialization, DoesNotDuplicateCodeAlreadyOwnedByAFunction) {
    EXPECT_FALSE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::exact_function_entry, true));
    EXPECT_FALSE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::function_body, true));
    EXPECT_FALSE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::ambiguous, true));
    EXPECT_TRUE(masm::should_capture_address_taken_code_target(
        masm::AddressTakenCodeTargetOwner::none, false));
}

TEST(MasmDataSectionMaterialization, BoundedFieldReaderNeverClipsFieldsAtWindowBoundaries) {
    std::vector<std::uint8_t> source(80U);
    for (std::size_t i{}; i < source.size(); ++i)
        source[i] = static_cast<std::uint8_t>(i);
    constexpr std::size_t capacity{16U};
    std::size_t reads{};
    const data_sections::ByteReader reader = [&](std::uint64_t offset,
                                                std::span<std::uint8_t> destination) -> core::Result<void> {
        EXPECT_LE(destination.size(), capacity);
        EXPECT_LE(offset + destination.size(), source.size());
        ++reads;
        std::ranges::copy(std::span<const std::uint8_t>{source}.subspan(
            static_cast<std::size_t>(offset), destination.size()), destination.begin());
        return {};
    };
    for (const auto width : {4U, 8U}) {
        for (std::size_t delta = 1U; delta <= 8U; ++delta) {
            data_sections::BoundedByteWindow window{source.size(), capacity, reader};
            ASSERT_TRUE(window.read(0U, width, capacity));
            const auto offset = capacity - delta;
            const auto field = window.read(offset, width, capacity);
            ASSERT_TRUE(field);
            EXPECT_TRUE(std::ranges::equal(*field, std::span<const std::uint8_t>{source}.subspan(offset, width)));
            const auto before = reads;
            ASSERT_TRUE(window.read(offset, width, capacity));
            EXPECT_EQ(reads, before);
            ASSERT_TRUE(window.read(source.size() - width, width, capacity));
            EXPECT_FALSE(window.read(source.size() - width + 1U, width, capacity));
        }
    }
}

TEST(MasmDataSectionMaterialization, MatchesReferenceFieldsUsingTheirEncodedWidth) {
    constexpr std::uint64_t image_base{0x140000000U};
    constexpr std::uint64_t target{0x140019000U};
    const std::array<std::uint8_t, 8U> directory_entry{0x00U, 0x90U, 0x01U, 0x00U, 0x34U, 0x12U, 0x00U, 0x00U};

    const auto encoding = data_sections::match_reference_field_encoding(directory_entry, target, image_base, 8U);

    ASSERT_TRUE(encoding.has_value());
    EXPECT_EQ(encoding->width, 4U);
    EXPECT_EQ(encoding->encoding, data_sections::RelocationEncoding::image_relative);
    EXPECT_FALSE(data_sections::match_reference_field_encoding(directory_entry, target, image_base + 1U, 8U));
}

TEST(MasmDataSectionMaterialization, MatchesAbsoluteReferenceOnlyWhenAllPointerBytesAgree) {
    constexpr std::uint64_t image_base{0x140000000U};
    constexpr std::uint64_t target{0x140019000U};
    const std::array<std::uint8_t, 8U> pointer_bytes{0x00U, 0x90U, 0x01U, 0x40U, 0x01U, 0x00U, 0x00U, 0x00U};

    const auto encoding = data_sections::match_reference_field_encoding(pointer_bytes, target, image_base, 8U);

    ASSERT_TRUE(encoding.has_value());
    EXPECT_EQ(encoding->width, 8U);
    EXPECT_EQ(encoding->encoding, data_sections::RelocationEncoding::pointer);
    EXPECT_FALSE(
        data_sections::match_reference_field_encoding(std::span{pointer_bytes}.first(7U), target, image_base, 8U));
}

TEST(MasmDataSectionMaterialization, CapturesAmd64RuntimeFunctionFieldsWithExclusiveEndRole) {
    const std::array<std::uint8_t, 24U> directory{
        0x00U, 0x10U, 0U, 0U, 0x30U, 0x10U, 0U, 0U, 0x00U, 0x40U, 0U, 0U,
        0x30U, 0x10U, 0U, 0U, 0x50U, 0x10U, 0U, 0U, 0x10U, 0x40U, 0U, 0U};
    const data_sections::ByteReader reader = [&](std::uint64_t offset, std::span<std::uint8_t> out)
        -> core::Result<void> {
        std::ranges::copy(std::span{directory}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    const auto full = data_sections::capture_runtime_function_rva_fields(directory.size(), 0x5000U,
                                                                          0U, directory.size(), reader);
    ASSERT_TRUE(full);
    ASSERT_EQ(full->size(), 6U);
    EXPECT_FALSE((*full)[0].range_begin_rva);
    EXPECT_EQ((*full)[0].range_end_rva, 0x1030U);
    EXPECT_FALSE((*full)[1].range_end_rva);
    EXPECT_FALSE((*full)[2].range_end_rva);
    EXPECT_EQ((*full)[3].range_end_rva, 0x1050U);
    EXPECT_EQ((*full)[1].target_rva, 0x1030U);
    EXPECT_EQ((*full)[1].range_begin_rva, 0x1000U);
    EXPECT_EQ((*full)[2].target_rva, 0x4000U);
    EXPECT_EQ((*full)[3].target_rva, (*full)[1].target_rva);
    EXPECT_FALSE((*full)[3].range_begin_rva);
    const auto partial = data_sections::capture_runtime_function_rva_fields(directory.size(), 0x5000U,
                                                                             4U, 16U, reader);
    ASSERT_TRUE(partial);
    ASSERT_EQ(partial->size(), 3U);
    EXPECT_EQ(partial->front().field_offset, 4U);
    EXPECT_EQ(partial->back().field_offset, 12U);
    EXPECT_FALSE(data_sections::capture_runtime_function_rva_fields(directory.size(), 0x5000U, 5U, 16U, reader));
    EXPECT_FALSE(data_sections::capture_runtime_function_rva_fields(directory.size() - 1U, 0x5000U, 0U, 12U, reader));
}

TEST(MasmDataSectionMaterialization, DecodesOnlyRealUnwindOperationOffsetsAndSkipsOperandSlots) {
    std::vector<std::uint8_t> image(0x4000U);
    const std::uint32_t rva{0x2000U};
    image[rva] = 1U;
    image[rva + 1U] = 9U;
    image[rva + 2U] = 4U;
    // ALLOC_LARGE (OpInfo 1) consumes two extra slots containing an allocation size.
    image[rva + 4U] = 9U;
    image[rva + 5U] = 0x11U;
    image[rva + 6U] = 0x80U; // Neither 0x80 nor 0xFF is a CodeOffset.
    image[rva + 8U] = 0xFFU;
    image[rva + 10U] = 1U;
    image[rva + 11U] = 0x30U; // PUSH_NONVOL RBX.
    const data_sections::ByteReader reader =
        [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
            std::ranges::copy(std::span{image}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
            return {};
        };
    const data_sections::RuntimeFunctionRecord record{0x1000U, 0x1030U, rva};
    const auto facts = data_sections::capture_unwind_layout_facts(record, 0x4000U, reader);
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts->operation_end_offsets, (std::vector<std::uint8_t>{1U, 9U}));
    EXPECT_FALSE(facts->preserve_entire_range);
    image[rva + 2U] = 2U; // The allocation operand is truncated.
    EXPECT_FALSE(data_sections::capture_unwind_layout_facts(record, 0x4000U, reader));
    image[rva] = 2U;
    const auto v2 = data_sections::capture_unwind_layout_facts(record, 0x4000U, reader);
    ASSERT_TRUE(v2);
    EXPECT_TRUE(v2->preserve_entire_range);
    EXPECT_TRUE(v2->operation_end_offsets.empty());
}

TEST(MasmDataSectionMaterialization, FindsRuntimeFunctionByExactStartWithBoundedProbes) {
    std::vector<std::uint8_t> directory(12U * 1024U);
    const auto write = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t i{}; i < 4U; ++i)
            directory[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
    };
    for (std::size_t i{}; i < 1023U; ++i) {
        const auto begin = static_cast<std::uint32_t>(0x1000U + i * 16U);
        write(i * 12U, begin);
        write(i * 12U + 4U, begin + 12U);
        write(i * 12U + 8U, 0x8000U);
    }
    std::size_t reads{};
    const data_sections::ByteReader reader = [&](std::uint64_t offset, std::span<std::uint8_t> out)
        -> core::Result<void> {
        ++reads;
        std::ranges::copy(std::span{directory}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    std::map<std::uint64_t, data_sections::RuntimeFunctionRecord> probes;
    const auto found = data_sections::find_runtime_function_record(
        directory.size(), 0x10000U, 0x1800U, reader, probes);
    ASSERT_TRUE(found);
    ASSERT_TRUE(*found);
    EXPECT_EQ((**found).end, 0x180CU);
    EXPECT_LE(reads, 11U);
    const auto previous_reads = reads;
    ASSERT_TRUE(data_sections::find_runtime_function_record(
        directory.size(), 0x10000U, 0x1800U, reader, probes));
    EXPECT_EQ(reads, previous_reads);
    const auto absent = data_sections::find_runtime_function_record(
        directory.size(), 0x10000U, 0x1801U, reader, probes);
    ASSERT_TRUE(absent);
    EXPECT_FALSE(*absent);

    // One Listing range can include several consecutive runtime-function intervals.
    const auto interior = data_sections::runtime_function_records_in_range(
        directory.size(), 0x10000U, 0x17FCU, 0x1830U, reader, probes);
    ASSERT_TRUE(interior);
    ASSERT_EQ(interior->size(), 3U);
    EXPECT_EQ(interior->front().begin, 0x1800U);
    EXPECT_EQ(interior->back().end, 0x182CU);
    const auto empty = data_sections::runtime_function_records_in_range(
        directory.size(), 0x10000U, 0x180CU, 0x1810U, reader, probes);
    ASSERT_TRUE(empty);
    EXPECT_TRUE(empty->empty());
    EXPECT_FALSE(data_sections::runtime_function_records_in_range(
        directory.size(), 0x10000U, 0x1801U, 0x1830U, reader, probes));
    EXPECT_FALSE(data_sections::runtime_function_records_in_range(
        directory.size(), 0x10000U, 0x1800U, 0x1821U, reader, probes));
}

TEST(MasmDataSectionMaterialization, IncludesOwnedRuntimeRecordsThatExtendPastListingRange) {
    std::vector<std::uint8_t> directory(24U);
    const auto write = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t i{}; i < 4U; ++i)
            directory[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
    };
    write(0U, 0x1000U);
    write(4U, 0x1010U);
    write(8U, 0x3000U);
    write(12U, 0x1020U);
    write(16U, 0x1030U);
    write(20U, 0x3010U);
    const data_sections::ByteReader reader = [&](std::uint64_t offset, std::span<std::uint8_t> out)
        -> core::Result<void> {
        if (offset + out.size() > directory.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "Test read exceeds exception directory"));
        std::ranges::copy(std::span{directory}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    std::map<std::uint64_t, data_sections::RuntimeFunctionRecord> probes;

    // The Listing range ends within the second PE interval. Its owner starts at the
    // preceding interval, so both intervals remain part of this owner's unwind layout.
    const auto owned = data_sections::runtime_function_records_owned_by_range(
        directory.size(), 0x5000U, 0x1008U, 0x1028U, 0x1000U, reader, probes);
    ASSERT_TRUE(owned);
    ASSERT_EQ(owned->size(), 2U);
    EXPECT_EQ((*owned)[0].begin, 0x1000U);
    EXPECT_EQ((*owned)[1].begin, 0x1020U);
    EXPECT_EQ((*owned)[1].end, 0x1030U);

    // An unrelated preceding interval that overlaps the same captured range is not
    // claimed unless its BeginAddress identifies the owning function entry.
    const auto unrelated = data_sections::runtime_function_records_owned_by_range(
        directory.size(), 0x5000U, 0x1008U, 0x1028U, 0x1004U, reader, probes);
    ASSERT_TRUE(unrelated);
    ASSERT_EQ(unrelated->size(), 1U);
    EXPECT_EQ(unrelated->front().begin, 0x1020U);
}

TEST(MasmDataSectionMaterialization, CapturesUnwindHandlerAfterAlignedSlotArrayAndFollowsChains) {
    // The top-level record points to a chained unwind record. Its primary unwind
    // information is not a top-level directory root, and has an odd slot count.
    const std::array<std::uint8_t, 12U> directory{
        0x00U, 0x10U, 0U, 0U, 0x30U, 0x10U, 0U, 0U, 0x00U, 0x20U, 0U, 0U};
    std::vector<std::uint8_t> image(0x5000U);
    const auto write_dword = [&](std::size_t offset, std::uint32_t value) {
        for (std::size_t i{}; i < 4U; ++i)
            image[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
    };
    image[0x2000U] = 0x21U; // Version 1, UNW_FLAG_CHAININFO.
    image[0x2002U] = 2U;
    write_dword(0x2008U, 0x1100U);
    write_dword(0x200CU, 0x1120U);
    write_dword(0x2010U, 0x3000U);
    image[0x3000U] = 0x09U; // Version 1, UNW_FLAG_EHANDLER.
    image[0x3001U] = 5U;
    image[0x3002U] = 1U;   // One real slot plus one alignment slot.
    write_dword(0x3008U, 0x1200U);
    const data_sections::ByteReader directory_reader =
        [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
            std::ranges::copy(std::span{directory}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
            return {};
        };
    const data_sections::ByteReader image_reader =
        [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
            std::ranges::copy(std::span{image}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
            return {};
        };
    const auto captured = data_sections::capture_unwind_rva_fields(
        directory.size(), static_cast<std::uint32_t>(image.size()), 0x2000U, 0x4000U,
        directory_reader, image_reader);
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 4U);
    EXPECT_EQ((*captured)[0].field_offset, 0x2008U);
    EXPECT_EQ((*captured)[0].range_end_rva, 0x1120U);
    EXPECT_EQ((*captured)[1].range_begin_rva, 0x1100U);
    EXPECT_EQ((*captured)[2].target_rva, 0x3000U);
    EXPECT_EQ((*captured)[3].field_offset, 0x3008U);
    EXPECT_EQ((*captured)[3].target_rva, 0x1200U);
    const auto primary = data_sections::capture_unwind_rva_fields(
        directory.size(), static_cast<std::uint32_t>(image.size()), 0x3000U, 0x4000U,
        directory_reader, image_reader);
    ASSERT_TRUE(primary);
    ASSERT_EQ(primary->size(), 1U); // Follow a chain even when its root is outside this chunk.
    EXPECT_EQ(primary->front().field_offset, 0x3008U);

    EXPECT_FALSE(data_sections::capture_unwind_rva_fields(
        directory.size(), static_cast<std::uint32_t>(image.size()), 0x3009U, 0x4000U,
        directory_reader, image_reader));
    image[0x3000U] = 0x29U; // CHAININFO and EHANDLER are mutually exclusive.
    EXPECT_FALSE(data_sections::capture_unwind_info_references(0x3000U, 0x5000U, image_reader));
    image[0x3000U] = 0x21U;
    write_dword(0x3008U, 0x1100U);
    write_dword(0x300CU, 0x1120U);
    write_dword(0x3010U, 0x2000U); // Cycle back to the first record.
    EXPECT_FALSE(data_sections::capture_unwind_rva_fields(
        directory.size(), static_cast<std::uint32_t>(image.size()), 0x2000U, 0x4000U,
        directory_reader, image_reader));
}

TEST(MasmDataSectionMaterialization, CapturesResourceLeafRvaFieldsWithoutReadingPayloads) {
    std::array<std::uint8_t, 64U> directory{};
    directory[14U] = 1U; // Root has one ID entry.
    directory[20U] = 0x18U;
    directory[23U] = 0x80U; // The entry points to a nested directory at offset 24.
    directory[38U] = 1U; // Nested directory has one ID entry.
    directory[44U] = 0x30U; // The entry points to an IMAGE_RESOURCE_DATA_ENTRY at offset 48.
    directory[48U] = 0x00U;
    directory[49U] = 0x20U; // Target RVA 0x2000.
    directory[52U] = 0x10U; // Payload size 0x10.

    const data_sections::ByteReader read_bytes = [&](std::uint64_t offset,
                                                      std::span<std::uint8_t> destination) -> core::Result<void> {
        if (offset > directory.size() || destination.size() > directory.size() - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "test resource read is outside its fixture"));
        std::ranges::copy(std::span<const std::uint8_t>{directory}.subspan(
                              static_cast<std::size_t>(offset), destination.size()),
                          destination.begin());
        return {};
    };

    const auto fields = data_sections::capture_resource_data_rva_fields(
        static_cast<std::uint32_t>(directory.size()), 0x4000U, read_bytes, {});

    ASSERT_TRUE(fields.has_value());
    ASSERT_EQ(fields->size(), 1U);
    EXPECT_EQ(fields->front().field_offset, 48U);
    EXPECT_EQ(fields->front().target_rva, 0x2000U);
}

TEST(MasmDataSectionMaterialization, RejectsMalformedResourceLeafAndBoundsCycles) {
    std::array<std::uint8_t, 32U> directory{};
    directory[14U] = 1U;
    directory[23U] = 0x80U; // A cycle back to the root must terminate without duplicating nodes.
    const data_sections::ByteReader read_bytes = [&](std::uint64_t offset,
                                                      std::span<std::uint8_t> destination) -> core::Result<void> {
        if (offset > directory.size() || destination.size() > directory.size() - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "test resource read is outside its fixture"));
        std::ranges::copy(std::span<const std::uint8_t>{directory}.subspan(
                              static_cast<std::size_t>(offset), destination.size()),
                          destination.begin());
        return {};
    };

    const auto cycle = data_sections::capture_resource_data_rva_fields(
        static_cast<std::uint32_t>(directory.size()), 0x4000U, read_bytes, {});
    ASSERT_TRUE(cycle.has_value());
    EXPECT_TRUE(cycle->empty());

    directory[20U] = 0x18U; // A leaf starts at offset 24, but its 16-byte record will not fit.
    directory[23U] = 0U;
    const auto malformed_leaf = data_sections::capture_resource_data_rva_fields(
        static_cast<std::uint32_t>(directory.size()), 0x4000U, read_bytes, {});
    EXPECT_FALSE(malformed_leaf.has_value());
}

/// Keeps address-taken procedures beside their relocations and preserves disabled diagnostics as harmless comments.
TEST(MasmDataSectionMaterialization, EmitsSupportingCodeBesideRelocationsThatUseIt) {
    constexpr std::string_view code_link{"?__recode_data_target@@YAXXZ"};
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = core::Address{core::AddressSpaceId{"ram"}, 0x140001000U};
    input.section_size = sizeof(std::uint64_t);
    input.original_bytes.resize(sizeof(std::uint64_t));
    input.symbols.push_back({0U, "?callback_table@@3PEAXEA", data_sections::SymbolKind::global,
                             "callback_table", {}, sizeof(std::uint64_t)});
    input.local_code_target_link_names.emplace_back(code_link);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, std::string{code_link},
                                 data_sections::SymbolKind::function, "address-taken code target", 0, {}});
    input.supporting_code_extern_declarations.emplace_back("EXTERN recode_rdata_start:BYTE");
    input.supporting_code_extern_declarations.emplace_back("EXTERN ?target_function@@YAXXZ:PROC");
    input.supporting_code_definitions =
        ".code\nALIGN 16\nPUBLIC ?__recode_data_target@@YAXXZ\n"
        "?__recode_data_target@@YAXXZ PROC\nL_ram_140001100:\nJMP ?target_function@@YAXXZ\n"
        ";.ERR <Unresolved MASM reference in non-strict output>\n"
        "?__recode_data_target@@YAXXZ ENDP\n";

    const auto rendered = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(rendered.has_value());
    EXPECT_EQ(rendered->content.find("EXTERN ?__recode_data_target@@YAXXZ"), std::string::npos);
    EXPECT_EQ(rendered->content.find("EXTERN recode_rdata_start:BYTE"), std::string::npos);
    const auto code_position = rendered->content.find(input.supporting_code_definitions);
    const auto end_position = rendered->content.rfind("\nEND\n");
    ASSERT_NE(code_position, std::string::npos);
    ASSERT_NE(end_position, std::string::npos);
    EXPECT_LT(code_position, end_position);
    EXPECT_NE(rendered->content.find(";.ERR <Unresolved MASM reference in non-strict output>\n"),
              std::string::npos);
    EXPECT_NE(rendered->content.find("EXTERN ?target_function@@YAXXZ:PROC"), std::string::npos);
    EXPECT_NE(rendered->content.find("DQ OFFSET ?__recode_data_target@@YAXXZ"), std::string::npos);
}

/// Ensures only active MASM error/terminator directives are rejected; non-strict comment markers remain valid output.
TEST(MasmDataSectionMaterialization, RejectsActiveSupportingCodeErrorsButAllowsCommentedMarkers) {
    const auto make_input = [] {
        data_sections::Input input;
        input.section_name = ".rdata";
        input.start = {core::AddressSpaceId{"ram"}, 0x140001000U};
        input.original_bytes = {0U};
        return input;
    };

    auto active_error = make_input();
    active_error.supporting_code_definitions = "  .err <Unresolved MASM reference at 140001000h>\n";
    const auto rejected_error = data_sections::MaterializationService{}.materialize(active_error);
    ASSERT_FALSE(rejected_error.has_value());
    EXPECT_NE(rejected_error.error().message.find("active assembler error directive"), std::string::npos);

    active_error.supporting_code_definitions = "  .ERRE 1\n";
    const auto rejected_conditional_error = data_sections::MaterializationService{}.materialize(active_error);
    ASSERT_FALSE(rejected_conditional_error.has_value());
    EXPECT_NE(rejected_conditional_error.error().message.find("active assembler error directive"), std::string::npos);

    active_error.supporting_code_definitions = "  .ERRNZ (($ - base_label) - expected_offset)\n";
    const auto accepted_offset_assertion = data_sections::MaterializationService{}.materialize(active_error);
    ASSERT_TRUE(accepted_offset_assertion.has_value()) << accepted_offset_assertion.error().message;
    EXPECT_NE(accepted_offset_assertion->content.find(".ERRNZ (($ - base_label) - expected_offset)\n"),
              std::string::npos);

    auto embedded_terminator = make_input();
    embedded_terminator.supporting_code_definitions = ".code\n\tend ; this must terminate the containing module\n";
    const auto rejected_terminator = data_sections::MaterializationService{}.materialize(embedded_terminator);
    ASSERT_FALSE(rejected_terminator.has_value());
    EXPECT_NE(rejected_terminator.error().message.find("must not contain an END directive"), std::string::npos);

    auto commented_error = make_input();
    commented_error.supporting_code_definitions = ";.ERR <non-strict marker>\n";
    const auto accepted_comment = data_sections::MaterializationService{}.materialize(commented_error);
    ASSERT_TRUE(accepted_comment.has_value()) << accepted_comment.error().message;
    EXPECT_NE(accepted_comment->content.find(";.ERR <non-strict marker>\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, AllowsAnchorsForInitializedVirtualDataTails) {
    const core::AddressSpaceId ram{"ram"};
    core::MemoryRegion region;
    region.id = core::EntityId{"memory_bytes:virtual_tail"};
    region.range = {core::Address{ram, 0x140017c00U}, core::Address{ram, 0x1400189c7U}};
    region.name = ".data";
    region.permissions = {true, true, false};
    region.initialized = true;
    region.file_backed = false;

    EXPECT_TRUE(data_sections::can_emit_section_address_anchor(region));

    region.initialized = false;
    EXPECT_FALSE(data_sections::can_emit_section_address_anchor(region));
    region.initialized = true;
    region.permissions.executable = true;
    EXPECT_FALSE(data_sections::can_emit_section_address_anchor(region));
}

TEST(MasmDataSectionMaterialization, PreparesBoundedStringObjectAnnotationsFromTypedFacts) {
    core::DataTypeDescriptor ansi_string;
    ansi_string.id = "type.ansi_string";
    ansi_string.name = "CString";
    core::DataTypeDescriptor unicode_string;
    unicode_string.id = "type.unicode_string";
    unicode_string.name = "unknown";
    unicode_string.source_name = "UnicodeString";
    const std::array types{ansi_string, unicode_string};

    data_sections::DataObjectRoot ansi_root;
    ansi_root.data_type_id = ansi_string.id;
    ansi_root.display_type_name = std::string(250U, 'A');
    ansi_root.string_text = std::string(511U, 'x') + "\xE2\x82\xAC";
    data_sections::truncate_comment_text(ansi_root.display_type_name,
                                         data_sections::maximum_data_object_display_comment_bytes);
    data_sections::truncate_comment_text(ansi_root.string_text,
                                         data_sections::maximum_data_object_string_comment_bytes);

    data_sections::DataObjectRoot unicode_root;
    unicode_root.data_type_id = unicode_string.id;
    unicode_root.string_value = true;
    unicode_root.display_type_name = "wide text";

    std::array roots{ansi_root, unicode_root};
    const auto summary = data_sections::classify_data_object_strings(roots, types);

    EXPECT_EQ(summary.string_count, 2U);
    EXPECT_EQ(summary.unicode_string_count, 1U);
    EXPECT_TRUE(roots[0].string_value);
    EXPECT_FALSE(roots[0].unicode_string);
    EXPECT_TRUE(roots[0].display_type_name.empty());
    EXPECT_EQ(roots[0].string_text.size(), 511U);
    EXPECT_TRUE(roots[1].unicode_string);
    EXPECT_TRUE(roots[1].display_type_name.empty());
}

TEST(MasmDataSectionMaterialization, JoinsContiguousFileBackedAndVirtualRegionsInOnePeSection) {
    const core::AddressSpaceId ram{"ram"};
    core::MemoryRegion file_data;
    file_data.id = core::EntityId{"memory_bytes:file_data"};
    file_data.range = {core::Address{ram, 0x140017000U}, core::Address{ram, 0x140017bffU}};
    file_data.name = ".data";
    file_data.permissions = {true, true, false};
    file_data.initialized = true;
    file_data.file_backed = true;

    core::MemoryRegion virtual_tail = file_data;
    virtual_tail.id = core::EntityId{"memory_bytes:virtual_tail"};
    virtual_tail.range = {core::Address{ram, 0x140017c00U}, core::Address{ram, 0x1400189c7U}};
    virtual_tail.file_backed = false;
    const std::array regions{file_data, virtual_tail};

    EXPECT_TRUE(data_sections::share_contiguous_pe_section(
        regions, core::Address{ram, 0x140017ac0U}, core::Address{ram, 0x140017e60U}));

    auto gap = virtual_tail;
    gap.range.start.offset += 1U;
    const std::array discontiguous{file_data, gap};
    EXPECT_FALSE(data_sections::share_contiguous_pe_section(
        discontiguous, core::Address{ram, 0x140017ac0U}, core::Address{ram, 0x140017e60U}));

    auto other_section = virtual_tail;
    other_section.name = ".rdata";
    const std::array split_sections{file_data, other_section};
    EXPECT_FALSE(data_sections::share_contiguous_pe_section(
        split_sections, core::Address{ram, 0x140017ac0U}, core::Address{ram, 0x140017e60U}));
}

TEST(MasmDataSectionMaterialization, OverlaysGlobalLabelsOnOriginalBytesWithoutChangingLayout) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140020000U};
    input.original_bytes = {0x11U, 0x22U, 0x33U, 0x44U, 0x01U, 0x00U, 0x00U, 0x00U};
    input.symbols.push_back({4U, "?g_first@@3HA", data_sections::SymbolKind::global, "g_first"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relative_path, "asm/data.asm");
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_NE(output->content.find("READ WRITE ALIAS(\".data\") 'DATA'"), std::string::npos);
    EXPECT_NE(output->content.find(
                  "\n\nPUBLIC ?g_first@@3HA\n; global g_first (type unavailable)\n?g_first@@3HA LABEL BYTE\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("DB 11h,22h,33h,44h ; Address: 0x140020000\n"), std::string::npos);
    EXPECT_NE(output->content.find("?g_first@@3HA LABEL BYTE\n"
                                   "CHECK_OFFSET recode_data_start, 4h\nDB 1h,0h,0h,0h ; Address: 0x140020004\n"
                                   "CHECK_OFFSET recode_data_start, 8h\nrecode_data_end LABEL BYTE\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("#include"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, EmitsAssemblyTimeChecksForSymbolsStorageAndSectionExtent) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140025000U};
    input.original_bytes = {0x11U, 0x22U, 0x33U, 0x44U, 0x01U, 0x00U, 0x00U, 0x00U};
    input.symbols.push_back({4U, "?g_checked@@3HA", data_sections::SymbolKind::global, "g_checked"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("CHECK_OFFSET MACRO base_label, expected_offset\n"
                                   "    .ERRNZ (($ - base_label) - expected_offset)\n"
                                   "ENDM\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("recode_data_start LABEL BYTE\n"
                                   "DB 11h,22h,33h,44h ; Address: 0x140025000\n"
                                   "\n"
                                   "PUBLIC ?g_checked@@3HA\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("?g_checked@@3HA LABEL BYTE\n"
                                   "CHECK_OFFSET recode_data_start, 4h\n"
                                   "DB 1h,0h,0h,0h ; Address: 0x140025004\n"
                                   "CHECK_OFFSET recode_data_start, 8h\n"
                                   "recode_data_end LABEL BYTE\n"),
              std::string::npos);
}

TEST(MasmDataSectionMaterialization, RendersNestedStructuresAndArraysWithTabsWithoutMovingStorage) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140040000U};
    input.original_bytes.resize(24U);
    for (std::size_t index{}; index < input.original_bytes.size(); ++index)
        input.original_bytes[index] = static_cast<std::uint8_t>(index + 1U);

    core::DataTypeDescriptor scalar;
    scalar.id = "u32";
    scalar.name = "uint32_t";
    scalar.kind = core::DataTypeKind::unsigned_integer;
    scalar.size = 4U;
    core::DataTypeDescriptor coordinates;
    coordinates.id = "coordinates";
    coordinates.name = "coordinates";
    coordinates.kind = core::DataTypeKind::array;
    coordinates.element_type = scalar.id;
    coordinates.element_count = 2U;
    coordinates.size = 8U;
    core::DataTypeDescriptor row;
    row.id = "row";
    row.name = "Row";
    row.kind = core::DataTypeKind::structure;
    row.size = 12U;
    row.fields = {{"row.id", "id", scalar.id, 0U, 4U}, {"row.coordinates", "coordinates", coordinates.id, 4U, 8U}};
    core::DataTypeDescriptor rows;
    rows.id = "rows";
    rows.name = "Rows";
    rows.kind = core::DataTypeKind::array;
    rows.element_type = row.id;
    rows.element_count = 2U;
    rows.size = 24U;
    const std::array types{scalar, coordinates, row, rows};
    input.data_types = types;
    input.symbols.push_back(
        {0U, "?g_rows@@3URows@@A", data_sections::SymbolKind::global, "g_rows", rows.id, rows.size});
    input.relocations.push_back({4U, 4U, data_sections::RelocationEncoding::image_relative, "?callback@@YAXXZ",
                                 data_sections::SymbolKind::function, "callback", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; Row g_rows[2] (24 bytes)\n"), std::string::npos);
    EXPECT_NE(output->content.find("\t; [0] : Row\n\t\t; + id : uint32_t\n"), std::string::npos);
    EXPECT_NE(output->content.find("\t\t; + coordinates : uint32_t[2]\n\t\t\t; [0] : uint32_t\n"), std::string::npos);
    EXPECT_EQ(output->content.find(": unknown"), std::string::npos);
    EXPECT_NE(output->content.find("?g_rows@@3URows@@A LABEL BYTE\n\t; [0] : Row\n"), std::string::npos);
    EXPECT_NE(output->content.find("\t\t\t; [0] : uint32_t\n\t\t\t; Reference: callback\n"
                                   "\t\t\tDD IMAGEREL ?callback@@YAXXZ ; Address: 0x140040004\n"
                                   "\t\t\tCHECK_OFFSET recode_rdata_start, 8h\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_rdata_start, 18h\n\nrecode_rdata_end LABEL BYTE\n"),
              std::string::npos);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size() - 4U);
}

TEST(MasmDataSectionMaterialization, QualifiesTypesAndRecursivelyLaysOutPlaceholderPointerArrays) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140041000U};
    input.original_bytes.resize(16U);

    core::DataTypeDescriptor character;
    character.id = "char";
    character.name = "char";
    character.kind = core::DataTypeKind::signed_integer;
    character.size = 1U;
    core::DataTypeDescriptor pointer;
    pointer.id = "pointer.placeholder";
    pointer.name = "ghidra_type_123";
    pointer.source_name = pointer.name;
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = character.id;
    // The source pointer descriptor omitted its target-width size. The array extent still determines its stride.
    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "pointer.array";
    pointer_array.name = "ghidra_type_124";
    pointer_array.source_name = pointer_array.name;
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.element_type = pointer.id;
    pointer_array.element_count = 2U;
    // Keep the array's declared size unavailable to exercise inference from the containing field extent.
    pointer_array.size = 0U;
    core::DataTypeDescriptor containing;
    containing.id = "acrt.time_data";
    containing.name = "__crt_lc_time_data";
    containing.source_name = containing.name;
    containing.namespace_name = "acrt";
    containing.kind = core::DataTypeKind::structure;
    containing.size = 16U;
    containing.fields = {{"time.days", "days", pointer_array.id, 0U, 16U}};
    const std::array types{character, pointer, pointer_array, containing};
    input.data_types = types;
    input.data_objects.push_back({0U, 16U, containing.id, "__crt_lc_time_data"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; struct acrt::__crt_lc_time_data (16 bytes)\n"), std::string::npos);
    EXPECT_NE(output->content.find("; + days : char*[2]\n\t\t; [0] : char*\n"
                                   "\t\tDB 8 DUP (0h) ; Address: 0x140041000\n"
                                   "\t\t; [1] : char*\n"), std::string::npos);
    EXPECT_EQ(output->content.find("ghidra_type_"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, RendersAnonymousTypedDataObjectsWithoutInventingLabels) {
    data_sections::Input input;
    input.section_name = "Headers";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140000000U};
    input.original_bytes = {0x4DU, 0x5AU, 0x90U, 0x00U, 0x03U, 0x00U, 0x00U, 0x00U,
                            0x00U, 0x00U, 0x00U, 0x00U, 0xFFU, 0xFFU, 0x00U, 0x00U,
                            0xA5U, 0x5AU};

    core::DataTypeDescriptor byte;
    byte.id = "u8";
    byte.name = "uint1";
    byte.kind = core::DataTypeKind::unsigned_integer;
    byte.size = 1U;
    core::DataTypeDescriptor word;
    word.id = "u16";
    word.name = "uint2";
    word.kind = core::DataTypeKind::unsigned_integer;
    word.size = 2U;
    core::DataTypeDescriptor reserved;
    reserved.id = "u8x4";
    reserved.name = "uint1[4]";
    reserved.kind = core::DataTypeKind::array;
    reserved.element_type = byte.id;
    reserved.element_count = 4U;
    reserved.size = 4U;
    core::DataTypeDescriptor dos_header;
    dos_header.id = "image_dos_header";
    dos_header.name = "IMAGE_DOS_HEADER";
    dos_header.source_name = "IMAGE_DOS_HEADER";
    dos_header.namespace_name = "DOS::IMAGE";
    dos_header.kind = core::DataTypeKind::structure;
    dos_header.size = 16U;
    dos_header.fields = {{"e_magic", "e_magic", word.id, 0U, 2U},
                         {"e_res", "e_res", reserved.id, 12U, 4U}};
    const std::array types{byte, word, reserved, dos_header};
    input.data_types = types;
    input.data_objects.push_back({0U, 16U, dos_header.id, "IMAGE_DOS_HEADER"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; struct DOS::IMAGE::IMAGE_DOS_HEADER (16 bytes)\n\t; + e_magic : uint2\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("\t; + e_res : uint1[4]\n\t\t; [0] : uint1\n"), std::string::npos);
    EXPECT_NE(output->content.find("DB 4Dh,5Ah ; Address: 0x140000000\n"), std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_Headers_start, 10h\n\n"
                                   "DB 0A5h,5Ah ; Address: 0x140000010\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC IMAGE_DOS_HEADER"), std::string::npos);
    EXPECT_EQ(output->content.find("IMAGE_DOS_HEADER LABEL BYTE"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, RendersCStringAndUnicodeDataObjectsAsEscapedCommentsAndSeparateBlocks) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes = {0x11U, 0x22U, 0x41U, 0x22U, 0x0AU, 0x42U, 0xEAU, 0x96U, 0x00U, 0x00U, 0x99U};
    input.data_objects.push_back({2U, 4U, {}, {}, true, false, "A\"\nB"});
    input.data_objects.push_back({6U, 4U, {}, {}, true, true, "雪"});

    core::DataTypeDescriptor byte_type;
    byte_type.id = "uint1";
    byte_type.name = "uint1";
    byte_type.kind = core::DataTypeKind::unsigned_integer;
    byte_type.size = 1U;
    core::DataTypeDescriptor array_type;
    array_type.id = "uint1[4]";
    array_type.name = "uint1[4]";
    array_type.kind = core::DataTypeKind::array;
    array_type.element_type = byte_type.id;
    array_type.element_count = 4U;
    array_type.size = 4U;
    const std::array types{byte_type, array_type};
    input.data_types = types;
    input.data_objects[0].data_type_id = array_type.id;
    input.data_objects[1].data_type_id = array_type.id;    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("DB 11h,22h ; Address: 0x140050000\n\n"
                                   "; C string: \"A\\\"\\nB\" (4 bytes)\n"
                                   "DB 41h,22h,0Ah,42h ; Address: 0x140050002\n"
                                   "CHECK_OFFSET recode_rdata_start, 6h\n\n"
                                   "; Unicode string: \"雪\" (4 bytes)\n"
                                   "DB 0EAh,96h,0h,0h ; Address: 0x140050006\n"
                                   "CHECK_OFFSET recode_rdata_start, 0Ah\n\n"
                                   "DB 99h ; Address: 0x14005000A\n"),
              std::string::npos);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_EQ(output->content.find("; [0] : uint1"), std::string::npos);
    EXPECT_NE(output->content.find("PUBLIC recode_rdata_start\n"), std::string::npos);
    EXPECT_EQ(output->content.find("C string LABEL BYTE"), std::string::npos);
    EXPECT_EQ(output->content.find("Unicode string LABEL BYTE"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, KeepsEscapedStringCommentWithinMasmLineLimit) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes.resize(data_sections::maximum_data_object_string_comment_bytes, 0x41U);
    input.data_objects.push_back({0U, input.original_bytes.size(), {}, {}, true, false,
                                  std::string(input.original_bytes.size(), 'A')});

    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    const auto comment_start = output->content.find("; C string: ");
    ASSERT_NE(comment_start, std::string::npos);
    const auto comment_end = output->content.find('\n', comment_start);
    ASSERT_NE(comment_end, std::string::npos);
    EXPECT_LT(comment_end - comment_start, 512U);
}

TEST(MasmDataSectionMaterialization, SeparatesTypedGlobalExtentFromFollowingSectionBytes) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140040100U};
    input.original_bytes = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
    core::DataTypeDescriptor scalar;
    scalar.id = "u32";
    scalar.name = "uint32_t";
    scalar.kind = core::DataTypeKind::unsigned_integer;
    scalar.size = 4U;
    input.data_types = std::span{&scalar, 1U};
    input.symbols.push_back({0U, "?g_value@@3KA", data_sections::SymbolKind::global, "g_value", scalar.id, 8U});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("recode_data_start LABEL BYTE\n\nPUBLIC ?g_value@@3KA\n"), std::string::npos);
    EXPECT_NE(output->content.find("?g_value@@3KA LABEL BYTE\nDB 1h,2h,3h,4h ; Address: 0x140040100\n"
                                   "CHECK_OFFSET recode_data_start, 4h\n\n"
                                   "DB 5h,6h,7h,8h ; Address: 0x140040104\n"),
              std::string::npos);
}

TEST(MasmDataSectionMaterialization, UsesDeclaredTypedefSizeInGlobalLabelComment) {
    data_sections::Input input;
    input.section_name = ".rsrc";
    input.start = {core::AddressSpaceId{"ram"}, 0x140041200U};
    input.original_bytes.resize(16U, 0U);

    core::DataTypeDescriptor base;
    base.id = "resource_payload";
    base.name = "ResourcePayloadBase";
    base.kind = core::DataTypeKind::unknown;

    core::DataTypeDescriptor resource;
    resource.id = "dialog_resource";
    resource.name = "DialogResource";
    resource.kind = core::DataTypeKind::typedef_type;
    resource.element_type = base.id;
    resource.size = 12U;
    const std::array types{base, resource};
    input.data_types = types;
    input.symbols.push_back({0U, "?Rsrc_Dialog_c9_409@@3PAEA", data_sections::SymbolKind::global,
                             "Rsrc_Dialog_c9_409", resource.id});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; DialogResource Rsrc_Dialog_c9_409 (12 bytes)\n"), std::string::npos);
    EXPECT_NE(output->content.find("?Rsrc_Dialog_c9_409@@3PAEA LABEL BYTE\nDB "), std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_rsrc_start, 0Ch\n\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, ShowsInferredSpanForGlobalWithoutRecoveredSize) {
    data_sections::Input input;
    input.section_name = ".rsrc";
    input.start = {core::AddressSpaceId{"ram"}, 0x140041300U};
    input.original_bytes.resize(16U, 0U);

    core::DataTypeDescriptor resource;
    resource.id = "dialog_resource";
    resource.name = "DialogResource";
    resource.kind = core::DataTypeKind::unknown;
    input.data_types = std::span{&resource, 1U};
    input.symbols.push_back({0U, "?Rsrc_Dialog_c9_409@@3PAEA", data_sections::SymbolKind::global,
                             "Rsrc_Dialog_c9_409", resource.id});
    input.symbols.push_back({12U, "?next_resource@@3PAEA", data_sections::SymbolKind::global, "next_resource"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; DialogResource Rsrc_Dialog_c9_409 (12 bytes, inferred to next global label)\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("?Rsrc_Dialog_c9_409@@3PAEA LABEL BYTE\nDB "), std::string::npos);
    EXPECT_EQ(output->content.find("?Rsrc_Dialog_c9_409@@3PAEA LABEL BYTE\n"
                                   "CHECK_OFFSET recode_rsrc_start, 0h\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_rsrc_start, 0Ch\n\nPUBLIC ?next_resource@@3PAEA\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_rsrc_start, 10h\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, SeparatesRawBytesAfterSymbolicRelocations) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140040200U};
    input.original_bytes = {0U, 0U, 0U, 0U, 0x11U, 0x22U, 0x33U, 0x44U};
    input.relocations.push_back({0U, 4U, data_sections::RelocationEncoding::image_relative, "?target@@3HA",
                                 data_sections::SymbolKind::global, "target", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("DD IMAGEREL ?target@@3HA ; Address: 0x140040200\n"
                                   "CHECK_OFFSET recode_rdata_start, 4h\n\n"
                                   "DB 11h,22h,33h,44h ; Address: 0x140040204\n"),
              std::string::npos);
}

TEST(MasmDataSectionMaterialization, UsesCxxStyleCommentsForStructsAndDistinguishesFunctions) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140041000U};
    input.original_bytes.resize(16U, 0U);
    core::DataTypeDescriptor node;
    node.id = "node";
    node.name = "SnapshotLinkNode";
    node.namespace_name = "snapshot";
    node.kind = core::DataTypeKind::structure;
    node.size = 8U;
    core::DataTypeDescriptor function_type;
    function_type.id = "tick_signature";
    function_type.name = "uint32_t()";
    function_type.kind = core::DataTypeKind::function_definition;
    const std::array types{node, function_type};
    input.data_types = types;
    input.symbols.push_back({0U, "?retarget_old@snapshot@@3U", data_sections::SymbolKind::global,
                             "snapshot::retarget_old", node.id, node.size});
    input.symbols.push_back(
        {8U, "?tick@snapshot@@YAIXZ", data_sections::SymbolKind::function, "snapshot::tick", function_type.id, 0U});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; struct snapshot::SnapshotLinkNode (8 bytes)\n"), std::string::npos);
    EXPECT_NE(output->content.find("; function snapshot::tick : uint32_t()\n"), std::string::npos);
    EXPECT_EQ(output->content.find("Global/function"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, FormatsHexLiteralsWithLeadingLettersAsValidMasmNumbers) {
    data_sections::Input input;
    input.section_name = "Headers";
    input.start = {core::AddressSpaceId{"ram"}, 0x140000000U};
    input.original_bytes.resize(0xC1U, 0U);
    input.original_bytes[0U] = 0x0EU;
    input.original_bytes[1U] = 0x0AU;
    input.original_bytes[2U] = 0xCAU;

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("DB 0Eh,0Ah,0CAh"), std::string::npos);
    EXPECT_NE(output->content.find("CHECK_OFFSET recode_Headers_start, 0C1h\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, SplitsRawByteListsIntoAssemblerSizedStatements) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140000000U};
    input.original_bytes.resize(64U);
    for (std::size_t index{}; index < input.original_bytes.size(); ++index)
        input.original_bytes[index] = static_cast<std::uint8_t>(index);

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    std::size_t raw_statements{};
    std::istringstream lines{output->content};
    for (std::string line; std::getline(lines, line);) {
        if (!line.starts_with("DB "))
            continue;
        ++raw_statements;
        EXPECT_LE(static_cast<std::size_t>(std::ranges::count(line, ',')) + 1U, 16U) << line;
    }
    EXPECT_EQ(raw_statements, 4U);
    EXPECT_NE(output->content.find(" ; Address: 0x140000010\n"), std::string::npos);
    EXPECT_NE(output->content.find(" ; Address: 0x140000030\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, EmitsEvidenceBackedGlobalAndFunctionRelocations) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140030000U};
    input.original_bytes.resize(16U, 0U);
    input.symbols.push_back({8U, "?g_target@@3HA", data_sections::SymbolKind::global, "g_target"});
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?g_target@@3HA",
                                 data_sections::SymbolKind::global, "g_target", 4});
    input.relocations.push_back({8U, 4U, data_sections::RelocationEncoding::image_relative, "?fn_target@@YAXXZ",
                                 data_sections::SymbolKind::function, "ns::fn_target", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->raw_byte_count, 4U);
    EXPECT_EQ(output->relocation_count, 2U);
    EXPECT_NE(output->content.find("EXTERN ?fn_target@@YAXXZ:PROC\n"), std::string::npos);
    EXPECT_NE(output->content.find("\n; Reference: g_target\nDQ OFFSET ?g_target@@3HA + 4h ; Address: 0x140030000\n"
                                   "CHECK_OFFSET recode_rdata_start, 8h\n"),
              std::string::npos);
    EXPECT_NE(
        output->content.find("\n; Reference: ns::fn_target\nDD IMAGEREL ?fn_target@@YAXXZ ; Address: 0x140030008\n"
                             "CHECK_OFFSET recode_rdata_start, 0Ch\n"),
        std::string::npos);
    EXPECT_NE(output->content.find("READ ALIAS(\".rdata\") 'CONST'"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, KeepsRvaAndAdjacentSizeAsSeparateFourByteFields) {
    data_sections::Input input;
    input.section_name = "Headers";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140000198U};
    input.original_bytes = {0x00U, 0x90U, 0x01U, 0x00U, 0x34U, 0x12U, 0x00U, 0x00U};
    input.relocations.push_back({0U, 4U, data_sections::RelocationEncoding::image_relative, "?export_directory@@3HA",
                                 data_sections::SymbolKind::global, "export_directory", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find(
                  "\n; Reference: export_directory\nDD IMAGEREL ?export_directory@@3HA ; Address: 0x140000198\n"
                  "CHECK_OFFSET recode_Headers_start, 4h\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("DB 34h,12h,0h,0h ; Address: 0x14000019C\n"), std::string::npos) << output->content;
    EXPECT_EQ(output->content.find("DQ OFFSET ?export_directory@@3HA"), std::string::npos);
    EXPECT_EQ(output->raw_byte_count, 4U);
    EXPECT_EQ(output->relocation_count, 1U);
}

TEST(MasmDataSectionMaterialization, PreservesDistinctOriginalCoffSectionAliases) {
    data_sections::Input writable;
    writable.section_name = ".fptable";
    writable.start = {core::AddressSpaceId{"ram"}, 0x1402E0000U};
    writable.original_bytes.resize(0x100U, 0U);

    const auto writable_output = data_sections::MaterializationService{}.materialize(writable);

    ASSERT_TRUE(writable_output) << writable_output.error().message;
    EXPECT_NE(writable_output->content.find("READ WRITE ALIAS(\".fptable\") 'DATA'"), std::string::npos);

    data_sections::Input read_only;
    read_only.section_name = ".reloc";
    read_only.kind = data_sections::SectionKind::read_only;
    read_only.start = {core::AddressSpaceId{"ram"}, 0x1402E1000U};
    read_only.original_bytes.resize(0x80U, 0U);

    const auto read_only_output = data_sections::MaterializationService{}.materialize(read_only);

    ASSERT_TRUE(read_only_output) << read_only_output.error().message;
    EXPECT_NE(read_only_output->content.find("READ ALIAS(\".rcdrl\") 'CONST'"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, IsolatesLinkerManagedPeSectionsFromGeneratedCoffMetadata) {
    const auto materialize = [](std::string section_name) {
        data_sections::Input input;
        input.section_name = std::move(section_name);
        input.kind = data_sections::SectionKind::read_only;
        input.start = {core::AddressSpaceId{"ram"}, 0x1402E1000U};
        input.original_bytes.resize(0x20U, 0U);
        return data_sections::MaterializationService{}.materialize(input);
    };

    for (const auto& [pe_name, safe_alias] : std::array{
             std::pair{".pdata", ".rcdpd"}, std::pair{".xdata", ".rcdxd"}, std::pair{".reloc", ".rcdrl"},
             std::pair{".drectve", ".rcddr"}, std::pair{".sxdata", ".rcdsx"},
             std::pair{".gfids$y", ".rcdgf"}, std::pair{".giats$y", ".rcdgi"},
             std::pair{".gljmp$y", ".rcdlj"}, std::pair{".gehcont", ".rcdgh"}}) {
        const auto output = materialize(pe_name);
        ASSERT_TRUE(output) << output.error().message << " section=" << pe_name;
        EXPECT_NE(output->content.find("READ ALIAS(\"" + std::string{safe_alias} + "\") 'CONST'"),
                  std::string::npos) << " section=" << pe_name;
        EXPECT_EQ(output->content.find("ALIAS(\"" + std::string{pe_name} + "\")"), std::string::npos)
            << " section=" << pe_name;
    }
}

TEST(MasmDataSectionMaterialization, RejectsSectionNamesThatCannotBeRepresentedAsCoffAliases) {
    data_sections::Input input;
    input.section_name = ".too-long";
    input.start = {core::AddressSpaceId{"ram"}, 0x1402E0000U};
    input.original_bytes.resize(8U, 0U);

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_FALSE(output.has_value());
    EXPECT_NE(output.error().message.find("invalid COFF section name"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, EmitsFourByteFunctionRvaAsImageRelativeAddress) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140019000U};
    input.original_bytes = {0x50U, 0x11U, 0x00U, 0x00U, 0x77U, 0x11U, 0x00U, 0x00U, 0x64U, 0x11U, 0x00U, 0x00U};
    input.relocations.push_back({0U, 4U, data_sections::RelocationEncoding::image_relative, "?recursive_score@@YAHH@Z",
                                 data_sections::SymbolKind::function, "recursive_score", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find(
                  "\n; Reference: recursive_score\nDD IMAGEREL ?recursive_score@@YAHH@Z ; Address: 0x140019000\n"
                  "CHECK_OFFSET recode_rdata_start, 4h\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("DB 77h,11h,0h,0h,64h,11h,0h,0h ; Address: 0x140019004\n"), std::string::npos);
    EXPECT_EQ(output->raw_byte_count, 8U);
    EXPECT_EQ(output->relocation_count, 1U);
}

/// Ensures an unresolved pointer is marked with a hard MASM error at its storage offset, preventing a successful assembly.
TEST(MasmDataSectionMaterialization, EmitsAssemblyErrorForUnresolvedReferenceFields) {
    data_sections::Input input;
    input.non_strict_errors = false;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140019000U};
    input.original_bytes = {0x50U, 0x11U, 0x00U, 0x00U, 0x77U, 0x11U, 0x00U, 0x00U, 0x64U, 0x11U, 0x00U, 0x00U};
    input.unresolved_reference_fields.push_back(
        {0U, 4U, "Function pointer to recursive_score; source declaration is not materialized"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_FALSE(output->compile_ready);
    EXPECT_NE(output->content.find(".ERR <Unresolved MASM reference at address 140019000h>\n"
                                   "DB 50h,11h,0h,0h ; Address: 0x140019000\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("recode_code_ref_"), std::string::npos);
    EXPECT_NE(output->content.find("DB 77h,11h,0h,0h,64h,11h,0h,0h ; Address: 0x140019004\n"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, KeepsImportedIatBytesAndAddsConciseEnglishComment) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x140040000U};
    input.original_bytes = {0x01U, 0x02U, 0x10U, 0x20U, 0x30U, 0x40U, 0x50U, 0x60U,
                            0x70U, 0x80U, 0x90U, 0x05U, 0x06U, 0x07U, 0x08U, 0x09U};
    input.import_slots.push_back({2U, 8U, {}, "GetTickCount", "ghidra-import-iat:GetTickCount"});
    for (std::uint64_t offset = 2U; offset < 10U; ++offset)
        input.data_objects.push_back({offset, 1U, {}, "void_t*", false, false, {}});
    input.relocations.push_back({2U, 8U, data_sections::RelocationEncoding::pointer, "__imp_GetTickCount",
                                 data_sections::SymbolKind::function, "GetTickCount", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_NE(output->content.find("; IAT slot for imported API: GetTickCount (8 bytes); original bytes retained."),
              std::string::npos);
    EXPECT_NE(output->content.find("; IAT slot for imported API: GetTickCount (8 bytes); original bytes retained.\n"
                                   "DB 10h,20h,30h,40h,50h,60h,70h,80h ; Address: 0x140040002\n"
                                   "CHECK_OFFSET recode_rdata_start, 0Ah\n"),
              std::string::npos)
        << output->content;
    EXPECT_EQ(output->content.find("void_t*"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN __imp_GetTickCount"), std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC __imp_GetTickCount"), std::string::npos);
    EXPECT_EQ(output->content.find("IMAGEREL __imp_GetTickCount"), std::string::npos);
    EXPECT_EQ(output->content.find("OFFSET __imp_GetTickCount"), std::string::npos);
    EXPECT_NE(output->content.find("DB 90h,5h,6h,7h,8h,9h ; Address: 0x14004000A"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, RejectsPartiallyOverlappingImportAndRelocationClaims) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x140040000U};
    input.original_bytes.resize(16U, 0xCCU);
    input.import_slots.push_back({2U, 8U, {}, "GetTickCount", "ghidra-import-iat:GetTickCount"});
    input.relocations.push_back({4U, 8U, data_sections::RelocationEncoding::pointer, "__imp_GetTickCount",
                                 data_sections::SymbolKind::function, "GetTickCount", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready); // Non-strict diagnostics remain comments.
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    ASSERT_EQ(output->diagnostics.size(), 1U);
    EXPECT_NE(output->diagnostics.front().find("Overlapping relocation or storage fields"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, RetainsBytesAndReportsOverlappingRelocations) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes.resize(16U, 0xCCU);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?first@@3HA",
                                 data_sections::SymbolKind::global, "first", 0});
    input.relocations.push_back({4U, 8U, data_sections::RelocationEncoding::pointer, "?second@@3HA",
                                 data_sections::SymbolKind::global, "second", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_TRUE(output->compile_ready); // Diagnostic source remains assemblable in non-strict mode.
    ASSERT_EQ(output->diagnostics.size(), 1U);
    EXPECT_NE(output->diagnostics.front().find("Overlapping relocation"), std::string::npos);
    EXPECT_EQ(output->content.find("DQ OFFSET"), std::string::npos);

    input.non_strict_errors = false;
    const auto strict = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(strict);
    EXPECT_FALSE(strict->compile_ready);
    EXPECT_TRUE(strict->has_materialization_errors);
    EXPECT_NE(strict->content.find(".ERR <Conflicting or invalid MASM storage fields>"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, RejectsTransitiveOverlapButKeepsAdjacentRelocations) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes.resize(32U, 0xCCU);
    for (const auto offset : {0U, 4U, 10U, 18U})
        input.relocations.push_back({offset, 8U, data_sections::RelocationEncoding::pointer,
                                     "?target@@3HA", data_sections::SymbolKind::global, "target", 0});
    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    EXPECT_EQ(output->relocation_count, 1U);
    EXPECT_EQ(output->raw_byte_count, 24U);
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_NE(output->content.find("DQ OFFSET ?target@@3HA ; Address: 0x140050012"), std::string::npos);
    std::ranges::reverse(input.relocations);
    const auto reversed = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(reversed);
    EXPECT_EQ(reversed->content, output->content);
}

TEST(MasmDataSectionMaterialization, CoalescesEquivalentRelocationClaims) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes.resize(8U);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer,
                                 "?target@@3HA", data_sections::SymbolKind::global, "target", 0});
    input.relocations.push_back(input.relocations.front());
    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    EXPECT_EQ(output->relocation_count, 1U);
    EXPECT_FALSE(output->has_materialization_errors);
}

TEST(MasmDataSectionMaterialization, DoesNotSkipUnresolvedFieldOverlappingSymbolicRelocation) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140050000U};
    input.original_bytes.resize(16U, 0xCCU);
    input.relocations.push_back({4U, 8U, data_sections::RelocationEncoding::pointer,
                                 "?target@@3HA", data_sections::SymbolKind::global, "target", 0});
    input.unresolved_reference_fields.push_back({0U, 8U, "missing"});
    input.unresolved_reference_fields.push_back({6U, 8U, "also missing"});
    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_EQ(output->raw_byte_count, 16U);
    EXPECT_NE(output->content.find("Unresolved MASM reference at address 140050000h"), std::string::npos);
    EXPECT_NE(output->content.find("Unresolved MASM reference at address 140050006h"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, KeepsOriginalBytesWhenALabelFallsInsideRelocationStorage) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140055000U};
    input.original_bytes = {0x10U, 0x11U, 0x12U, 0x13U, 0x20U, 0x21U, 0x22U, 0x23U,
                            0x30U, 0x31U, 0x32U, 0x33U, 0x40U, 0x41U, 0x42U, 0x43U};
    input.symbols.push_back({4U, "?g_inner@@3HA", data_sections::SymbolKind::global, "g_inner"});
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?g_target@@3HA",
                                 data_sections::SymbolKind::global, "g_target", 0});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relocation_count, 0U);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_TRUE(output->has_materialization_errors);
    ASSERT_EQ(output->diagnostics.size(), 1U);
    EXPECT_NE(output->diagnostics.front().find("Symbol label inside relocation"), std::string::npos);
    EXPECT_EQ(output->content.find("DQ OFFSET ?g_target@@3HA"), std::string::npos);
    EXPECT_NE(output->content.find("?g_inner@@3HA LABEL BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("DB 10h,11h,12h,13h ; Address: 0x140055000\n"), std::string::npos);
    EXPECT_NE(output->content.find("; Address: 0x140055004"), std::string::npos);
}

/// A symbolic pointer occupies an indivisible eight-byte field. Interior presentation boundaries must not
/// prevent the following real bytes and an object at the first byte after the relocation from being emitted.
TEST(MasmDataSectionMaterialization, AdvancesPastAnnotationsInsideRelocationStorage) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x140020000U};
    input.original_bytes.resize(16U, 0xabU);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?g_target@@3HA",
                                 data_sections::SymbolKind::global, "target", 0});
    data_sections::DataObjectRoot interior;
    interior.offset = 2U;
    interior.data_size = 3U;
    input.data_objects.push_back(interior);
    auto following = interior;
    following.offset = 8U;
    following.display_type_name = "following_data";
    input.data_objects.push_back(following);
    input.unresolved_reference_fields.push_back({4U, 4U, "interior annotation"});

    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relocation_count, 1U);
    EXPECT_EQ(output->raw_byte_count, 8U);
    EXPECT_NE(output->content.find("following_data"), std::string::npos);
    EXPECT_EQ(output->content.find("interior annotation"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, DoesNotSuppressMandatoryPeFieldsInsideAnotherRelocation) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x140020000U};
    input.original_bytes.resize(16U, 0xabU);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?g_target@@3HA",
                                 data_sections::SymbolKind::global, "target", 0});
    input.unresolved_reference_fields.push_back({4U, 4U, "mandatory field", {}, true});
    input.unresolved_reference_fields.push_back({4U, 4U, "weak annotation"});
    for (int permutation{}; permutation < 2; ++permutation) {
        const auto output = data_sections::MaterializationService{}.materialize(input);
        ASSERT_TRUE(output);
        EXPECT_EQ(output->relocation_count, 0U);
        EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
        EXPECT_TRUE(output->has_materialization_errors);
        std::ranges::reverse(input.unresolved_reference_fields);
    }
    input.non_strict_errors = false;
    const auto strict = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(strict);
    EXPECT_FALSE(strict->compile_ready);
}

TEST(MasmDataSectionMaterialization, RelocationReplacesOverlappingOneByteTypedRootComment) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x14000c368U};
    input.original_bytes.resize(8U, 0xCCU);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?target@@YAXXZ",
                                 data_sections::SymbolKind::function, "target", 0});
    data_sections::DataObjectRoot root;
    root.offset = 0U;
    root.data_size = 1U;
    root.display_type_name = "void*";
    input.data_objects.push_back(root);

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; Reference: target\nDQ OFFSET ?target@@YAXXZ ; Address: 0x14000C368\n"
                                   "CHECK_OFFSET recode_rdata_start, 8h\n"), std::string::npos);
    EXPECT_EQ(output->content.find("void*"), std::string::npos);
    EXPECT_EQ(output->content.find("DB 0CCh ; Address: 0x14000C368"), std::string::npos);
    EXPECT_EQ(output->relocation_count, 1U);
}

TEST(MasmDataSectionMaterialization, KeepsLargerTypedRootCommentAtRelocationStart) {
    data_sections::Input input;
    input.section_name = ".pdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x140019000U};
    input.original_bytes.resize(12U, 0U);
    input.relocations.push_back({0U, 4U, data_sections::RelocationEncoding::image_relative, "?target@@YAXXZ",
                                 data_sections::SymbolKind::function, "target", 0});
    data_sections::DataObjectRoot root;
    root.offset = 0U;
    root.data_size = 12U;
    root.display_type_name = "PE::IMAGE::RUNTIME_FUNCTION_ENTRY";
    input.data_objects.push_back(root);

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; PE::IMAGE::RUNTIME_FUNCTION_ENTRY (12 bytes)"), std::string::npos);
    EXPECT_NE(output->content.find("DD IMAGEREL ?target@@YAXXZ"), std::string::npos);
    EXPECT_EQ(output->relocation_count, 1U);
}

/// Ensures an unresolved full-width pointer emits one assembler error and preserves the field's byte extent.
TEST(MasmDataSectionMaterialization, KeepsUnresolvedReferenceAsOneFullWidthField) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x14000c368U};
    input.original_bytes = {0xB0U, 0x20U, 0x00U, 0x40U, 0x01U, 0x00U, 0x00U, 0x00U};
    input.unresolved_reference_fields.push_back({0U, 8U, "Reference: ram:0x1400020B0"});
    data_sections::DataObjectRoot clipped_root;
    clipped_root.offset = 0U;
    clipped_root.data_size = 1U;
    clipped_root.display_type_name = "void*";
    input.data_objects.push_back(clipped_root);

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    EXPECT_NE(output->content.find(";.ERR <Unresolved MASM reference at address 14000C368h>\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("DB 0B0h,20h,0h,40h,1h,0h,0h,0h ; Address: 0x14000C368\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("DB 0B0h ; Address: 0x14000C368"), std::string::npos);
    EXPECT_EQ(output->content.find("void*"), std::string::npos);
}

/// Section relocations and function companions must use the same portable spelling for a decorated name
/// beyond MASM's identifier budget; ordinary C++ or DLL symbols keep their original identity.
TEST(MasmDataSectionMaterialization, NormalizesLongLinkNamesWithoutChangingShortSymbols) {
    const auto long_name = "?" + std::string(250U, 'x') + "@@YAXXZ";
    const auto shortened = data_sections::assembler_link_name(long_name);
    EXPECT_TRUE(shortened.starts_with("recode_masm_"));
    EXPECT_EQ(shortened.size(), 28U);
    EXPECT_NE(shortened, data_sections::assembler_link_name(long_name + 'a'));
    EXPECT_EQ(data_sections::assembler_link_name("?target@@YAXXZ"), "?target@@YAXXZ");
    EXPECT_EQ(data_sections::assembler_link_name("__imp_GetTickCount"), "__imp_GetTickCount");
}

/// A file-backed extent and a virtual extent may share a name without sharing a COFF provider. The
/// address-derived identity is deterministic and aliases the beginning of the actual emitted bytes.
TEST(MasmDataSectionMaterialization, ExportsOneAnchorForTheExactMappedAddress) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140017c00U};
    input.original_bytes = {0xaaU, 0xbbU};

    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    const auto anchor = data_sections::section_address_anchor(input.section_name);
    EXPECT_EQ(anchor, "recode_data_start");
    EXPECT_EQ(output->content.find("EXTERN " + anchor), std::string::npos);
    EXPECT_NE(output->content.find("PUBLIC " + anchor + '\n' + anchor + " LABEL BYTE\n"), std::string::npos);
    EXPECT_NE(data_sections::section_address_anchor(".rdata"), anchor);
    EXPECT_EQ(data_sections::section_address_anchor(".data", false), "recode_data_virtual_start");
}

TEST(MasmDataSectionMaterialization, UsesItsSectionNameAnchorWithoutSelfExtern) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.start = {core::AddressSpaceId{"ram"}, 0x140017c00U};
    input.original_bytes.resize(16U);
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer,
                                 "recode_rdata_start", data_sections::SymbolKind::global,
                                 "rdata section address", 8});

    const auto output = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("DQ OFFSET recode_rdata_start + 8h"), std::string::npos) << output->content;
    EXPECT_NE(output->content.find("PUBLIC recode_rdata_start\nrecode_rdata_start LABEL BYTE"),
              std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN recode_rdata_start"), std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC recode_rdata_start", output->content.find("PUBLIC recode_rdata_start") + 1U),
              std::string::npos);
}

TEST(MasmDataSectionMaterialization, RenderingIsDeterministicForUnorderedEquivalentFacts) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140060000U};
    input.original_bytes.resize(32U, 0U);
    input.symbols = {{16U, "?g_b@@3HA", data_sections::SymbolKind::global, "g_b"},
                     {4U, "?g_a@@3HA", data_sections::SymbolKind::global, "g_a"}};
    auto shuffled = input;
    std::ranges::reverse(shuffled.symbols);

    const auto first = data_sections::MaterializationService{}.materialize(input);
    const auto second = data_sections::MaterializationService{}.materialize(shuffled);

    ASSERT_TRUE(first) << first.error().message;
    ASSERT_TRUE(second) << second.error().message;
    EXPECT_EQ(first->content, second->content);
}

TEST(MasmDataSectionMaterialization, PlacesOriginalAddressImmediatelyBeforeEveryStorageDirective) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x1400A0000U};
    input.original_bytes.resize(96U, 0x5AU);
    input.symbols.push_back({24U, "?g_overlay@@3HA", data_sections::SymbolKind::global, "g_overlay"});
    input.relocations.push_back({0U, 8U, data_sections::RelocationEncoding::pointer, "?g_target@@3HA",
                                 data_sections::SymbolKind::global, "g_target", 0});
    input.relocations.push_back({40U, 4U, data_sections::RelocationEncoding::image_relative, "?fn_target@@YAXXZ",
                                 data_sections::SymbolKind::function, "fn_target", 0});
    input.import_slots.push_back({64U, 8U, "kernel32.dll", "GetTickCount"});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    std::string previous_line;
    std::size_t storage_directive_count{};
    std::istringstream lines{output->content};
    for (std::string line; std::getline(lines, line); previous_line = line) {
        if (!line.starts_with("DB ") && !line.starts_with("DD ") && !line.starts_with("DQ "))
            continue;
        EXPECT_NE(line.find(" ; Address: 0x"), std::string::npos) << line;
        ++storage_directive_count;
    }
    EXPECT_GE(storage_directive_count, 4U);
}

TEST(MasmDataSectionMaterialization, HandlesTensOfThousandsOfGlobalLabelsInOneSection) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140070000U};
    constexpr std::size_t symbol_count{20000U};
    input.original_bytes.resize(symbol_count * 16U, 0U);
    input.symbols.reserve(symbol_count);
    for (std::size_t index{}; index < symbol_count; ++index)
        input.symbols.push_back({static_cast<std::uint64_t>(index * 16U),
                                 "?g_" + std::to_string(index) + "@@3HA",
                                 data_sections::SymbolKind::global,
                                 {}});

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->raw_byte_count, input.original_bytes.size());
    const auto first = output->content.find("PUBLIC ?g_0@@3HA");
    const auto last = output->content.find("PUBLIC ?g_19999@@3HA");
    ASSERT_NE(first, std::string::npos);
    ASSERT_NE(last, std::string::npos);
    EXPECT_LT(first, last);
}

TEST(MasmDataSectionMaterialization, StopsAppendingBeforeTheOutputBudgetIsExceeded) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140080000U};
    input.original_bytes.resize(4096U, 0xABU);
    input.maximum_output_bytes = 128U;

    const auto output = data_sections::MaterializationService{}.materialize(input);

    ASSERT_FALSE(output);
    EXPECT_EQ(output.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_NE(output.error().message.find("output exceeds its per-file byte budget"), std::string::npos);
}

TEST(MasmDataSectionMaterialization, StreamsThroughBoundedWindowsAndCompressesRepeatedBytes) {
    data_sections::Input input;
    input.section_name = ".data";
    input.start = {core::AddressSpaceId{"ram"}, 0x140090000U};
    input.original_bytes.resize(128U * 1024U, 0U);
    std::ranges::fill(input.original_bytes.begin() + 32U, input.original_bytes.begin() + 64U, 0xA5U);
    input.original_bytes[64U] = 0xFFU;
    input.original_bytes[65U] = 0x10U;

    const auto in_memory = data_sections::MaterializationService{}.materialize(input);
    ASSERT_TRUE(in_memory) << in_memory.error().message;

    auto stream_input = input;
    stream_input.section_size = input.original_bytes.size();
    stream_input.original_bytes.clear();
    std::size_t largest_read{};
    std::size_t sink_calls{};
    std::string streamed_text;
    const data_sections::ByteReader read_bytes = [&](std::uint64_t offset,
                                                     std::span<std::uint8_t> destination) -> core::Result<void> {
        largest_read = std::max(largest_read, destination.size());
        if (offset > input.original_bytes.size() || destination.size() > input.original_bytes.size() - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "out of range"));
        std::ranges::copy(std::span<const std::uint8_t>{input.original_bytes}.subspan(static_cast<std::size_t>(offset),
                                                                                      destination.size()),
                          destination.begin());
        return {};
    };
    const data_sections::TextSink write_text = [&](std::string_view fragment) {
        ++sink_calls;
        streamed_text.append(fragment);
        return true;
    };

    const auto streamed = data_sections::MaterializationService{}.materialize_to(stream_input, read_bytes, write_text);

    ASSERT_TRUE(streamed);
    EXPECT_EQ(streamed->output_byte_count, streamed_text.size());
    EXPECT_EQ(streamed_text, in_memory->content);
    EXPECT_LE(largest_read, 64U * 1024U);
    EXPECT_LT(sink_calls, 32U);
    EXPECT_NE(streamed_text.find("DB 32 DUP (0h) ; Address: 0x140090000"), std::string::npos);
    EXPECT_NE(streamed_text.find("DB 32 DUP (0A5h) ; Address: 0x140090020"), std::string::npos);
    EXPECT_NE(streamed_text.find("DB 0FFh,10h ; Address: 0x140090040"), std::string::npos);
}

TEST(MasmDataSectionChunking, PlansContiguousRangesAroundCompleteOverlappingEntities) {
    constexpr std::uint64_t section_size{12U * 1024U};
    const std::array boundaries{data_sections::SectionChunkBoundary{4088U, 4104U},
                                data_sections::SectionChunkBoundary{4098U, 4112U},
                                data_sections::SectionChunkBoundary{8190U, 8198U}};

    const auto plan = data_sections::plan_section_chunks(section_size, boundaries);

    ASSERT_TRUE(plan);
    ASSERT_GE(plan->size(), 3U);
    EXPECT_EQ(plan->front().begin_offset, 0U);
    EXPECT_EQ(plan->back().end_offset, section_size);
    std::uint64_t covered{};
    for (std::size_t index{}; index < plan->size(); ++index) {
        const auto& range = (*plan)[index];
        EXPECT_EQ(range.part_index, index + 1U);
        EXPECT_EQ(range.begin_offset, covered);
        EXPECT_LT(range.begin_offset, range.end_offset);
        for (const auto& boundary : boundaries)
            EXPECT_FALSE(boundary.begin_offset < range.end_offset && range.end_offset < boundary.end_offset);
        covered = range.end_offset;
    }
    EXPECT_EQ(covered, section_size);
    EXPECT_EQ((*plan)[0].end_offset, 4088U); // The nearest safe boundary is before the overlapping entities.
}

TEST(MasmDataSectionChunking, HandlesExactTargetAndOversizedSingleEntities) {
    const auto exact = data_sections::plan_section_chunks(4096U, {});
    const auto one_over = data_sections::plan_section_chunks(4097U, {});
    const std::array large_entity{data_sections::SectionChunkBoundary{3000U, 9000U}};
    const auto oversized = data_sections::plan_section_chunks(10'000U, large_entity);

    ASSERT_TRUE(exact);
    ASSERT_TRUE(one_over);
    ASSERT_TRUE(oversized);
    EXPECT_EQ(exact->size(), 1U);
    ASSERT_EQ(one_over->size(), 2U);
    EXPECT_EQ((*one_over)[0].end_offset, 4096U);
    EXPECT_EQ((*one_over)[1].begin_offset, 4096U);
    EXPECT_EQ((*one_over)[1].end_offset, 4097U);
    EXPECT_EQ((*oversized)[1].begin_offset, 3000U);
    EXPECT_EQ((*oversized)[1].end_offset, 9000U);
    EXPECT_EQ((*oversized)[1].end_offset - (*oversized)[1].begin_offset, 6000U);
}

TEST(MasmDataSectionChunking, RejectsInvalidAndOutOfSectionBoundaryExtents) {
    const std::array empty_extent{data_sections::SectionChunkBoundary{16U, 16U}};
    const std::array overflowing_extent{data_sections::SectionChunkBoundary{16U, 65U}};

    EXPECT_FALSE(data_sections::plan_section_chunks(64U, empty_extent));
    EXPECT_FALSE(data_sections::plan_section_chunks(64U, overflowing_extent));
    EXPECT_FALSE(data_sections::plan_section_chunks(0U, {}));
    EXPECT_FALSE(data_sections::plan_section_chunks(64U, {}, 0U));
}

TEST(MasmDataSectionChunking, DerivesGlobalObjectAndRelocationExtentsFromRendererFacts) {
    data_sections::Input input;
    input.section_name = ".data";
    input.section_size = 12U * 1024U;
    input.symbols = {{4088U, "g_inferred", data_sections::SymbolKind::global, {}, {}, 0U},
                     {4112U, "g_next", data_sections::SymbolKind::global, {}, {}, 8U}};
    input.data_objects.push_back({8190U, 20U, {}, {}, false, false, {}});
    input.relocations.push_back({10'230U, 8U, data_sections::RelocationEncoding::pointer, "target",
                                 data_sections::SymbolKind::global, "target", 0});
    const std::array reference_boundary{data_sections::SectionChunkBoundary{12'286U, 12'288U}};

    const auto plan = data_sections::plan_input_chunks(input, reference_boundary);

    ASSERT_TRUE(plan);
    for (const auto& range : *plan) {
        EXPECT_FALSE(4088U < range.end_offset && range.end_offset < 4112U);
        EXPECT_FALSE(8190U < range.end_offset && range.end_offset < 8210U);
        EXPECT_FALSE(10'230U < range.end_offset && range.end_offset < 10'238U);
        EXPECT_FALSE(12'286U < range.end_offset && range.end_offset < 12'288U);
    }
}

TEST(MasmDataSectionChunking, PreservesLinkerVisibleStorageExtentAndEmitsItsPublicLabel) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x1400A0000U};
    input.original_bytes.resize(12U * 1024U, 0xA5U);
    input.original_bytes[0] = 0x12U;
    input.original_bytes[1] = 0x34U;
    input.symbols.push_back({4088U, "_tls_used", data_sections::SymbolKind::linker,
                             "PE TLS directory", {}, 40U});

    const auto plan = data_sections::plan_input_chunks(input);
    const auto rendered = data_sections::MaterializationService{}.materialize(input);

    ASSERT_TRUE(plan);
    ASSERT_TRUE(rendered);
    for (const auto& range : *plan)
        EXPECT_FALSE(4088U < range.end_offset && range.end_offset < 4128U);
    EXPECT_NE(rendered->content.find("PUBLIC _tls_used\n"), std::string::npos);
    EXPECT_NE(rendered->content.find("_tls_used LABEL BYTE\n"), std::string::npos);
    EXPECT_NE(rendered->content.find("12h,34h"), std::string::npos);
    EXPECT_EQ(rendered->raw_byte_count, input.original_bytes.size());
}

/// Verifies chained part output omits same-section definitions from EXTERN while retaining cross-section imports.
TEST(MasmDataSectionChunking, RendersIndependentChainPartsWithExactByteCoverage) {
    data_sections::Input input;
    input.section_name = ".rdata";
    input.kind = data_sections::SectionKind::read_only;
    input.start = {core::AddressSpaceId{"ram"}, 0x1400A0000U};
    input.original_bytes.resize(10'000U);
    for (std::size_t index{}; index < input.original_bytes.size(); ++index)
        input.original_bytes[index] = static_cast<std::uint8_t>((index * 37U + 11U) % 251U);
    input.symbols.push_back({4094U, "?g_boundary@@3HA", data_sections::SymbolKind::global, "g_boundary", {}, 8U});
    input.symbols.push_back({5000U, "g_other_part", data_sections::SymbolKind::global, "g_other_part", {}, 4U});
    input.data_objects.push_back({8000U, 100U, {}, {}, false, false, {}});
    input.relocations.push_back({8190U, 8U, data_sections::RelocationEncoding::pointer, "g_other_part",
                                 data_sections::SymbolKind::global, "g_other_part", 0});
    input.relocations.push_back({9000U, 8U, data_sections::RelocationEncoding::pointer, "outside_global",
                                 data_sections::SymbolKind::global, "outside_global", 0});
    const std::array boundaries{data_sections::SectionChunkBoundary{4094U, 4102U},
                                data_sections::SectionChunkBoundary{5000U, 5004U},
                                data_sections::SectionChunkBoundary{8000U, 8100U},
                                data_sections::SectionChunkBoundary{8190U, 8198U},
                                data_sections::SectionChunkBoundary{9000U, 9008U}};
    const auto plan = data_sections::plan_section_chunks(input.original_bytes.size(), boundaries);
    ASSERT_TRUE(plan);

    std::vector<std::uint8_t> byte_reads(input.original_bytes.size(), 0U);
    std::vector<std::string> part_texts;
    std::size_t raw_bytes{};
    for (const auto& range : *plan) {
        std::string part_text;
        const data_sections::ByteReader read_bytes = [&](std::uint64_t offset,
                                                         std::span<std::uint8_t> destination) -> core::Result<void> {
            if (offset < range.begin_offset || offset > range.end_offset ||
                destination.size() > range.end_offset - offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "part read escaped its planned range"));
            for (std::size_t index{}; index < destination.size(); ++index)
                ++byte_reads[static_cast<std::size_t>(offset) + index];
            std::ranges::copy(std::span<const std::uint8_t>{input.original_bytes}.subspan(
                                  static_cast<std::size_t>(offset), destination.size()),
                              destination.begin());
            return {};
        };
        const data_sections::TextSink write_text = [&](std::string_view fragment) {
            part_text.append(fragment);
            return true;
        };
        auto part_input = input;
        if (!(range.begin_offset <= 5000U && 5000U < range.end_offset)) {
            std::erase_if(part_input.symbols, [](const auto& symbol) { return symbol.link_name == "g_other_part"; });
            part_input.sibling_part_symbol_link_names.push_back("g_other_part");
        }
        const auto rendered = data_sections::MaterializationService{}.materialize_to(
            part_input, read_bytes, write_text, range, static_cast<std::uint32_t>(plan->size()));
        ASSERT_TRUE(rendered) << rendered.error().message;
        EXPECT_EQ(rendered->relative_path, data_sections::section_part_relative_path(".rdata", range.part_index));
        EXPECT_EQ(rendered->raw_byte_count, range.end_offset - range.begin_offset);
        if (range.part_index == 1U) {
            EXPECT_NE(part_text.find("\nEND\n"), std::string::npos);
            for (std::uint32_t continuation_part{2U}; continuation_part <= plan->size(); ++continuation_part)
                EXPECT_NE(part_text.find("\nINCLUDE asm\\rdata_part_" + std::to_string(continuation_part) +
                                         ".inc\n"), std::string::npos);
        } else {
            EXPECT_EQ(part_text.find("\nEND\n"), std::string::npos);
            EXPECT_EQ(part_text.find("\nINCLUDE asm\\"), std::string::npos);
        }
        if (range.part_index == 1U) {
            EXPECT_NE(part_text.find("CHECK_OFFSET MACRO base_label, expected_offset\n"
                                     "    .ERRNZ (($ - base_label) - expected_offset)\nENDM\n"),
                      std::string::npos);
            EXPECT_NE(part_text.find("PUBLIC recode_rdata_start"), std::string::npos);
        } else {
            EXPECT_EQ(part_text.find("CHECK_OFFSET MACRO"), std::string::npos);
            EXPECT_EQ(part_text.find("CHECK_OFFSET_"), std::string::npos);
            EXPECT_EQ(part_text.find("PUBLIC recode_rdata_start"), std::string::npos);
        }
        // All section-owned definitions are present in this one included assembly module; redeclaring them as EXTERN
        // would either conflict with an earlier PUBLIC or misclassify a later local definition as another object.
        EXPECT_EQ(part_text.find("EXTERN recode_rdata_start:BYTE"), std::string::npos);
        if (range.begin_offset <= 8190U && 8198U <= range.end_offset) {
            EXPECT_EQ(part_text.find("EXTERN g_other_part:BYTE"), std::string::npos);
            EXPECT_NE(part_text.find("EXTERN outside_global:BYTE"), std::string::npos);
        } else {
            EXPECT_EQ(part_text.find("EXTERN g_other_part:BYTE"), std::string::npos);
            EXPECT_EQ(part_text.find("EXTERN outside_global:BYTE"), std::string::npos);
        }
        raw_bytes += rendered->raw_byte_count;
        part_texts.push_back(std::move(part_text));
    }

    EXPECT_EQ(raw_bytes, input.original_bytes.size());
    EXPECT_TRUE(std::ranges::all_of(byte_reads, [](std::uint8_t count) { return count <= 1U; }));
    EXPECT_EQ(std::ranges::count_if(part_texts, [](const auto& part) {
                  return part.find("CHECK_OFFSET MACRO base_label, expected_offset") != std::string::npos;
              }), 1);
    EXPECT_NE(part_texts[0].find("\nEND\n"), std::string::npos);
    EXPECT_EQ(std::ranges::count_if(part_texts, [](const auto& part) {
                  return part.find("\nEND\n") != std::string::npos;
              }), 1);
}

TEST(MasmDataSectionChunking, UsesArtifactNameForContinuationFilesWhenRegionHasMultipleArtifacts) {
    data_sections::Input input;
    input.section_name = ".data";
    input.artifact_name = "data_rva_140288200";
    input.section_file_backed = false;
    input.start = {core::AddressSpaceId{"ram"}, 0x140288200U};
    input.original_bytes.resize(5'000U, 0xA5U);

    const std::array<data_sections::SectionChunkBoundary, 0> no_boundaries{};
    const auto plan = data_sections::plan_section_chunks(input.original_bytes.size(), no_boundaries);
    ASSERT_TRUE(plan);
    ASSERT_EQ(plan->size(), 2U);

    std::vector<std::string> part_texts;
    for (const auto& range : *plan) {
        std::string part_text;
        const data_sections::ByteReader read_bytes = [&](std::uint64_t offset,
                                                         std::span<std::uint8_t> destination) -> core::Result<void> {
            if (offset > input.original_bytes.size() || destination.size() > input.original_bytes.size() - offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "part read escaped its section"));
            std::ranges::copy(std::span<const std::uint8_t>{input.original_bytes}.subspan(
                                  static_cast<std::size_t>(offset), destination.size()),
                              destination.begin());
            return {};
        };
        const data_sections::TextSink write_text = [&](std::string_view fragment) {
            part_text.append(fragment);
            return true;
        };
        const auto rendered = data_sections::MaterializationService{}.materialize_to(
            input, read_bytes, write_text, range, static_cast<std::uint32_t>(plan->size()));
        ASSERT_TRUE(rendered) << rendered.error().message;
        EXPECT_EQ(rendered->relative_path,
                  data_sections::section_part_relative_path(input.artifact_name, range.part_index));
        if (range.part_index == 1U) {
            EXPECT_NE(part_text.find("recode_data_virtual_start"), std::string::npos);
            EXPECT_NE(part_text.find("INCLUDE asm\\data_rva_140288200_part_2.inc"), std::string::npos);
            EXPECT_NE(part_text.find("\nEND\n"), std::string::npos);
        } else {
            EXPECT_EQ(part_text.find("\nINCLUDE asm\\"), std::string::npos);
            EXPECT_EQ(part_text.find("\nEND\n"), std::string::npos);
        }
        part_texts.push_back(std::move(part_text));
    }

    EXPECT_EQ(part_texts[0].find("INCLUDE asm\\data_part_2.inc"), std::string::npos);
}

} // namespace recode::services::source_materialization::tests
