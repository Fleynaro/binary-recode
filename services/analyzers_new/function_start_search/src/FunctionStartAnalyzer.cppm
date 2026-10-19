/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate FunctionStartAnalyzer and its stateful nested pattern
// actions, including context ordering, all pre/postconditions, breadcrumbs,
// potential starts, protected code and deferred function creation. The separate
// pattern engine owns byte matching/XML/decision-tree behavior; no earlier
// analyzer heuristic or oracle-derived target list is consulted.
export module analyzers_new.FunctionStartAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.BigInteger;
import analyzers_new.analyzer;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.SourceType;
import analyzers_new.reference_types;
import analyzers_new.analysis;
import analyzers_new.ProgramDecisionTree;
import analyzers_new.PseudoDisassembler;
import analyzers_new.PseudoDisassemblerContext;
import analyzers_new.CreateThunkFunctionCmd;
import analyzers_new.PossibleDelayedFunctionCreator;
import analyzers_new.byte_patterns;
import analyzers_new.Patterns;
import analyzers_new.ResourceFile;
import analyzers_new.XmlPullParser;
import analyzers_new.JavaRegex;
import analyzers_new.SpecXmlUtils;
import analyzers_new.Msg;

export namespace ghidra::app::analyzers {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::symbol;
using namespace ghidra::program::model::util;
using namespace ghidra::util::bytesearch;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::cmd::function::CreateThunkFunctionCmd;
using ghidra::app::util::PseudoDisassembler;
using ghidra::app::util::PseudoDisassemblerContext;
using ghidra::app::util::importer::MessageLog;
using ghidra::framework::options::Options;
using ghidra::util::constraint::ProgramDecisionTree;
using ghidra::util::task::TaskMonitor;
using ghidra::xml::XmlElement;
using ghidra::xml::XmlPullParser;
using generic::jar::ResourceFile;
using java::math::BigInteger;

/// Pattern-factory analyzer; nested actions retain a reference to this analyzer's invocation state.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
class FunctionStartAnalyzer : public AbstractAnalyzer, public PatternFactory {
protected:
    /// Shared registration title inherited by post-function companion analyzers.
    static constexpr std::string_view FUNCTION_START_SEARCH = "Function Start Search";
    /// Original NAME alias.
    static constexpr std::string_view NAME = FUNCTION_START_SEARCH;
private:
    /// Original analyzer description.
    static constexpr std::string_view DESCRIPTION = "Search for architecture specific byte patterns: typically starts of functions";
    /// Breadcrumb map for matches requiring a pre-existing function.
    static constexpr std::string_view PRE_FUNCTION_MATCH_PROPERTY_NAME = "PreFunctionMatch";
    /// Original option permitting non-executable blocks.
    static constexpr std::string_view OPTION_NAME_DATABLOCKS = "Search Data Blocks";
    /// Original pattern-hit bookmark option.
    static constexpr std::string_view OPTION_NAME_BOOKMARKS = "Bookmark Functions";
    /// Shared lazily loaded constraint tree, retaining original misspelled field name.
    static inline std::shared_ptr<ProgramDecisionTree> patternDecisitionTree;
protected:
    /// Cached searcher set by phase companions after parsing their constraints.
    std::shared_ptr<BulkPatternSearcher<Pattern>> patternSearcher;
    /// Explicit dynamic-discovery override, independent of the ordinary cache.
    std::shared_ptr<BulkPatternSearcher<Pattern>> explicitSearcher;
private:
    /// Search only executable blocks when the program has an executable block.
    bool executableBlocksOnly = true;
    /// Optional discovery bookmarks, disabled by default.
    bool setbookmark = false;
protected:
    /// Whether any pattern depends on a preceding defined-data condition.
    bool hasDataConstraints = false;
    /// Whether any pattern depends on preceding code/function definitions.
    bool hasCodeConstraints = false;
    /// Whether any pattern requires a defined function at the match mark.
    bool hasFunctionStartConstraints = false;
    /// Lazily acquired Program-owned breadcrumb property map.
    std::shared_ptr<AddressSetPropertyMap> potentialMatchAddressSetPropertyMap;
private:
    /// Definite starts found in this invocation.
    std::shared_ptr<AddressSet> funcResult;
    /// Potential starts to create only after disassembly settles.
    std::shared_ptr<AddressSet> potentialFuncResult;
    /// Discovered undefined locations needing disassembly.
    std::shared_ptr<AddressSet> disassemResult;
    /// Pattern-established code locations to protect from flow merging.
    std::shared_ptr<AddressSet> codeLocations;
protected:
    /// Match marks whose postconditions failed and must not receive context.
    std::shared_ptr<AddressSet> postreqFailedResult;
    /// Nullable ordered context-action accumulation; null differs from an allocated empty list.
    std::optional<std::vector<RegisterValuePtr>> contextValueList;

private:
    /// Initialize the original shared default constraint tree on first use.
    /// @return Shared decision tree selected by the source Patterns helper.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    static std::shared_ptr<ProgramDecisionTree> initializePatternDecisionTree() {
        if (!patternDecisitionTree) {
            patternDecisitionTree = Patterns::getPatternDecisionTree();
        }
        return patternDecisitionTree;
    }

public:
    /// Expose the default pattern decision tree; pre-function analyzer overrides this selection.
    /// @return Lazily initialized shared decision tree.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    virtual std::shared_ptr<ProgramDecisionTree> getPatternDecisionTree() { return initializePatternDecisionTree(); }

    /// Register the ordinary byte-triggered function-start analyzer.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    FunctionStartAnalyzer() : FunctionStartAnalyzer(std::string(NAME), AnalyzerType::BYTE_ANALYZER) {}

    /// Register an alternate title/category with the original default description.
    /// @param name Original analyzer display identity.
    /// @param analyzerType Notification category used by the phase companion.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    FunctionStartAnalyzer(std::string name, AnalyzerType const& analyzerType)
        : FunctionStartAnalyzer(std::move(name), std::string(DESCRIPTION), analyzerType) {}

    /// Apply the original common priority, default enablement and one-time support.
    /// @param name Analyzer display name.
    /// @param description Original registration explanation.
    /// @param analyzerType Event category.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    FunctionStartAnalyzer(std::string name, std::string description, AnalyzerType const& analyzerType)
        : AbstractAnalyzer(std::move(name), std::move(description), analyzerType) {
        setPriority(AnalysisPriority::CODE_ANALYSIS.after().after());
        setDefaultEnablement(true);
        setSupportsOneTimeAnalysis();
    }

    /// Install the explicit dynamic-discovery searcher used before file-based state.
    /// @param searcher Nullable externally supplied searcher; shared lifetime mirrors Java references.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void setExplicitState(std::shared_ptr<BulkPatternSearcher<Pattern>> searcher) { explicitSearcher = std::move(searcher); }

    /// Clear only the explicit override, retaining the ordinary cached searcher.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void clearExplicitState() { explicitSearcher.reset(); }

private:
    /// Apply accumulated context in action order and discard it after attempting all entries.
    /// @param program Program receiving context changes.
    /// @param addr Single-address range to receive each register value.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void setCurrentContext(Program& program, AddressPtr const& addr) {
        if (!contextValueList) {
            return;
        }
        auto& programContext = program.getProgramContext();
        for (auto const& contextValue : *contextValueList) {
            try {
                programContext.setRegisterValue(addr, addr, contextValue);
            }
            catch (ContextChangeException const&) {
                // Already laid-down conflicting context wins in the source.
            }
        }
        contextValueList.reset();
    }

    /// Seed pseudo-disassembly context without consuming the accumulated real-context list.
    /// @param program Original program argument, unused by the Java body.
    /// @param pcont Temporary pseudo-disassembly context to seed.
    /// @param addr Match mark at which register values apply.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void setDisassemblerContext(Program& program, PseudoDisassemblerContext& pcont, AddressPtr const& addr) {
        if (!contextValueList) {
            return;
        }
        for (auto const& contextValue : *contextValueList) {
            pcont.setValue(contextValue->getRegister(), addr, contextValue->getUnsignedValue());
        }
    }

public:
    /// Pattern action marking code boundaries without necessarily creating functions.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    class CodeBoundaryAction : public MatchAction {
        /// Java inner-class outer reference, valid while the owning pattern factory lives.
        FunctionStartAnalyzer& owner;
    public:
        /// Bind the implicit Java outer reference explicitly in C++.
        /// @param owner Analyzer retaining invocation result/context state.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (implicit inner constructor)
        explicit CodeBoundaryAction(FunctionStartAnalyzer& owner) : owner(owner) {}

        /// Mark undefined data for disassembly or already defined instructions as protected code.
        /// @param program Supplies the code unit at the match mark.
        /// @param addr Match mark address.
        /// @param match Original matched pattern, unused by this action body.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void apply(Program& program, AddressPtr const& addr, Match<Pattern> const& match) override {
            auto& listing = program.getListing();
            auto cu = listing.getCodeUnitContaining(addr);
            if (cu) {
                if (auto data = std::dynamic_pointer_cast<Data>(cu)) {
                    if (!data->isDefined()) {
                        owner.setCurrentContext(program, addr);
                        owner.disassemResult->add(addr);
                        owner.codeLocations->add(addr);
                    }
                }
                else {
                    owner.codeLocations->add(addr);
                }
            }
        }

        /// Consume the original empty codeboundary element.
        /// @param parser Positioned at the action's XML start token.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void restoreXml(XmlPullParser& parser) override {
            parser.start("codeboundary");
            parser.end();
        }
    };

    /// Stateful original definite-function-start action, extended by possible starts.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    class FunctionStartAction : public MatchAction {
        /// No minimum valid-instruction count when a complete valid subroutine is required.
        static constexpr std::int32_t MUST_HAVE_VALID_INSTRUCTIONS_NO_MIN = -1;
        /// No maximum instruction count.
        static constexpr std::int32_t VALID_INSTRUCTIONS_NO_MAX = -1;
        /// Disable pseudo-disassembly validation.
        static constexpr std::int32_t NO_VALID_INSTRUCTIONS_REQUIRED = 0;
        /// Optional predecessor-kind constraint.
        std::optional<std::string> afterName;
        /// Minimum valid instruction requirement or the original sentinel.
        std::int32_t validCodeMin = NO_VALID_INSTRUCTIONS_REQUIRED;
        /// Maximum valid instructions or the original sentinel.
        std::int32_t validCodeMax = VALID_INSTRUCTIONS_NO_MAX;
        /// Optional label created at the match mark.
        std::optional<std::string> label;
        /// Whether an existing function should become a thunk.
        bool isThunk = false;
        /// Whether an existing function should be nonreturning.
        bool noreturn = false;
        /// Optional Java regex requiring a matching memory-block name.
        std::shared_ptr<java::util::regex::Pattern> sectionNamePattern;
        /// Whether a function must already exist at this mark.
        bool validFunction = false;
        /// Require contiguous valid instructions by default.
        bool contiguous = true;
    protected:
        /// Explicit Java inner-class owner reference.
        FunctionStartAnalyzer& owner;
    public:
        /// Bind the implicit outer reference without altering action defaults.
        /// @param owner Analyzer owning pending context and result sets.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (implicit inner constructor)
        explicit FunctionStartAction(FunctionStartAnalyzer& owner) : owner(owner) {}

        /// Check all prerequisites, apply the definite-start action and clear accumulated context.
        /// @param program Program receiving action mutations.
        /// @param addr Pattern mark address.
        /// @param match Matched pattern for optional bookmark text.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void apply(Program& program, AddressPtr const& addr, Match<Pattern> const& match) override {
            if (!checkPreRequisites(program, addr)) {
                owner.contextValueList.reset();
                return;
            }
            applyActionToSet(program, addr, *owner.funcResult, match);
            owner.contextValueList.reset();
        }

    protected:
        /// Evaluate section, existing-function, predecessor and valid-code constraints in source order.
        /// @param program Supplies blocks, functions and pseudo-disassembly context.
        /// @param addr Pattern mark to validate.
        /// @return True when all original prerequisites pass; failed deferred prerequisites leave breadcrumbs.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool checkPreRequisites(Program& program, AddressPtr const& addr) {
            if (sectionNamePattern) {
                auto block = program.getMemory().getBlock(addr);
                if (!block) {
                    return false;
                }
                auto m = sectionNamePattern->matcher(block->getName());
                if (!m.matches()) {
                    return false;
                }
            }
            if (validFunction) {
                auto func = program.getFunctionManager().getFunctionAt(addr);
                if (!func) {
                    owner.postreqFailedResult->add(addr);
                    owner.potentialMatchAddressSetPropertyMap->add(addr, addr);
                    return false;
                }
            }
            if (!checkAfterName(program, addr)) {
                owner.postreqFailedResult->add(addr);
                return false;
            }
            if (validCodeMin != 0) {
                PseudoDisassembler pseudoDisassembler(program);
                PseudoDisassemblerContext pcont(program.getProgramContext());
                owner.setDisassemblerContext(program, pcont, addr);
                bool isvalid = false;
                if (validCodeMin == -1) {
                    if (validCodeMax > 0) {
                        pseudoDisassembler.setMaxInstructions(validCodeMax);
                    }
                    isvalid = pseudoDisassembler.checkValidSubroutine(addr, pcont, true, true, contiguous);
                }
                else {
                    if (validCodeMax > 0) {
                        pseudoDisassembler.setMaxInstructions(validCodeMax);
                    }
                    isvalid = pseudoDisassembler.checkValidSubroutine(addr, pcont, true, false, contiguous);
                    auto instrCount = pseudoDisassembler.getLastCheckValidInstructionCount();
                    if (instrCount < validCodeMin) {
                        isvalid = false;
                    }
                }
                return isvalid;
            }
            return true;
        }

        /// Schedule code/functions, update existing modifiers and assign requested labels.
        /// @param program Program whose listing, functions, symbols and bookmarks are updated.
        /// @param addr Aligned pattern mark to act on.
        /// @param resultSet Definite or potential function-start result set.
        /// @param match Matched pattern supplying optional bookmark identity.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void applyActionToSet(Program& program, AddressPtr const& addr, AddressSet& resultSet, Match<Pattern> const& match) {
            if (addr->getOffset() % program.getLanguage().getInstructionAlignment() != 0) {
                return;
            }
            auto& listing = program.getListing();
            auto cu = listing.getCodeUnitContaining(addr);
            auto func = listing.getFunctionContaining(addr);
            if (cu) {
                if (auto data = std::dynamic_pointer_cast<Data>(cu)) {
                    if (!data->isDefined()) {
                        owner.setCurrentContext(program, addr);
                        owner.disassemResult->add(addr);
                        owner.codeLocations->add(addr);
                        resultSet.add(addr);
                        bookmarkAction(program, addr, match);
                    }
                }
                else {
                    if (!func) {
                        if (!checkAlreadyInFunctionAbove(program, addr)) {
                            resultSet.add(addr);
                            bookmarkAction(program, addr, match);
                        }
                    }
                    owner.codeLocations->add(addr);
                }
            }
            if (func && noreturn) {
                func->setNoReturn(true);
            }
            if (func && isThunk && !func->isThunk()) {
                CreateThunkFunctionCmd createThunkFunctionCmd(addr, false);
                // Java's monitorless command overload delegates to TaskMonitor.DUMMY; the derived C++ overload hides it.
                createThunkFunctionCmd.applyTo(program, TaskMonitor::DUMMY);
            }
            if (label) {
                auto labelStr = *label;
                if (setFunctionLabel(program, addr, labelStr) && func) {
                    auto& analysisManager = AutoAnalysisManager::getAnalysisManager(program);
                    analysisManager.functionDefined(AddressSet(addr));
                }
            }
        }

    private:
        /// Create and promote a requested pattern label unless an existing name contains it.
        /// @param program Supplies symbols and label creation.
        /// @param addr Label destination.
        /// @param labelStr Requested label text.
        /// @return True only when a new symbol was created successfully.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool setFunctionLabel(Program& program, AddressPtr const& addr, std::string const& labelStr) {
            bool createdSym = false;
            auto& symTable = program.getSymbolTable();
            SymbolPtr sym;
            try {
                auto symbols = symTable.getSymbols(addr);
                for (auto const& symbol : symbols) {
                    if (symbol->getName().find(labelStr) != std::string::npos) {
                        return false;
                    }
                }
                sym = symTable.createLabel(addr, labelStr, nullptr, SourceType::ANALYSIS);
                createdSym = true;
            }
            catch (ghidra::util::exception::InvalidInputException const&) {
                // Malformed pattern labels are ignored by the original.
            }
            if (sym) {
                sym->setPrimary();
            }
            return createdSym;
        }

        /// Evaluate predecessor-kind constraints, accepting a block start without a predecessor.
        /// @param program Supplies neighboring memory, code/data and incoming references.
        /// @param addr Candidate function start.
        /// @return Result of the exact original predecessor test.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool checkAfterName(Program& program, AddressPtr const& addr) {
            if (afterName) {
                auto addrToCheck = addr->previous();
                if (!addrToCheck || !program.getMemory().contains(addrToCheck)) {
                    return true;
                }
                auto block = program.getMemory().getBlock(addr);
                if (block->getStart()->equals(addr)) {
                    return true;
                }
                auto const& name = *afterName;
                if (name.starts_with("func")) {
                    auto funcAbove = getFunctionAbove(program, addr);
                    if (!funcAbove) {
                        return false;
                    }
                    if (checkAlreadyInFunctionAbove(program, addr, funcAbove)) {
                        return false;
                    }
                }
                else if (name.starts_with("inst")) {
                    auto instr = program.getListing().getInstructionContaining(addrToCheck);
                    if (!instr) {
                        return false;
                    }
                }
                else if (name.starts_with("data")) {
                    auto data = program.getListing().getDefinedDataContaining(addrToCheck);
                    if (!data) {
                        return false;
                    }
                }
                else if (name.starts_with("ptr")) {
                    return pureDataReferencesOnly(program, addr);
                }
                else if (name.starts_with("def")) {
                    auto instr = program.getListing().getInstructionContaining(addrToCheck);
                    if (instr) {
                        if (checkAlreadyInFunctionAbove(program, addr)) {
                            return false;
                        }
                        return true;
                    }
                    auto data = program.getListing().getDefinedDataContaining(addrToCheck);
                    if (data) {
                        return true;
                    }
                    return pureDataReferencesOnly(program, addr);
                }
            }
            return true;
        }

        /// Require a nonempty incoming set containing only non-read/write data references.
        /// @param program Supplies incoming-reference iteration.
        /// @param addrToCheck Candidate referenced function start.
        /// @return True only when every original pure-data condition is satisfied.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool pureDataReferencesOnly(Program& program, AddressPtr const& addrToCheck) {
            auto referencesTo = program.getReferenceManager().getReferencesTo(addrToCheck);
            if (!referencesTo.hasNext()) {
                return false;
            }
            while (referencesTo.hasNext()) {
                auto reference = referencesTo.next();
                auto const& refType = reference->getReferenceType();
                if (refType.isFlow()) {
                    return false;
                }
                if (refType.isRead() || refType.isWrite()) {
                    return false;
                }
                if (refType.isData()) {
                    continue;
                }
                return false;
            }
            return true;
        }

        /// Find the immediately preceding function then delegate the source membership test.
        /// @param program Supplies function and instruction state.
        /// @param addr Candidate pattern mark.
        /// @return True when existing preceding flow already owns the location.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool checkAlreadyInFunctionAbove(Program& program, AddressPtr const& addr) {
            auto funcAbove = getFunctionAbove(program, addr);
            return checkAlreadyInFunctionAbove(program, addr, funcAbove);
        }

        /// Distinguish the preceding function from a different shared-return function at the mark.
        /// @param program Supplies functions, predecessor instruction and references.
        /// @param addr Candidate mark.
        /// @param funcAbove Nullable function containing the preceding byte.
        /// @return Original existing-flow exclusion result.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        bool checkAlreadyInFunctionAbove(Program& program, AddressPtr const& addr, FunctionPtr const& funcAbove) {
            auto addrBefore = addr->previous();
            if (!addrBefore) {
                return false;
            }
            if (funcAbove) {
                auto myfunc = program.getFunctionManager().getFunctionContaining(addr);
                if (myfunc && myfunc->getEntryPoint()->equals(funcAbove->getEntryPoint())) {
                    return true;
                }
                return false;
            }
            auto instr = program.getListing().getInstructionContaining(addrBefore);
            if (instr && addr->equals(instr->getFallThrough())) {
                return true;
            }
            auto referencesTo = program.getReferenceManager().getReferencesTo(addr);
            while (referencesTo.hasNext()) {
                auto reference = referencesTo.next();
                auto const& referenceType = reference->getReferenceType();
                if (referenceType.isData() && !(referenceType.isRead() || referenceType.isWrite())) {
                    continue;
                }
                return true;
            }
            return false;
        }

        /// Look up the function containing the byte immediately preceding a pattern mark.
        /// @param program Supplies function containment.
        /// @param addr Candidate pattern mark.
        /// @return Preceding function or null at an address-space boundary/no function.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        FunctionPtr getFunctionAbove(Program& program, AddressPtr const& addr) {
            FunctionPtr func;
            auto addrBefore = addr->previous();
            if (!addrBefore) {
                return nullptr;
            }
            func = program.getFunctionManager().getFunctionContaining(addrBefore);
            return func;
        }

    protected:
        /// Optionally bookmark a definite pattern-derived function start.
        /// @param program Receives the original analysis bookmark.
        /// @param addr Pattern mark address.
        /// @param match Supplies the original pattern index for description text.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        virtual void bookmarkAction(Program& program, AddressPtr const& addr, Match<Pattern> const& match) {
            if (owner.setbookmark) {
                auto& bookmarkManager = program.getBookmarkManager();
                bookmarkManager.setBookmark(addr, BookmarkType::ANALYSIS, owner.getName(),
                    "Match pattern " + std::to_string(match.getPattern()->getIndex()));
            }
        }

    public:
        /// Restore one funcstart action from its XML attributes.
        /// @param parser Positioned at the funcstart start element.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void restoreXml(XmlPullParser& parser) override {
            auto el = parser.start("funcstart");
            restoreXmlAttributes(el);
            parser.end();
        }

    protected:
        /// Apply every source XML attribute in parser-provided map iteration order.
        /// @param el Action element whose original case-insensitive attribute names are interpreted.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void restoreXmlAttributes(XmlElement const& el) {
            auto const& attributes = el.getAttributes();
            for (auto const& [originalAttrName, attrValue] : attributes.value()) {
                auto attrName = ghidra::util::xml::SpecXmlUtils::javaLowerCase(originalAttrName);
                if (attrName == "after") {
                    afterName = attrValue;
                    if (afterName->starts_with("func")) owner.hasCodeConstraints = true;
                    else if (afterName->starts_with("inst")) owner.hasCodeConstraints = true;
                    else if (afterName->starts_with("data")) owner.hasDataConstraints = true;
                    else if (afterName->starts_with("ptr")) owner.hasDataConstraints = true;
                    else if (afterName->starts_with("def")) owner.hasCodeConstraints = owner.hasDataConstraints = true;
                    else ghidra::util::Msg::error("FunctionStartAction", "funcstart pattern attribute 'after' must be one of 'function', 'instruction', 'data', 'defined'");
                }
                else if (attrName == "validcode") {
                    auto const& validcodeStr = attrValue;
                    if (validcodeStr == "0" || validcodeStr == "false") validCodeMin = NO_VALID_INSTRUCTIONS_REQUIRED;
                    else if (ghidra::util::xml::SpecXmlUtils::equalsIgnoreCase(validcodeStr, "true") ||
                        ghidra::util::xml::SpecXmlUtils::equalsIgnoreCase(validcodeStr, "subroutine")) validCodeMin = MUST_HAVE_VALID_INSTRUCTIONS_NO_MIN;
                    else if (ghidra::util::xml::SpecXmlUtils::equalsIgnoreCase(validcodeStr, "function")) {
                        validFunction = true;
                        owner.hasFunctionStartConstraints = true;
                        validCodeMin = NO_VALID_INSTRUCTIONS_REQUIRED;
                    }
                    else validCodeMin = ghidra::util::xml::SpecXmlUtils::parseInt(validcodeStr);
                    if (validCodeMax == VALID_INSTRUCTIONS_NO_MAX) validCodeMax = validCodeMin;
                }
                else if (attrName == "validcodemax") {
                    auto const& validcodeMaxStr = attrValue;
                    validCodeMax = ghidra::util::xml::SpecXmlUtils::parseInt(validcodeMaxStr);
                    if (validCodeMin == NO_VALID_INSTRUCTIONS_REQUIRED) validCodeMin = MUST_HAVE_VALID_INSTRUCTIONS_NO_MIN;
                }
                else if (attrName == "contiguous") {
                    auto const& fallThruOnlyStr = attrValue;
                    contiguous = true;
                    if (ghidra::util::xml::SpecXmlUtils::equalsIgnoreCase(fallThruOnlyStr, "false")) contiguous = false;
                    else if (ghidra::util::xml::SpecXmlUtils::equalsIgnoreCase(fallThruOnlyStr, "true")) contiguous = true;
                    else ghidra::util::Msg::error("FunctionStartAction", "Bad contiguous option (true,false): " + attrName + " = " + attrValue);
                }
                else if (attrName == "label") label = attrValue;
                else if (attrName == "thunk") isThunk = true;
                else if (attrName == "section") sectionNamePattern = java::util::regex::Pattern::compile(attrValue);
                else if (attrName == "noreturn") noreturn = true;
                else ghidra::util::Msg::error("FunctionStartAction", "Unknown Patten option: " + attrName + " = " + attrValue);
            }
        }
    };

    /// Potential-start action whose context clearing deliberately differs from definite starts.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    class PossibleFunctionStartAction : public FunctionStartAction {
    public:
        /// Bind the original inner-class owner.
        /// @param owner Analyzer retaining result/context lists.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (implicit inner constructor)
        explicit PossibleFunctionStartAction(FunctionStartAnalyzer& owner) : FunctionStartAction(owner) {}

        /// Apply to potential starts without the definite action's explicit context reset.
        /// @param program Program receiving source action mutations.
        /// @param addr Pattern mark address.
        /// @param match Original matched pattern.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void apply(Program& program, AddressPtr const& addr, Match<Pattern> const& match) override {
            if (!checkPreRequisites(program, addr)) {
                return;
            }
            applyActionToSet(program, addr, *owner.potentialFuncResult, match);
        }

    protected:
        /// Optionally bookmark a potential function with the original Possible prefix.
        /// @param program Receives bookmark mutation.
        /// @param addr Pattern mark address.
        /// @param match Supplies original pattern index.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void bookmarkAction(Program& program, AddressPtr const& addr, Match<Pattern> const& match) override {
            if (owner.setbookmark) {
                auto& bookmarkManager = program.getBookmarkManager();
                bookmarkManager.setBookmark(addr, BookmarkType::ANALYSIS, "Possible " + owner.getName(),
                    "Match pattern " + std::to_string(match.getPattern()->getIndex()));
            }
        }

    public:
        /// Restore one possiblefuncstart action through inherited attribute semantics.
        /// @param parser Positioned at this action's start element.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void restoreXml(XmlPullParser& parser) override {
            auto el = parser.start("possiblefuncstart");
            restoreXmlAttributes(el);
            parser.end();
        }
    };

    /// Context action accumulating register values before a later code/function action consumes them.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    class ContextAction : public MatchAction {
        /// Explicit Java outer-instance reference.
        FunctionStartAnalyzer& owner;
        /// Optional register name before XML restoration.
        std::optional<std::string> contextRegName;
        /// Optional signed arbitrary-precision value before restoration/construction.
        std::optional<BigInteger> value;
    public:
        /// Preserve the original empty explicit constructor plus C++ outer binding.
        /// @param owner Analyzer receiving context accumulation.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        explicit ContextAction(FunctionStartAnalyzer& owner) : owner(owner) {}

        /// Construct an explicit context action with the original register/value pair.
        /// @param owner Analyzer retaining accumulated context values.
        /// @param registerName Context register name; C++ spelling avoids the reserved register keyword.
        /// @param value Signed arbitrary-precision value.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        ContextAction(FunctionStartAnalyzer& owner, std::string registerName, BigInteger value)
            : owner(owner), contextRegName(std::move(registerName)), value(std::move(value)) {}

        /// Accumulate context only at undefined data or an absent code unit.
        /// @param program Supplies listing definitions and named context registers.
        /// @param addr Pattern mark.
        /// @param match Original matched pattern, unused by this action.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void apply(Program& program, AddressPtr const& addr, Match<Pattern> const& match) override {
            auto& listing = program.getListing();
            auto cu = listing.getCodeUnitContaining(addr);
            if (cu) {
                if (auto data = std::dynamic_pointer_cast<Data>(cu)) {
                    if (data->isDefined()) {
                        return;
                    }
                }
                else {
                    return;
                }
            }
            if (!owner.contextValueList) {
                owner.contextValueList.emplace();
            }
            auto contextReg = program.getProgramContext().getRegister(contextRegName.value());
            if (contextReg) {
                owner.contextValueList->push_back(std::make_shared<RegisterValue>(contextReg, value.value()));
            }
        }

        /// Decode the original signed-long XML value before BigInteger.valueOf.
        /// @param parser Positioned at setcontext start element.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        void restoreXml(XmlPullParser& parser) override {
            auto el = parser.start("setcontext");
            contextRegName = el.getAttribute("name");
            auto val = ghidra::util::xml::SpecXmlUtils::decodeLong(el.getAttribute("value"));
            value = BigInteger::valueOf(val);
            parser.end();
        }

        /// Expose the original nullable context register name.
        /// @return Register-name Java String analogue.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        std::optional<std::string> getName() const { return contextRegName; }

        /// Expose the original nullable arbitrary-precision context value.
        /// @return Signed value or absent before initialization.
        /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
        std::optional<BigInteger> getValue() const { return value; }
    };

    /// Determine whether any pattern file applies to the program's specification.
    /// @param program Program used by decision-tree constraints.
    /// @return True when Patterns finds at least one applicable file.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    bool canAnalyze(Program& program) override {
        auto patternDecisionTree = getPatternDecisionTree();
        auto hasPatterns = Patterns::hasPatternFiles(program, patternDecisionTree);
        return hasPatterns;
    }

    /// Retrieve/create the Program-owned pre-function breadcrumb map.
    /// @param program Program owning the map and duplicate-name rules.
    /// @return Cached existing or newly created map.
    /// @throws ghidra::util::exception::AssertException For an impossible post-lookup creation collision upstream.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    std::shared_ptr<AddressSetPropertyMap> getOrCreatePotentialMatchPropertyMap(Program& program) {
        if (potentialMatchAddressSetPropertyMap) {
            return potentialMatchAddressSetPropertyMap;
        }
        potentialMatchAddressSetPropertyMap = program.getAddressSetPropertyMap(PRE_FUNCTION_MATCH_PROPERTY_NAME);
        if (potentialMatchAddressSetPropertyMap) {
            return potentialMatchAddressSetPropertyMap;
        }
        try {
            potentialMatchAddressSetPropertyMap = program.createAddressSetPropertyMap(std::string(PRE_FUNCTION_MATCH_PROPERTY_NAME));
        }
        catch (ghidra::util::exception::DuplicateNameException const&) {
            throw ghidra::util::exception::AssertException("Can't get DuplicateNameException since we tried to get it first");
        }
        return potentialMatchAddressSetPropertyMap;
    }

    /// Match patterns, preserve context callbacks, protect code and schedule real/deferred starts.
    /// @param program Program receiving pattern actions and scheduled code/function operations.
    /// @param set Newly added bytes/code/data/functions for this phase.
    /// @param monitor Search cancellation/progress monitor.
    /// @param log Receives the original search-state initialization diagnostic.
    /// @return False when initialization returns null, otherwise true after scheduling.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    bool added(Program& program, AddressSetView const& set, TaskMonitor& monitor, MessageLog& log) override {
        auto searcher = initialize(program);
        if (!searcher) {
            std::string message = "Could not initialize a search state.";
            log.appendMsg(getName(), message);
            log.setStatus(message);
            return false;
        }
        auto doExecutableBlocksOnly = checkForExecuteBlock(program) && executableBlocksOnly;
        getOrCreatePotentialMatchPropertyMap(program)->remove(set);

        /// Original anonymous MemoryBytePatternSearcher subclass, binding Java captures explicitly.
        class AnalyzerMemorySearcher final : public MemoryBytePatternSearcher {
            /// Analyzer whose context list is isolated for each matched action sequence.
            FunctionStartAnalyzer& owner;
            /// Program captured by the original postMatchApply callback.
            Program& program;
        public:
            /// Bind source anonymous-class captures.
            /// @param owner Analyzer state. @param program Program receiving final context.
            /// @param searcher Initialized original bulk byte-pattern searcher.
            /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java (anonymous constructor)
            AnalyzerMemorySearcher(FunctionStartAnalyzer& owner, Program& program,
                std::shared_ptr<BulkPatternSearcher<Pattern>> const& searcher)
                : MemoryBytePatternSearcher("Function Starts", searcher), owner(owner), program(program) {}

            /// Clear context before every match's action list.
            /// @param actions Matched actions; unused by the Java callback.
            /// @param addr Match mark; unused by this pre-callback.
            /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
            void preMatchApply(std::vector<std::shared_ptr<MatchAction>> const& actions, AddressPtr const& addr) override {
                owner.contextValueList.reset();
            }

            /// Apply remaining context only for satisfied postconditions, then always discard the list.
            /// @param actions Matched action sequence; unused by the Java callback.
            /// @param addr Match mark receiving final context.
            /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
            void postMatchApply(std::vector<std::shared_ptr<MatchAction>> const& actions, AddressPtr const& addr) override {
                if (!owner.postreqFailedResult->contains(addr)) {
                    owner.setCurrentContext(program, addr);
                }
                owner.contextValueList.reset();
            }
        };
        AnalyzerMemorySearcher memorySearcher(*this, program, searcher);
        memorySearcher.setSearchExecutableOnly(doExecutableBlocksOnly);
        memorySearcher.search(program, set, monitor);
        auto& analysisManager = AutoAnalysisManager::getAnalysisManager(program);
        if (!disassemResult->isEmpty()) {
            auto doNowDisassembly = disassemResult->intersect(*funcResult);
            analysisManager.disassemble(doNowDisassembly);
            auto delayedDisassembly = disassemResult->subtract(*funcResult);
            analysisManager.disassemble(delayedDisassembly, AnalysisPriority::DISASSEMBLY);
        }
        analysisManager.setProtectedLocations(*codeLocations);
        if (!potentialFuncResult->isEmpty()) {
            potentialFuncResult = std::make_shared<AddressSet>(potentialFuncResult->subtract(*funcResult));
            auto analyzer = std::make_shared<PossibleDelayedFunctionCreator>();
            analysisManager.scheduleOneTimeAnalysis(analyzer, *potentialFuncResult);
        }
        if (!funcResult->isEmpty()) {
            analysisManager.createFunction(*funcResult, false);
        }
        return true;
    }

private:
    /// Detect whether any memory block carries an execute flag.
    /// @param program Supplies memory-block iteration.
    /// @return True upon the first executable block.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    bool checkForExecuteBlock(Program& program) {
        auto blocks = program.getMemory().getBlocks();
        for (auto const& block : blocks) {
            if (block->isExecute()) {
                return true;
            }
        }
        return false;
    }

public:
    /// Register the two original settings without introducing new options.
    /// @param options Mutable analyzer option group.
    /// @param program Associated Program; unused by the original method.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        options.registerOption(OPTION_NAME_DATABLOCKS, false, nullptr, "Search for byte patterns in blocks that are not executable");
        options.registerOption(OPTION_NAME_BOOKMARKS, setbookmark, nullptr, "Place a bookmark at functions that were discovered by a pattern");
    }

    /// Apply search-block inversion and bookmark settings in original callback order.
    /// @param options Analyzer option group to read.
    /// @param program Associated Program; unused by Java.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        auto datablocks = options.getBoolean(OPTION_NAME_DATABLOCKS, false);
        executableBlocksOnly = !datablocks;
        setbookmark = options.getBoolean(OPTION_NAME_BOOKMARKS, setbookmark);
    }

protected:
    /// Reset invocation results and select explicit, cached or newly parsed pattern state.
    /// @param program Supplies pattern-file decision constraints.
    /// @return Initialized searcher or null on the original parse/empty-list failure paths.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    std::shared_ptr<BulkPatternSearcher<Pattern>> initialize(Program& program) {
        potentialFuncResult = std::make_shared<AddressSet>();
        disassemResult = std::make_shared<AddressSet>();
        codeLocations = std::make_shared<AddressSet>();
        postreqFailedResult = std::make_shared<AddressSet>();
        funcResult = std::make_shared<AddressSet>();
        if (explicitSearcher) {
            return explicitSearcher;
        }
        if (patternSearcher) {
            return patternSearcher;
        }
        std::optional<std::vector<std::shared_ptr<Pattern>>> patternlist{std::in_place};
        try {
            auto patternDecisionTree = getPatternDecisionTree();
            auto fileList = Patterns::findPatternFiles(program, patternDecisionTree);
            patternlist = readPatterns(fileList, program);
        }
        catch (std::exception const& error) {
            ghidra::util::Msg::error("FunctionStartAnalyzer", "Couldn't load pattern files", error);
            return nullptr;
        }
        if (!patternlist) {
            return nullptr;
        }
        if (patternlist->empty()) {
            return nullptr;
        }
        auto searcher = std::make_shared<BulkPatternSearcher<Pattern>>(*patternlist);
        return searcher;
    }

private:
    /// Read every selected source file, reporting all failures before rejecting the combined list.
    /// @param filelist Ordered pattern resources selected by the decision tree.
    /// @param program Original unused Program argument.
    /// @return Combined list when every file succeeded; absent if any file failed.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    std::optional<std::vector<std::shared_ptr<Pattern>>> readPatterns(std::vector<ResourceFile> const& filelist, Program& program) {
        std::vector<std::shared_ptr<Pattern>> patlist;
        bool success = true;
        for (auto const& element : filelist) {
            try {
                Pattern::readPatterns(element, patlist, *this);
            }
            catch (std::exception const& error) {
                ghidra::util::Msg::error("FunctionStartAnalyzer", "Pattern file error (" + element.getAbsolutePath() + ")", error);
                success = false;
            }
        }
        if (!success) {
            return std::nullopt;
        }
        return patlist;
    }

public:
    /// Instantiate exactly the four original named pattern actions.
    /// @param nm XML action element name, case-sensitive as the source.
    /// @return New stateful inner action or null for unknown names.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    std::shared_ptr<MatchAction> getMatchActionByName(std::string const& nm) override {
        if (nm == "funcstart") return std::make_shared<FunctionStartAction>(*this);
        else if (nm == "possiblefuncstart") return std::make_shared<PossibleFunctionStartAction>(*this);
        else if (nm == "codeboundary") return std::make_shared<CodeBoundaryAction>(*this);
        else if (nm == "setcontext") return std::make_shared<ContextAction>(*this);
        return nullptr;
    }

    /// Instantiate the original alignment post-rule, with no additional accepted names.
    /// @param nm Case-sensitive XML post-rule name.
    /// @return New AlignRule or null for unrecognized names.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    std::shared_ptr<PostRule> getPostRuleByName(std::string const& nm) override {
        if (nm == "align") return std::make_shared<AlignRule>();
        return nullptr;
    }
};
}
