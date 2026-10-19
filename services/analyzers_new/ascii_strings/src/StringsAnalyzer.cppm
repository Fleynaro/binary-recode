/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Preserve the original StringsAnalyzer's model session, per-space
// search, scoring, existing-substring/offcut conflict rules, padding, and options.
// Despite its ASCII name, the required StringSearcher also examines UTF16/UTF32
// widths selected by the Program's original data organization.
export module analyzers_new.StringsAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.analyzer;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.AnalyzerTelemetry;
import analyzers_new.NGramUtils;
import analyzers_new.StringAndScores;
import analyzers_new.FoundString;
import analyzers_new.StringSearcher;
import analyzers_new.DataUtilities;
import analyzers_new.semantic_errors;
import recode.observability.telemetry;

export namespace ghidra::app::plugin::core::string {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::data;
using namespace ghidra::program::util::string;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;
using ghidra::util::exception::CancelledException;
using ghidra::util::exception::AssertException;
using ghidra::app::util::importer::MessageLog;
using ghidra::app::plugin::core::analysis::AnalyzerTelemetry;
using java::io::IOException;

/// Searches initialized loaded memory and materializes model-approved strings.
/// Options and source-unused iterator fields retain analyzer-instance lifetime.
class StringsAnalyzer : public AbstractAnalyzer {
    /// Exact original analyzer display name.
    static constexpr std::string_view NAME = "ASCII Strings";
    /// Exact original description retained alongside the registration.
    static constexpr std::string_view DESCRIPTION =
        "This analyzer searches for valid ASCII strings and automatically creates them in the binary.";
    /// Model filename option key.
    static constexpr std::string_view MODELFILE_OPTION_NAME = "Model File";
    /// Original model filename option description.
    static constexpr std::string_view MODELFILE_OPTION_DESCRIPTION =
        "Any model files for this analyzer should be located in the "
        "Ghidra/Features/Base/data/stringngrams directory and end in \".sng\".";
    /// Forced model reload option key.
    static constexpr std::string_view FORCE_MODEL_RELOAD_OPTION_NAME = "Force Model Reload";
    /// Original forced-reload option description.
    static constexpr std::string_view FORCE_MODEL_RELOAD_OPTION_DESCRIPTION =
        "When checked, forces reload of model files every time the analyzer is run. When unchecked, "
        "model files will only be reloaded when Ghidra is restarted or when model file option "
        "name is changed.";
    /// Minimum character count option key.
    static constexpr std::string_view MINIMUM_STRING_LENGTH_OPTION_NAME = "Minimum String Length";
    /// Original minimum string length help text.
    static constexpr std::string_view MINIMUM_STRING_LENGTH_OPTION_DESCRIPTION =
        "The smallest number of characters in a string to be considered a valid string. "
        "(Smaller numbers will give more false positives). String length must be 4 "
        "or greater.";
    /// Null termination option key.
    static constexpr std::string_view REQUIRE_NULL_TERMINATION_OPTION_NAME = "Require Null Termination for String";
    /// Original null termination help text.
    static constexpr std::string_view REQUIRE_NULL_TERMINATION_OPTION_DESCRIPTION = "If set to true, requires all strings to end in null.";
    /// Offcut-reference acceptance option key.
    static constexpr std::string_view ALLOW_STRING_CREATION_WITH_MIDDLE_REF_NAME = "Create Strings Containing References";
    /// Original offcut-reference acceptance help text.
    static constexpr std::string_view ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DESCRIPTION =
        "If checked, allows a string that contains, but does not start with, one or more references"
        " to be created.";
    /// Existing-substring replacement option key.
    static constexpr std::string_view ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_NAME = "Create Strings Containing Existing Strings";
    /// Original complete conflict constraints for existing substrings.
    static constexpr std::string_view ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DESCRIPTION =
        "If checked, allows a string to be created even if it contains existing strings (existing "
        "strings will be cleared). The string will be created only if existing strings (a) "
        "are wholly contained within the potential string, (b) do not share the same starting "
        "address as the potential string, (c) share the same ending address as the potential "
        "string, and (d) are the same datatype as the potential string.";
    /// Required string-start alignment option key.
    static constexpr std::string_view START_ALIGNMENT_OPTION_NAME = "String Start Alignment";
    /// Original start-alignment choice help text.
    static constexpr std::string_view START_ALIGNMENT_OPTION_DESCRIPTION =
        "Specifies an alignment requirement for the start of the string. An alignment of 1 "
        "means the string can start at any address.  An alignment of 2 means the string "
        "must start on an even address and so on.  Only allowed values are 1,2, and 4.";
    /// Original case-sensitive ending-alignment option key.
    static constexpr std::string_view END_ALIGNMENT_OPTION_NAME = "String end alignment";
    /// Original zero-padding and termination preconditions for end alignment.
    static constexpr std::string_view END_ALIGNMENT_OPTION_DESCRIPTION =
        "Specifies an alignment requirement for the end of the string. An alignment of 1 "
        "means the string can end at any address. Alignments greater than 1 require that "
        "(a) the 'require null termination' option be enabled, and (b) if the null-terminated "
        "string does not end at an aligned boundary, that there exist enough trailing '0' "
        "bytes following the string to allow alignment. If neither (a) nor (b) apply, end "
        "alignment is not enforced.";
    /// Accessible memory restriction option key.
    static constexpr std::string_view SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_NAME = "Search Only in Accessible Memory Blocks";
    /// Original accessible memory restriction description.
    static constexpr std::string_view SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DESCRIPTION =
        "If checked, this analyzer only searches in memory blocks that have at least one of the Read (R), Write "
        "(W), or Execute (X) permissions set to true. Enabling this option ensures that strings "
        "are not created in areas such as overlays or debug sections.";
    /// Original standard trigram model filename.
    static constexpr std::string_view MODEL_DEFAULT_NAME = "StringModel.sng";
    /// Original forced model reload default.
    static constexpr bool FORCE_MODEL_RELOAD_DEFAULT_VALUE = false;
    /// Original null termination default.
    static constexpr bool REQUIRE_NULL_TERMINATION_DEFAULT_VALUE = true;
    /// Original unexposed all-width option default; data organization still selects widths.
    static constexpr bool ALL_CHAR_WIDTHS_DEFAULT_VALUE = false;
    /// Original enabled offcut-reference acceptance default.
    static constexpr bool ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DEFAULT = true;
    /// Original enabled existing-substring acceptance default.
    static constexpr bool ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DEFAULT = true;
    /// Original accessible-memory-only default.
    static constexpr bool SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DEFAULT = true;

public:
    /// Java enum analogue retaining named serialized choices and alignment getter.
    class Alignment final {
        /// Original integer alignment selected by each enum value.
        std::int32_t alignment;
        /// Construct an original named enum choice.
        /// @param alignment Integer byte alignment for this choice.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
        constexpr explicit Alignment(std::int32_t alignment) : alignment(alignment) {}
    public:
        /// Every address may start a string.
        static const Alignment ALIGN_1;
        /// Even addresses may start a string.
        static const Alignment ALIGN_2;
        /// Addresses divisible by four may start a string.
        static const Alignment ALIGN_4;
        /// Expose the exact original byte alignment.
        /// @return One, two, or four for the named source choices.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
        constexpr std::int32_t getAlignment() const { return alignment; }
        /// Compare enum choice identity represented by the unique numeric value.
        /// @param other Another declared source choice.
        /// @return Whether both choices are the same declared value.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java (implicit Java Enum equality)
        bool operator==(const Alignment& other) const = default;
    };

    /// Java enum analogue retaining all twenty-two minimum-length choices.
    class MinStringLen final {
        /// Original character count stored by each named enum choice.
        std::int32_t minLength;
        /// Construct an original declared minimum-length enum value.
        /// @param minLength Minimum recognized character count.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
        constexpr explicit MinStringLen(std::int32_t minLength) : minLength(minLength) {}
    public:
        /// Four-character minimum.
        static const MinStringLen LEN_4;
        /// Five-character minimum, the original default.
        static const MinStringLen LEN_5;
        /// Six-character minimum.
        static const MinStringLen LEN_6;
        /// Seven-character minimum.
        static const MinStringLen LEN_7;
        /// Eight-character minimum.
        static const MinStringLen LEN_8;
        /// Nine-character minimum.
        static const MinStringLen LEN_9;
        /// Ten-character minimum.
        static const MinStringLen LEN_10;
        /// Eleven-character minimum.
        static const MinStringLen LEN_11;
        /// Twelve-character minimum.
        static const MinStringLen LEN_12;
        /// Thirteen-character minimum.
        static const MinStringLen LEN_13;
        /// Fourteen-character minimum.
        static const MinStringLen LEN_14;
        /// Fifteen-character minimum.
        static const MinStringLen LEN_15;
        /// Sixteen-character minimum.
        static const MinStringLen LEN_16;
        /// Seventeen-character minimum.
        static const MinStringLen LEN_17;
        /// Eighteen-character minimum.
        static const MinStringLen LEN_18;
        /// Nineteen-character minimum.
        static const MinStringLen LEN_19;
        /// Twenty-character minimum.
        static const MinStringLen LEN_20;
        /// Twenty-one-character minimum.
        static const MinStringLen LEN_21;
        /// Twenty-two-character minimum.
        static const MinStringLen LEN_22;
        /// Twenty-three-character minimum.
        static const MinStringLen LEN_23;
        /// Twenty-four-character minimum.
        static const MinStringLen LEN_24;
        /// Twenty-five-character minimum.
        static const MinStringLen LEN_25;
        /// Expose the original character-count option value.
        /// @return Count associated with the declared enum choice.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
        constexpr std::int32_t getMinLength() const { return minLength; }
        /// Compare unique source minimum-length choices.
        /// @param other Another declared enum choice.
        /// @return Whether their unique count values match.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java (implicit Java Enum equality)
        bool operator==(const MinStringLen& other) const = default;
    };

private:
    /// Exact source start-alignment choices in declaration order.
    inline static const std::array<Alignment, 3> alignmentChoices = {Alignment::ALIGN_1, Alignment::ALIGN_2, Alignment::ALIGN_4};
    /// Original default start alignment.
    inline static const Alignment START_ALIGNMENT_DEFAULT_VALUE = Alignment::ALIGN_1;
    /// Original default end alignment in bytes.
    static constexpr std::int32_t END_ALIGNMENT_DEFAULT_VALUE = 4;
    /// Original five-character minimum default.
    inline static const MinStringLen MINIMUM_STRING_LENGTH_DEFAULT_VALUE = MinStringLen::LEN_5;
    /// Captured at Java class initialization before startNewSession adjusts NGramUtils.
    inline static const std::int32_t ABSOLUTE_MIN_STR_LENGTH = NGramUtils::getMinimumStringLength();
    /// Effective trigram-model option name.
    std::string modelName = std::string(MODEL_DEFAULT_NAME);
    /// Effective force-reload option.
    bool forceModelReload = FORCE_MODEL_RELOAD_DEFAULT_VALUE;
    /// Effective minimum character count.
    std::int32_t minStringLength = MINIMUM_STRING_LENGTH_DEFAULT_VALUE.getMinLength();
    /// Effective null-termination requirement.
    bool requireNullEnd = REQUIRE_NULL_TERMINATION_DEFAULT_VALUE;
    /// Effective start alignment.
    std::int32_t startAlignment = START_ALIGNMENT_DEFAULT_VALUE.getAlignment();
    /// Effective end alignment, clamped only by its source setter.
    std::int32_t endAlignment = END_ALIGNMENT_DEFAULT_VALUE;
    /// Effective permission to consume strings with offcut references.
    bool allowStringCreationWithOffcutReferences = ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DEFAULT;
    /// Source misspelling retained for existing-substring acceptance.
    bool allowStringCreationWithExistringSubstring = ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DEFAULT;
    /// Effective restriction to memory with at least one access permission.
    bool searchOnlyAccessibleMemBlocks = SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DEFAULT;
    /// Source-unexposed all-character-width setting.
    bool allCharWidths = ALL_CHAR_WIDTHS_DEFAULT_VALUE;
    /// Actual model filename, including the .sng suffix.
    std::string trigramFile = "StringModel.sng";
    /// Current loaded model's case normalization policy.
    bool isLowerCaseModel = false;
    /// Source-unused TODO instruction iterator, reset between address spaces.
    std::optional<CodeUnitIterator> instructionIterator;
    /// Source-unused TODO data iterator, reset between address spaces.
    std::optional<CodeUnitIterator> definedDataIterator;
    /// Source-unused current instruction code-unit state.
    CodeUnitPtr currInstrCU;
    /// Source-unused current data code-unit state.
    CodeUnitPtr currDataCU;
    /// Source-unused instruction start cache retained from Java fields.
    AddressPtr instrStart;
    /// Source-unused instruction end cache retained from Java fields.
    AddressPtr instrEnd;
    /// Source-unused data start cache retained from Java fields.
    AddressPtr dataStart;
    /// Source-unused data end cache retained from Java fields.
    AddressPtr dataEnd;

    /// Form the union of loaded blocks with at least one R/W/X permission.
    /// @param blocks Original memory block order; each range is inclusive.
    /// @return New independently mutable union used to restrict searching.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    AddressSet getMemoryBlockAddresses(const std::vector<MemoryBlockPtr>& blocks) {
        AddressSet addresses;
        for (const auto& memBlock : blocks) {
            if (!memBlock->isLoaded()) {
                continue;
            }
            if (memBlock->isWrite() || memBlock->isRead() || memBlock->isExecute()) {
                addresses = addresses.unionSet(AddressSet(memBlock->getStart(), memBlock->getEnd()));
            }
        }
        return addresses;
    }

    /// Score a candidate, preserve exact conflict rules, and create its actual byte extent.
    /// @param foundString Candidate supplied synchronously by the string matcher.
    /// @param program Program whose listing/reference state decides acceptance.
    /// @param addressSet Source callback parameter retained even though not read here.
    /// @param monitor Cancellation/progress monitor; cancellation returns without creation.
    /// @throws AssertException If insertion unexpectedly fails after conflict validation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void createStringIfValid(const FoundString& foundString, Program& program,
        const AddressSetView& addressSet, TaskMonitor& monitor) {
        if (monitor.isCancelled()) {
            return;
        }
        auto& memory = program.getMemory();
        StringAndScores candidate(foundString.getString(memory), isLowerCaseModel);
        auto scoredLength = candidate.getScoredStringLength();
        if (scoredLength < ABSOLUTE_MIN_STR_LENGTH) {
            return;
        }
        NGramUtils::scoreString(candidate);
        if (!candidate.isScoreAboveThreshold()) {
            return;
        }
        auto start = foundString.getAddress();
        auto end = foundString.getEndAddress();
        auto dataType = foundString.getDataType();
        auto& listing = program.getListing();
        if (!DataUtilities::isUndefinedRange(program, start, end)) {
            if (allowStringCreationWithExistringSubstring) {
                auto definedData = listing.getDefinedDataContaining(end);
                if (definedData == nullptr || definedData->getAddress()->compareTo(start) <= 0 ||
                    !dataType->isEquivalent(definedData->getDataType()) ||
                    !DataUtilities::isUndefinedRange(program, start, definedData->getAddress()->previous())) {
                    return;
                }
            }
            else {
                return;
            }
        }
        bool hasOffcutReferences = false;
        if (!allowStringCreationWithOffcutReferences) {
            hasOffcutReferences = hasOffcut(start, end, program);
        }
        if (hasOffcutReferences && !allowStringCreationWithOffcutReferences) {
            return;
        }
        try {
            auto length = foundString.getLength();
            if (requireNullEnd && endAlignment > 1) {
                auto padLength = getStringPadLength(program, end);
                if (padLength > 0) {
                    // Java's int addition wraps; preserve rather than invoking signed UB.
                    length = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(length) +
                        static_cast<std::uint32_t>(getValidPadLength(program, end, padLength)));
                }
            }
            DataUtilities::createData(program, start, foundString.getDataType(), length,
                DataUtilities::ClearDataMode::CLEAR_ALL_CONFLICT_DATA);
            // Candidate contents are intentionally omitted from telemetry transport;
            // the canonical string entity export retains the actual created value.
            monitor.setMessage("Creating String at " + start->toString());
        }
        catch (const std::exception& error) {
            throw AssertException("Unexpected exception", std::current_exception());
        }
    }

    /// Determine trailing-zero padding using the source's partial-read branch exactly.
    /// @param program Program whose memory supplies bytes after the candidate.
    /// @param endAddress Candidate's inclusive last byte.
    /// @return Required padding count, or zero for overflow/nonzero bytes/read exceptions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    std::int32_t getStringPadLength(Program& program, const AddressPtr& endAddress) {
        auto nextAddr = endAddress->next();
        if (nextAddr == nullptr) {
            return 0;
        }
        auto modResult = nextAddr->getOffset() % endAlignment;
        if (modResult == 0) {
            return 0;
        }
        auto padBytesNeeded = endAlignment - static_cast<std::int32_t>(modResult);
        try {
            std::vector<std::int8_t> bytes(static_cast<std::size_t>(padBytesNeeded));
            if (program.getMemory().getBytes(nextAddr, bytes) == padBytesNeeded) {
                for (auto b : bytes) {
                    if (b != 0) {
                        return 0;
                    }
                }
            }
        }
        catch (const std::exception&) {
            return 0;
        }
        // Source returns padding even after a nonthrowing short read; do not repair it.
        return padBytesNeeded;
    }

    /// Reject all padding unless every extra byte is undefined mapped data.
    /// @param program Program whose code-unit lookup includes undefined data units.
    /// @param stringEndAddress Candidate's inclusive existing end.
    /// @param padLength Required padding byte count.
    /// @return Either the complete padding count or zero; never a partial count.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    std::int32_t getValidPadLength(Program& program, const AddressPtr& stringEndAddress, std::int32_t padLength) {
        auto& listing = program.getListing();
        auto address = stringEndAddress;
        for (std::int32_t i = 0; i < padLength; ++i) {
            address = address->next();
            if (address == nullptr) {
                return 0;
            }
            auto cu = listing.getCodeUnitContaining(address);
            if (cu == nullptr) {
                return 0;
            }
            auto data = std::dynamic_pointer_cast<Data>(cu);
            if (data == nullptr || data->isDefined()) {
                return 0;
            }
        }
        return padLength;
    }

    /// Check every address strictly after the first candidate byte for incoming references.
    /// @param startAddress Inclusive start; references here do not count as offcuts.
    /// @param endAddress Inclusive candidate end.
    /// @param program Program supplying reference existence checks.
    /// @return True at the first offcut reference, otherwise false.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    bool hasOffcut(const AddressPtr& startAddress, const AddressPtr& endAddress, Program& program) {
        auto currentAddress = startAddress->next();
        while (currentAddress != nullptr && currentAddress->compareTo(endAddress) <= 0) {
            if (program.getReferenceManager().hasReferencesTo(currentAddress)) {
                return true;
            }
            currentAddress = currentAddress->next();
        }
        return false;
    }

    /// Append the model extension using the original case-sensitive suffix check.
    /// @param name Model option name, with or without .sng.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setTrigramFileName(const std::string& name) { trigramFile = name.ends_with(".sng") ? name : name + ".sng"; }

    /// Run the exact byte-stream matcher and validate each synchronous candidate callback.
    /// @param program Program supplying memory/data organization and listing conflicts.
    /// @param addressSet Per-space initialized search set.
    /// @param minimumStringLength Minimum characters passed unchanged to the matcher.
    /// @param alignVal Source start alignment, one/two/four for registered options.
    /// @param requireNullTermination Whether candidates must include a terminator.
    /// @param includeAllCharWidths Whether to include all widths beyond data-organization defaults.
    /// @param monitor Search monitor whose cancellation is checked by the matcher/callback.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void findStrings(Program& program, const AddressSetView& addressSet, std::int32_t minimumStringLength,
        std::int32_t alignVal, bool requireNullTermination, bool includeAllCharWidths, TaskMonitor& monitor) {
        auto foundStringCallback = [&](const FoundString& foundString) {
            createStringIfValid(foundString, program, addressSet, monitor);
        };
        StringSearcher searcher(program, minimumStringLength, alignVal, includeAllCharWidths, requireNullTermination);
        searcher.search(&addressSet, foundStringCallback, true, monitor);
    }

public:
    /// Register a one-shot-capable byte analyzer at original priority 905.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    StringsAnalyzer() : AbstractAnalyzer(std::string(NAME), std::string(DESCRIPTION), AnalyzerType::BYTE_ANALYZER) {
        setDefaultEnablement(true);
        setSupportsOneTimeAnalysis();
        setPriority(AnalysisPriority::DATA_TYPE_PROPOGATION.after().after().after().after().after());
    }
    /// Accept any program with at least one mapped memory address.
    /// @param program Program whose minimum address indicates available memory blocks.
    /// @return True when the original minimum address is nonnull.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    bool canAnalyze(Program& program) override { return program.getMinAddress() != nullptr; }
    /// Set the original package-visible existing-substring behavior.
    /// @param b Whether a compatible later-starting existing string may be consumed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setCreateStringOverExistingString(bool b) { allowStringCreationWithExistringSubstring = b; }
    /// Set the original package-visible offcut-reference behavior.
    /// @param b Whether an incoming reference inside a candidate is accepted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setCreateStringOverExistingReference(bool b) { allowStringCreationWithOffcutReferences = b; }
    /// Set the raw source minimum without introducing extra validation.
    /// @param length Minimum characters forwarded to the matcher.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setMinStringLength(std::int32_t length) { minStringLength = length; }
    /// Set null termination acceptance directly.
    /// @param b Whether candidates require a null terminator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setRequireNullTermination(bool b) { requireNullEnd = b; }
    /// Accept declared start-alignment choices and reset invalid values to one.
    /// @param alignment Requested byte alignment; only one/two/four are accepted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setStringStartAlignment(std::int32_t alignment) {
        bool validChoice = false;
        for (const auto& choice : alignmentChoices) {
            if (choice.getAlignment() == alignment) {
                validChoice = true;
                break;
            }
        }
        if (validChoice) {
            startAlignment = alignment;
        }
        else {
            recode::observability::telemetry::log(recode::observability::telemetry::Severity::error, "analyzer",
                "'" + std::to_string(alignment) +
                " is not a valid string start alignment! Setting alignment to default of " +
                std::to_string(START_ALIGNMENT_DEFAULT_VALUE.getAlignment()));
            startAlignment = START_ALIGNMENT_DEFAULT_VALUE.getAlignment();
        }
    }
    /// Set the model option and immediately update its effective filename.
    /// @param name Original model name, optionally lacking the .sng suffix.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setModelName(std::string name) { modelName = std::move(name); setTrigramFileName(modelName); }
    /// Force or suppress reloading an identically named cached model next callback.
    /// @param b Whether a new model session bypasses filename caching.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setForceModelReload(bool b) { forceModelReload = b; }
    /// Clamp nonpositive end-alignment values to one using the original setter.
    /// @param alignment Requested ending byte alignment.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setStringEndAlignment(std::int32_t alignment) { endAlignment = alignment <= 0 ? 1 : alignment; }
    /// Set the original R/W/X-accessible-only memory search policy.
    /// @param b Whether all-permissions-disabled blocks are excluded.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void setSearchAccessibleMemoryBlocks(bool b) { searchOnlyAccessibleMemBlocks = b; }

    /// Bridge the scheduler's nonnull view contract into the original nullable method.
    /// @param program Program whose memory/listing is scanned.
    /// @param set Scheduler notification view.
    /// @param monitor Cancellation/progress monitor.
    /// @param log Analyzer log receiving model access errors.
    /// @return The nullable-method result without additional work.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java (C++ reference bridge)
    bool added(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) override {
        return added(program, &set, monitor, log);
    }

    /// Preserve model loading, null-input expansion, and independent per-space searches.
    /// @param program Program whose initialized memory and data organization are scanned.
    /// @param set Optional callback addresses; null selects initialized memory.
    /// @param monitor Search cancellation/progress monitor.
    /// @param log Log that receives model failure status exactly as in the source.
    /// @return False for model/unexpected errors, true after the original search completes.
    /// @throws CancelledException When the original per-space check observes cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    bool added(Program& program, const AddressSetView* set, TaskMonitor& monitor, MessageLog& log) {
        auto& factory = program.getAddressFactory();
        auto addressSpaces = factory.getAddressSpaces();
        const auto& initializedMemory = program.getMemory().getLoadedAndInitializedAddressSet();
        AddressSet inputSet = set == nullptr ? AddressSet(initializedMemory) : AddressSet(*set);
        auto stage = AnalyzerTelemetry::beginStage("analyzer.ascii_strings", getName(), program,
            inputSet, monitor, "ASCII string analysis completed");
        try {
            NGramUtils::startNewSession(trigramFile, forceModelReload);
            isLowerCaseModel = NGramUtils::isLowerCaseModel();
            AddressSet searchSet = initializedMemory.intersect(inputSet);
            if (searchOnlyAccessibleMemBlocks) {
                auto blocks = program.getMemory().getBlocks();
                auto memoryBlockAddresses = getMemoryBlockAddresses(blocks);
                searchSet = searchSet.intersect(memoryBlockAddresses);
            }
            for (const auto& space : addressSpaces) {
                monitor.checkCancelled();
                auto intersecting = searchSet.intersectRange(space->getMinAddress(), space->getMaxAddress());
                instructionIterator.reset();
                definedDataIterator.reset();
                currInstrCU = nullptr;
                currDataCU = nullptr;
                findStrings(program, intersecting, minStringLength, startAlignment, requireNullEnd, allCharWidths, monitor);
            }
        }
        catch (const CancelledException&) {
            throw;
        }
        catch (const IOException& error) {
            auto msg = "Error accessing string model file: " + trigramFile + ": " + error.what();
            log.appendMsg(msg);
            log.setStatus(msg);
            stage.complete(false, "ASCII string scan found no matches");
            return false;
        }
        catch (const std::exception& error) {
            // The telemetry API consumes a span, so retain its typed field array for the call.
            const std::array<recode::observability::telemetry::Field, 1> fields{
                recode::observability::telemetry::Field{"error.message", std::string(error.what())}};
            recode::observability::telemetry::log(recode::observability::telemetry::Severity::error, "analyzer",
                "Unexpected exception during string analysis", fields);
            log.setStatus("Unexpected exception during string analysis (see console)");
            stage.complete(false, "ASCII string scan found no matches");
            return false;
        }
        stage.complete(true, "ASCII strings were materialized", "ASCII string scan found no matches", "ASCII string scan was cancelled");
        return true;
    }

    /// Register all original names, value types, defaults and descriptions.
    /// @param options Analyzer-local typed option group.
    /// @param program Source parameter, unused by registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        options.registerOption(MODELFILE_OPTION_NAME, std::string(MODEL_DEFAULT_NAME), std::nullopt, MODELFILE_OPTION_DESCRIPTION);
        options.registerOption(MINIMUM_STRING_LENGTH_OPTION_NAME, MINIMUM_STRING_LENGTH_DEFAULT_VALUE.getMinLength(), std::nullopt, MINIMUM_STRING_LENGTH_OPTION_DESCRIPTION);
        options.registerOption(REQUIRE_NULL_TERMINATION_OPTION_NAME, REQUIRE_NULL_TERMINATION_DEFAULT_VALUE, std::nullopt, REQUIRE_NULL_TERMINATION_OPTION_DESCRIPTION);
        options.registerOption(START_ALIGNMENT_OPTION_NAME, START_ALIGNMENT_DEFAULT_VALUE.getAlignment(), std::nullopt, START_ALIGNMENT_OPTION_DESCRIPTION);
        options.registerOption(END_ALIGNMENT_OPTION_NAME, END_ALIGNMENT_DEFAULT_VALUE, std::nullopt, END_ALIGNMENT_OPTION_DESCRIPTION);
        options.registerOption(FORCE_MODEL_RELOAD_OPTION_NAME, FORCE_MODEL_RELOAD_DEFAULT_VALUE, std::nullopt, FORCE_MODEL_RELOAD_OPTION_DESCRIPTION);
        options.registerOption(ALLOW_STRING_CREATION_WITH_MIDDLE_REF_NAME, ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DEFAULT, std::nullopt, ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DESCRIPTION);
        options.registerOption(ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_NAME, ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DEFAULT, std::nullopt, ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DESCRIPTION);
        options.registerOption(SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_NAME, SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DEFAULT, std::nullopt, SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DESCRIPTION);
    }

    /// Refresh every original option while preserving enum choice getters and end clamping.
    /// @param options Analyzer-local registered values.
    /// @param program Original callback parameter, unused by refresh.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        modelName = options.getString(MODELFILE_OPTION_NAME, std::string(MODEL_DEFAULT_NAME));
        setTrigramFileName(modelName);
        const auto configuredMinimum = options.getInt(MINIMUM_STRING_LENGTH_OPTION_NAME, MINIMUM_STRING_LENGTH_DEFAULT_VALUE.getMinLength());
        // The shared Options contract stores Java enum choices as their original integer values.
        minStringLength = configuredMinimum >= MinStringLen::LEN_4.getMinLength() &&
            configuredMinimum <= MinStringLen::LEN_25.getMinLength()
            ? configuredMinimum : MINIMUM_STRING_LENGTH_DEFAULT_VALUE.getMinLength();
        requireNullEnd = options.getBoolean(REQUIRE_NULL_TERMINATION_OPTION_NAME, REQUIRE_NULL_TERMINATION_DEFAULT_VALUE);
        // The shared Options API has no enum accessor; translate the three source enum values explicitly.
        const auto configuredAlignment = options.getInt(START_ALIGNMENT_OPTION_NAME, START_ALIGNMENT_DEFAULT_VALUE.getAlignment());
        startAlignment = configuredAlignment == Alignment::ALIGN_1.getAlignment() ||
            configuredAlignment == Alignment::ALIGN_2.getAlignment() ||
            configuredAlignment == Alignment::ALIGN_4.getAlignment()
            ? configuredAlignment : START_ALIGNMENT_DEFAULT_VALUE.getAlignment();
        setStringEndAlignment(options.getInt(END_ALIGNMENT_OPTION_NAME, END_ALIGNMENT_DEFAULT_VALUE));
        forceModelReload = options.getBoolean(FORCE_MODEL_RELOAD_OPTION_NAME, FORCE_MODEL_RELOAD_DEFAULT_VALUE);
        allowStringCreationWithOffcutReferences = options.getBoolean(ALLOW_STRING_CREATION_WITH_MIDDLE_REF_NAME, ALLOW_STRING_CREATION_WITH_MIDDLE_REF_DEFAULT);
        allowStringCreationWithExistringSubstring = options.getBoolean(ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_NAME, ALLOW_STRING_CREATION_WITH_EXISTING_SUBSTR_DEFAULT);
        searchOnlyAccessibleMemBlocks = options.getBoolean(SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_NAME, SEARCH_ONLY_ACCESSIBLE_MEM_BLOCKS_DEFAULT);
    }
};

inline const StringsAnalyzer::Alignment StringsAnalyzer::Alignment::ALIGN_1(1);
inline const StringsAnalyzer::Alignment StringsAnalyzer::Alignment::ALIGN_2(2);
inline const StringsAnalyzer::Alignment StringsAnalyzer::Alignment::ALIGN_4(4);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_4(4);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_5(5);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_6(6);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_7(7);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_8(8);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_9(9);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_10(10);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_11(11);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_12(12);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_13(13);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_14(14);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_15(15);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_16(16);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_17(17);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_18(18);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_19(19);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_20(20);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_21(21);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_22(22);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_23(23);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_24(24);
inline const StringsAnalyzer::MinStringLen StringsAnalyzer::MinStringLen::LEN_25(25);
}
