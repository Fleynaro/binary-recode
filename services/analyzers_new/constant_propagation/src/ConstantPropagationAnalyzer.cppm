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
// Module purpose: Preserve the original constant-reference analyzer's processor
// selection, function-start partition, parallel propagation, residual sequential
// traversal, evaluator setup, data creation, and options. The SymbolicPropogator
// remains an independent translated dependency, never an old-analyzer adapter.
export module analyzers_new.ConstantPropagationAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.CodeUnitInsertionException;
import analyzers_new.task;
import analyzers_new.analyzer;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.JavaHashSet;
import analyzers_new.analysis;
import analyzers_new.concurrent;
import analyzers_new.SymbolicPropogator;
import analyzers_new.ConstantPropagationContextEvaluator;
import analyzers_new.AnalyzerTelemetry;
import recode.observability.telemetry;

export namespace ghidra::app::plugin::core::analysis {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::symbol;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;
using ghidra::util::exception::CancelledException;
using ghidra::app::util::importer::MessageLog;
using ghidra::program::util::SymbolicPropogator;
using ghidra::util::datastruct::JavaHashSet;

/// Runs the source constant-reference algorithm over instruction notifications.
/// Processor-specific subclasses retain shared options and specialize evaluation.
class ConstantPropagationAnalyzer : public AbstractAnalyzer {
    /// The leading blank is part of the original processor-prefixed display name.
    static constexpr std::string_view NAME = " Constant Reference Analyzer";
protected:
    /// Original description suffix, including its leading blank.
    static constexpr std::string_view DESCRIPTION =
        " Constant Propagation Analyzer for constant references computed with multiple instructions.";
    /// Parameter/return reference option name.
    static constexpr std::string_view OPTION_NAME = "Function parameter/return Pointer analysis";
    /// Parameter/return option description.
    static constexpr std::string_view OPTION_DESCRIPTION =
        "Turn on to check if values passed as parameters or returned could be pointer references";
    /// Original parameter/return reference default.
    static constexpr bool OPTION_DEFAULT_VALUE = true;
    /// Known-pointer-parameter option key.
    static constexpr std::string_view POINTER_PARAM_OPTION_NAME = "Require pointer param data type";
    /// Known-pointer-parameter help text.
    static constexpr std::string_view POINTER_PARAM_OPTION_DESCRIPTION =
        "Turn on to require values passed as parameters or returned to be a known pointer data type";
    /// Original known-pointer-parameter default before canAnalyze adjusts it.
    static constexpr bool POINTER_PARAM_OPTION_DEFAULT_VALUE = false;
    /// Stored-pointer-value option key.
    static constexpr std::string_view STORED_OPTION_NAME = "Stored Value Pointer analysis";
    /// Stored-pointer-value help text.
    static constexpr std::string_view STORED_OPTION_DESCRIPTION =
        "Turn on to check if values stored into memory or the stack could be pointer references";
    /// Original stored-pointer-value default before processor adjustment.
    static constexpr bool STORED_OPTION_DEFAULT_VALUE = true;
    /// Writable-memory trust option key.
    static constexpr std::string_view TRUST_WRITEMEM_OPTION_NAME = "Trust values read from writable memory";
    /// Writable-memory trust help text.
    static constexpr std::string_view TRUST_WRITEMEM_OPTION_DESCRIPTION =
        "Turn on to trust values read from writable memory";
    /// Original writable-memory trust default.
    static constexpr bool TRUST_WRITEMEM_OPTION_DEFAULT_VALUE = true;
    /// Original parallel-worker limit option key.
    static constexpr std::string_view MAX_THREAD_COUNT_OPTION_NAME = "Max Threads";
    /// Original reason for bounding database concurrency.
    static constexpr std::string_view MAX_THREAD_COUNT_OPTION_DESCRIPTION =
        "Maximum threads for constant propagation.  Too many threads causes thrashing in DB.";
    /// Original default worker count; diagnostics must not silently change it.
    static constexpr std::int32_t MAX_THREAD_COUNT_OPTION_DEFAULT_VALUE = 2;
    /// Absolute load/store reference minimum option key.
    static constexpr std::string_view MIN_KNOWN_REFADDRESS_OPTION_NAME = "Min absolute reference";
    /// Original load/store option description and spelling.
    static constexpr std::string_view MIN_KNOWN_REFADDRESS_OPTION_DESCRIPTION =
        "Minimum address for calcuated constant store/load references";
    /// Original absolute-reference minimum.
    static constexpr std::int32_t MIN_KNOWN_REFADDRESS_OPTION_DEFAULT_VALUE = 4;
    /// Minimum speculative-reference option key.
    static constexpr std::string_view MIN_SPECULATIVE_REFADDRESS_OPTION_NAME = "Speculative reference min";
    /// Minimum speculative-reference help text.
    static constexpr std::string_view MIN_SPECULATIVE_REFADDRESS_OPTION_DESCRIPTION =
        "Minimum speculative reference address for offsets and parameters";
    /// Original pre-processor speculative minimum.
    static constexpr std::int32_t MIN_SPECULATIVE_REFADDRESS_OPTION_DEFAULT_VALUE = 1024;
    /// Speculative distance from address-space end option key.
    static constexpr std::string_view MAX_SPECULATIVE_REFADDRESS_OPTION_NAME = "Speculative reference max";
    /// Original maximum speculative-reference description and spelling.
    static constexpr std::string_view MAX_SPECULATIVE_REFADDRESS_OPTION_DESCRIPTION =
        "Prototype - Maxmimum speculative reference address offset from the end of memory for offsets and parameters";
    /// Original pre-processor speculative maximum distance.
    static constexpr std::int32_t MAX_SPECULATIVE_REFADDRESS_OPTION_DEFAULT_VALUE = 256;
    /// Complex-data creation option key.
    static constexpr std::string_view CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_NAME = "Create Data from pointer";
    /// Complex-data creation help text.
    static constexpr std::string_view CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_DESCRIPTION =
        "Create complex data types from pointers if the data type is known, currently from function parameters.";
    /// Original disabled complex-data creation default.
    static constexpr bool CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_DEFAULT_VALUE = false;
    /// Original residual-analysis progress notification cadence.
    static constexpr std::int32_t NOTIFICATION_INTERVAL = 100;
    /// Effective parameter/return pointer-reference checking option.
    bool checkParamRefsOption = OPTION_DEFAULT_VALUE;
    /// Effective restriction to known pointer parameter data types.
    bool checkPointerParamRefsOption = POINTER_PARAM_OPTION_DEFAULT_VALUE;
    /// Effective stored-value reference checking option.
    bool checkStoredRefsOption = STORED_OPTION_DEFAULT_VALUE;
    /// Effective writable-memory trust option.
    bool trustWriteMemOption = TRUST_WRITEMEM_OPTION_DEFAULT_VALUE;
    /// Effective complex-data creation option.
    bool createComplexDataFromPointers = CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_DEFAULT_VALUE;
    /// Effective original worker limit, validated against the shared pool.
    std::int32_t maxThreadCount = MAX_THREAD_COUNT_OPTION_DEFAULT_VALUE;
    /// Effective minimum absolute load/store reference offset.
    std::int64_t minStoreLoadRefAddress = MIN_KNOWN_REFADDRESS_OPTION_DEFAULT_VALUE;
    /// Effective minimum speculative reference offset.
    std::int64_t minSpeculativeRefAddress = MIN_SPECULATIVE_REFADDRESS_OPTION_DEFAULT_VALUE;
    /// Effective speculative offset exclusion from the end of memory.
    std::int64_t maxSpeculativeRefAddress = MAX_SPECULATIVE_REFADDRESS_OPTION_DEFAULT_VALUE;
    /// Source field retained for processor subclasses, initially false.
    bool followConditional = false;
    /// Processor names claimed by specialized analyzers, shared across instances.
    inline static JavaHashSet<std::string> handledProcessors;
    /// Source processor registration; the typed constructor intentionally leaves Basic.
    std::string processorName = "Basic";

    /// Exclude nonmapped uninitialized memory blocks before instruction evaluation.
    /// @param program Program supplying memory block initialization/mapping flags.
    /// @param set Mutable callback snapshot from which complete block ranges are deleted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void removeUninitializedBlocks(Program& program, AddressSet& set) {
        auto blocks = program.getMemory().getBlocks();
        for (const auto& block : blocks) {
            if (block->isInitialized()) {
                continue;
            }
            if (block->isMapped()) {
                continue; // Source keeps byte-mapped blocks despite their uninitialized flag.
            }
            set.deleteRange(block->getStart(), block->getEnd());
        }
    }

    /// Partition starts from existing function bodies, incoming calls, and residual range minima.
    /// @param program Program whose functions/references define independent flow starts.
    /// @param set Mutable residual set, with covered bodies and selected starts removed.
    /// @param locations Java-ordered value set receiving propagation start addresses.
    /// @param monitor Cancellation and progress monitor.
    /// @throws CancelledException At each source iteration checkpoint.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void findLocationsRemoveFunctionBodies(Program& program, AddressSet& set,
        JavaHashSet<AddressPtr>& locations, TaskMonitor& monitor) {
        monitor.setMessage("Finding function locations...");
        auto total = set.getNumAddresses();
        monitor.initialize(total);
        AddressSet inBodySet;
        auto fiter = program.getFunctionManager().getFunctionsOverlapping(set);
        while (fiter.hasNext()) {
            monitor.checkCancelled();
            auto function = fiter.next();
            locations.add(function->getEntryPoint());
            inBodySet.add(function->getBody());
        }
        monitor.setProgress(total - inBodySet.getNumAddresses());
        set.deleteSet(inBodySet);
        auto& referenceManager = program.getReferenceManager();
        AddressSet outOfBodySet;
        auto firstDestination = set.getMinAddress();
        auto lastDestination = set.getMaxAddress();
        if (firstDestination && lastDestination) {
            // The target interface iterates from a starting destination; filter the callback set locally
            // to preserve the source range-limited call-destination scan without a missing overload.
            auto referenceDestinationIterator = referenceManager.getReferenceDestinationIterator(firstDestination, true);
            while (referenceDestinationIterator.hasNext()) {
                monitor.checkCancelled();
                auto address = referenceDestinationIterator.next();
                if (address->compareTo(lastDestination) > 0) {
                    break;
                }
                if (!set.contains(address)) {
                    continue;
                }
                auto referencesTo = referenceManager.getReferencesTo(address);
                while (referencesTo.hasNext()) {
                    auto reference = referencesTo.next();
                    if (reference->getReferenceType().isCall()) {
                        locations.add(address);
                        outOfBodySet.add(address);
                        break;
                    }
                }
            }
        }
        monitor.incrementProgress(outOfBodySet.getNumAddresses());
        set.deleteSet(outOfBodySet);
        outOfBodySet = AddressSet();
        auto addressRanges = set.getAddressRanges();
        while (addressRanges.hasNext()) {
            monitor.checkCancelled();
            auto addressRange = addressRanges.next();
            locations.add(addressRange->getMinAddress());
            outOfBodySet.add(addressRange->getMinAddress());
        }
        monitor.incrementProgress(outOfBodySet.getNumAddresses());
        set.deleteSet(outOfBodySet);
    }

    /// Retain the source's older local parallel path, distinct from the inherited active path.
    /// @param program Program analyzed by worker callbacks.
    /// @param locations Java HashSet iteration order used when adding pending starts.
    /// @param monitor Cancellation/progress monitor shared with the original queue.
    /// @return Union of flowed addresses, including partial completed work.
    /// @throws CancelledException Before queue creation if already cancelled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    std::shared_ptr<AddressSetView> runAddressAnalysis(Program& program,
        const JavaHashSet<AddressPtr>& locations, TaskMonitor& monitor) {
        monitor.checkCancelled();
        auto analyzedSet = std::make_shared<AddressSet>();
        if (locations.isEmpty()) {
            return analyzedSet;
        }
        auto pool = AutoAnalysisManager::getSharedAnalsysThreadPool();
        monitor.setMessage("Analyzing functions...");
        monitor.setMaximum(locations.size());
        std::recursive_mutex analyzedMutex;
        auto callback = [&](AddressPtr loc, TaskMonitor& taskMonitor) -> std::shared_ptr<AddressSetView> {
            {
                std::lock_guard lock(analyzedMutex);
                if (analyzedSet->contains(loc)) {
                    taskMonitor.incrementProgress(1);
                    return std::make_shared<AddressSet>();
                }
            }
            try {
                auto result = analyzeLocation(program, loc, nullptr, taskMonitor);
                {
                    std::lock_guard lock(analyzedMutex);
                    analyzedSet->add(*result);
                }
                taskMonitor.incrementProgress(1);
                return result;
            }
            catch (const CancelledException&) {
                return nullptr;
            }
        };
        if (maxThreadCount > pool->getMaxThreadCount() || maxThreadCount < 1) {
            maxThreadCount = 1;
        }
        auto queue = generic::concurrent::ConcurrentQBuilder<AddressPtr, std::shared_ptr<AddressSetView>>()
            .setThreadPool(pool).setMaxInProgress(maxThreadCount).setMonitor(monitor).build(callback);
        queue->add(locations);
        queue->waitUntilDone();
        return analyzedSet;
    }

public:
    /// Construct the Basic fallback analyzer, claiming its original processor marker.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    ConstantPropagationAnalyzer() : ConstantPropagationAnalyzer("Basic") {}
    /// Construct a normal instruction analyzer with processor claim and priority 596.
    /// @param processorName Display/selection name, including Basic for fallback behavior.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    explicit ConstantPropagationAnalyzer(std::string processorName)
        : AbstractAnalyzer(processorName + std::string(NAME), processorName + std::string(DESCRIPTION),
            AnalyzerType::INSTRUCTION_ANALYZER) {
        claimProcessor(processorName);
        this->processorName = std::move(processorName);
        setPriority(AnalysisPriority::REFERENCE_ANALYSIS.before().before().before().before());
    }
    /// Preserve the distinct typed constructor which does not claim or assign processorName.
    /// @param processorName Prefix used only for name/description in this source constructor.
    /// @param type Event subscription category for this registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    ConstantPropagationAnalyzer(std::string processorName, AnalyzerType type)
        : AbstractAnalyzer(processorName + std::string(NAME), processorName + std::string(DESCRIPTION), type) {}

    /// Reserve a processor for a more specific registration.
    /// @param processorName Case-sensitive source processor name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    static void claimProcessor(const std::string& processorName) { handledProcessors.add(processorName); }
    /// Query whether a specialized analyzer has claimed a processor.
    /// @param processorName Case-sensitive source processor name.
    /// @return True when the shared set contains the exact value.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    static bool isClaimedProcessor(const std::string& processorName) { return handledProcessors.contains(processorName); }

    /// Select a matching processor after applying its original pointer-analysis defaults.
    /// @param program Program supplying language/address-space/pointer metadata.
    /// @return True for this processor or an unclaimed Basic fallback.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    bool canAnalyze(Program& program) override {
        bool isHarvard = &program.getLanguage().getDefaultSpace() != &program.getLanguage().getDefaultDataSpace();
        checkPointerParamRefsOption = program.getDefaultPointerSize() <= 2 || isHarvard;
        checkStoredRefsOption = program.getDefaultPointerSize() > 2 && !isHarvard;
        auto size = program.getAddressFactory().getDefaultAddressSpace().getSize();
        minSpeculativeRefAddress = static_cast<std::int64_t>(size) * 16;
        maxSpeculativeRefAddress = static_cast<std::int64_t>(size) * 8;
        checkParamRefsOption = dynamic_cast<SegmentedAddressSpace*>(
            &program.getAddressFactory().getDefaultAddressSpace()) == nullptr;
        if (processorName == "Basic") {
            if (handledProcessors.contains(program.getLanguage().getProcessor().toString())) {
                return false;
            }
            return true;
        }
        return program.getLanguage().getProcessor().equals(Processor::findOrPossiblyCreateProcessor(processorName));
    }

    /// Evaluate known starts in parallel, then consume the remaining set sequentially.
    /// @param program Program mutated through propagation/evaluator dependencies.
    /// @param set Instruction notification view copied before local deletions.
    /// @param monitor Cancellation/progress monitor propagated to worker callbacks.
    /// @param log Original callback log, unused by this source algorithm.
    /// @return True even after a noncancellation propagation exception, matching Java.
    /// @throws CancelledException At source checkpoints and propagated queue cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    bool added(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) override {
        bool recodeX86Analyzer = processorName == "x86";
        auto message = recodeX86Analyzer ? "x86 constant reference analysis completed" : "Constant propagation completed";
        auto stage = AnalyzerTelemetry::beginStage(recodeX86Analyzer ? "analyzer.x86_constant_reference" :
            "analyzer.constant_propagation", getName(), program, set, monitor, message);
        AddressSet unanalyzedSet(set);
        removeUninitializedBlocks(program, unanalyzedSet);
        try {
            JavaHashSet<AddressPtr> locations;
            findLocationsRemoveFunctionBodies(program, unanalyzedSet, locations, monitor);
            auto locationCount = locations.size();
            monitor.initialize(locationCount);
            if (locationCount != 0) {
                monitor.setMessage(getName());
                auto resultSet = runParallelAddressAnalysis(program, locations, nullptr, maxThreadCount, monitor);
                unanalyzedSet.deleteSet(*resultSet);
            }
            if (!unanalyzedSet.isEmpty()) {
                analyzeSet(program, unanalyzedSet, monitor);
            }
        }
        catch (const CancelledException&) {
            throw;
        }
        catch (const std::exception& error) {
            // The telemetry API consumes a span, so retain its field backing storage through the call.
            const std::array<recode::observability::telemetry::Field, 1> fields{{
                {"error.message", std::string{error.what()}}
            }};
            recode::observability::telemetry::log(recode::observability::telemetry::Severity::error,
                "analyzer", "caught exception", fields);
        }
        stage.complete(true, message);
        return true;
    }

    /// Traverse residual instructions without processing an unchanged minimum forever.
    /// @param program Program whose instruction listing supplies flow starts.
    /// @param todoSet Mutable residual addresses consumed according to actual flowed results.
    /// @param monitor Progress/cancellation monitor.
    /// @throws CancelledException At each source loop checkpoint.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void analyzeSet(Program& program, AddressSet& todoSet, TaskMonitor& monitor) {
        auto totalNumAddresses = todoSet.getNumAddresses();
        monitor.initialize(totalNumAddresses);
        auto& listing = program.getListing();
        std::int32_t count = 0;
        while (!todoSet.isEmpty()) {
            monitor.checkCancelled();
            // Java int increment wraps, even though ordinary ranges rarely approach this bound.
            auto oldCount = count;
            count = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(count) + 1U);
            if (oldCount % NOTIFICATION_INTERVAL == 0) {
                monitor.setProgress(totalNumAddresses - todoSet.getNumAddresses());
            }
            auto nextAddr = todoSet.getMinAddress();
            auto instr = listing.getInstructionAt(nextAddr);
            if (instr == nullptr) {
                instr = listing.getInstructionAfter(nextAddr);
                if (instr == nullptr) {
                    break;
                }
                nextAddr = instr->getMinAddress();
                if (!todoSet.contains(nextAddr)) {
                    todoSet.deleteFromMin(nextAddr);
                    continue;
                }
            }
            auto start = instr->getMinAddress();
            auto resultSet = analyzeLocation(program, start, &todoSet, monitor);
            if (resultSet != nullptr) {
                if (!start->equals(todoSet.getMinAddress())) {
                    todoSet.deleteFromMin(start);
                }
                todoSet.deleteSet(*resultSet);
            }
            if (resultSet == nullptr || resultSet->isEmpty()) {
                todoSet.deleteRange(start, start);
            }
        }
    }

    /// Configure one propagator and prefer a real multi-address function body restriction.
    /// @param program Program whose listing/functions/context are analyzed.
    /// @param start Requested start, possibly inside a known function.
    /// @param set Optional residual restriction; null means unrestricted flow.
    /// @param monitor Cancellation monitor passed through every propagation layer.
    /// @return The actual flowed address set; an empty set when start is not an instruction.
    /// @throws CancelledException Before analysis and at propagation checkpoints.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    std::shared_ptr<AddressSetView> analyzeLocation(Program& program, AddressPtr start,
        const AddressSetView* set, TaskMonitor& monitor) override {
        monitor.checkCancelled();
        if (program.getListing().getInstructionAt(start) == nullptr) {
            return std::make_shared<AddressSet>();
        }
        auto flowStart = start;
        const AddressSetView* flowSet = set;
        auto func = program.getFunctionManager().getFunctionContaining(start);
        if (func != nullptr) {
            const auto& body = func->getBody();
            if (body.getNumAddresses() > 1) {
                flowSet = &body;
            }
            flowStart = func->getEntryPoint();
        }
        SymbolicPropogator symEval(program, false);
        symEval.setParamRefCheck(checkParamRefsOption);
        symEval.setParamPointerRefCheck(checkPointerParamRefsOption);
        symEval.setReturnRefCheck(checkParamRefsOption);
        symEval.setStoredRefCheck(checkStoredRefsOption);
        return flowConstants(program, flowStart, flowSet, symEval, monitor);
    }

    /// Supply the source evaluator configuration to the symbolic flow engine.
    /// @param program Program retained for source-compatible processor overrides.
    /// @param flowStart Entry at which symbolic state begins.
    /// @param flowSet Optional address restriction.
    /// @param symEval Propagator owned by analyzeLocation for this invocation.
    /// @param monitor Monitor passed unchanged into context propagation.
    /// @return Complete address set reached by the propagator.
    /// @throws CancelledException At original propagation checkpoints.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    virtual std::shared_ptr<AddressSetView> flowConstants(Program& program, AddressPtr flowStart,
        const AddressSetView* flowSet, SymbolicPropogator& symEval, TaskMonitor& monitor) {
        ConstantPropagationContextEvaluator eval(monitor);
        eval.setTrustWritableMemory(trustWriteMemOption)
            .setMinSpeculativeOffset(minSpeculativeRefAddress)
            .setMaxSpeculativeOffset(maxSpeculativeRefAddress)
            .setMinStoreLoadOffset(minStoreLoadRefAddress)
            .setCreateComplexDataFromPointers(createComplexDataFromPointers);
        return std::make_shared<AddressSet>(symEval.flowConstants(flowStart, flowSet, eval, true, monitor));
    }

    /// Apply constant mutability only when a datatype declares that settings definition.
    /// @param data Data instance whose own settings are updated by the definition.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void markDataAsConstant(const DataPtr& data) {
        auto settings = data->getDataType()->getSettingsDefinitions();
        for (const auto& setting : settings) {
            if (auto mutabilitySetting = std::dynamic_pointer_cast<MutabilitySettingsDefinition>(setting)) {
                mutabilitySetting->setChoice(*data, MutabilitySettingsDefinition::CONSTANT);
            }
        }
    }

    /// Create an undefined scalar only under the original size/conflict rules.
    /// @param program Program whose listing owns data/code-unit mutations.
    /// @param address Scalar start address.
    /// @param size Requested byte length; values outside [1,8] are ignored.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void createData(Program& program, const AddressPtr& address, std::int32_t size) {
        if (size < 1 || size > 8) {
            return;
        }
        if (!program.getListing().isUndefined(address, address)) {
            auto data = program.getListing().getDataAt(address);
            if (data == nullptr) {
                return;
            }
            if (std::dynamic_pointer_cast<Undefined>(data->getDataType())) {
                if (data->getLength() >= size) {
                    return;
                }
                program.getListing().clearCodeUnits(address, address, false);
            }
            else {
                return;
            }
        }
        auto dt = Undefined::getUndefinedDataType(size);
        try {
            program.getListing().createData(address, dt);
        }
        catch (const ghidra::program::model::util::CodeUnitInsertionException&) {
            // Source deliberately ignores an insertion conflict after the attempt.
        }
    }

    /// Keep the fallback enabled; processor claims are resolved by canAnalyze.
    /// @param p Original program parameter, unused by this constant return.
    /// @return True for the source default profile.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    bool getDefaultEnablement(Program& p) override { return true; }

    /// Register original option names/types using processor-adjusted instance defaults.
    /// @param options Analyzer-specific options container.
    /// @param program Source callback parameter, unused by this registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        options.registerOption(OPTION_NAME, checkParamRefsOption, std::nullopt, OPTION_DESCRIPTION);
        options.registerOption(STORED_OPTION_NAME, checkStoredRefsOption, std::nullopt, STORED_OPTION_DESCRIPTION);
        options.registerOption(TRUST_WRITEMEM_OPTION_NAME, trustWriteMemOption, std::nullopt, TRUST_WRITEMEM_OPTION_DESCRIPTION);
        options.registerOption(CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_NAME, createComplexDataFromPointers,
            std::nullopt, CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_DESCRIPTION);
        options.registerOption(POINTER_PARAM_OPTION_NAME, checkPointerParamRefsOption, std::nullopt, POINTER_PARAM_OPTION_DESCRIPTION);
        options.registerOption(MAX_THREAD_COUNT_OPTION_NAME, maxThreadCount, std::nullopt, MAX_THREAD_COUNT_OPTION_DESCRIPTION);
        options.registerOption(MIN_KNOWN_REFADDRESS_OPTION_NAME, minStoreLoadRefAddress, std::nullopt, MIN_KNOWN_REFADDRESS_OPTION_DESCRIPTION);
        options.registerOption(MIN_SPECULATIVE_REFADDRESS_OPTION_NAME, minSpeculativeRefAddress, std::nullopt, MIN_SPECULATIVE_REFADDRESS_OPTION_DESCRIPTION);
        options.registerOption(MAX_SPECULATIVE_REFADDRESS_OPTION_NAME, maxSpeculativeRefAddress, std::nullopt, MAX_SPECULATIVE_REFADDRESS_OPTION_DESCRIPTION);
    }

    /// Refresh every original option without applying additional clamping.
    /// @param options Analyzer-specific registered values.
    /// @param program Source callback parameter, unused by this refresh.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        checkParamRefsOption = options.getBoolean(OPTION_NAME, checkParamRefsOption);
        checkPointerParamRefsOption = options.getBoolean(POINTER_PARAM_OPTION_NAME, checkPointerParamRefsOption);
        checkStoredRefsOption = options.getBoolean(STORED_OPTION_NAME, checkStoredRefsOption);
        trustWriteMemOption = options.getBoolean(TRUST_WRITEMEM_OPTION_NAME, trustWriteMemOption);
        createComplexDataFromPointers = options.getBoolean(CREATE_COMPLEX_DATA_FROM_POINTERS_OPTION_NAME, createComplexDataFromPointers);
        maxThreadCount = options.getInt(MAX_THREAD_COUNT_OPTION_NAME, maxThreadCount);
        minStoreLoadRefAddress = options.getLong(MIN_KNOWN_REFADDRESS_OPTION_NAME, minStoreLoadRefAddress);
        minSpeculativeRefAddress = options.getLong(MIN_SPECULATIVE_REFADDRESS_OPTION_NAME, minSpeculativeRefAddress);
        maxSpeculativeRefAddress = options.getLong(MAX_SPECULATIVE_REFADDRESS_OPTION_NAME, maxSpeculativeRefAddress);
    }
};
}
