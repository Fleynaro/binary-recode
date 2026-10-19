// Module purpose: Preserve the independent port's dependency-contract probes while
// dispatching real PE analysis to a separate CLI translation unit. Contract modes
// remain stable and never create analyzer entities or invoke the legacy service.
#include <nlohmann/json.hpp>
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.PriorityQueue;
import analyzers_new.SourceType;
import analyzers_new.reference_types;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.Msg;
import analyzers_new.JavaHashSet;
import recode.observability.telemetry;
import std;

namespace {
using Json = nlohmann::ordered_json;
using ghidra::util::datastruct::PriorityQueue;
namespace telemetry = recode::observability::telemetry;

/// Observe a queue without consuming handles, including null payloads and empty priorities.
/// @param queue Queue whose front/back and size contracts are being inspected.
/// @return JSON containing all non-mutating Java queue observations.
Json observeQueue(const PriorityQueue<std::shared_ptr<std::string>>& queue) {
    const auto first = queue.getFirst();
    const auto last = queue.getLast();
    return Json{{"size", queue.size()}, {"empty", queue.isEmpty()},
        {"first", first && *first ? Json(**first) : Json(nullptr)},
        {"last", last && *last ? Json(**last) : Json(nullptr)},
        {"first_priority", queue.getFirstPriority() ? Json(*queue.getFirstPriority()) : Json(nullptr)},
        {"last_priority", queue.getLastPriority() ? Json(*queue.getLastPriority()) : Json(nullptr)}};
}

/// Apply interleaved priority/FIFO/LIFO operations against the actual translated queue.
/// @return Ordered observations that distinguish bucket order, null removal and counter reset.
Json queueContract() {
    PriorityQueue<std::shared_ptr<std::string>> queue;
    Json observations = Json::array();
    observations.push_back(observeQueue(queue));
    queue.add(std::make_shared<std::string>("middle"), 600);
    queue.add(std::make_shared<std::string>("early-first"), 398);
    queue.add(std::make_shared<std::string>("early-second"), 398);
    queue.add(nullptr, 700);
    queue.add(std::make_shared<std::string>("late"), 900);
    observations.push_back(observeQueue(queue));
    const auto first = queue.removeFirst();
    const auto last = queue.removeLast();
    observations.push_back(Json{{"removed_first", **first}, {"removed_last", **last}});
    observations.push_back(observeQueue(queue));
    const auto nullValue = queue.removeLast();
    observations.push_back(Json{{"removed_null", nullValue && !*nullValue}, {"size", queue.size()}});
    observations.push_back(observeQueue(queue));
    queue.clear();
    observations.push_back(observeQueue(queue));
    observations.push_back(Json{{"remove_first_empty", !queue.removeFirst()},
        {"remove_last_empty", !queue.removeLast()}});
    // Signed priorities must sort naturally; the least speculative numeric value is not necessarily positive.
    queue.add(std::make_shared<std::string>("max"), std::numeric_limits<std::int32_t>::max());
    queue.add(std::make_shared<std::string>("min"), std::numeric_limits<std::int32_t>::min());
    observations.push_back(observeQueue(queue));
    return observations;
}

/// Observe priority singleton identity, string formatting and Java int overflow.
/// @return JSON covering each original priority method and nullable-name construction.
Json priorityContract() {
    using ghidra::app::services::AnalysisPriority;
    const AnalysisPriority* const constants[] = {
        &AnalysisPriority::FORMAT_ANALYSIS, &AnalysisPriority::BLOCK_ANALYSIS,
        &AnalysisPriority::DISASSEMBLY, &AnalysisPriority::CODE_ANALYSIS,
        &AnalysisPriority::FUNCTION_ANALYSIS, &AnalysisPriority::REFERENCE_ANALYSIS,
        &AnalysisPriority::DATA_ANALYSIS, &AnalysisPriority::FUNCTION_ID_ANALYSIS,
        &AnalysisPriority::DATA_TYPE_PROPOGATION, &AnalysisPriority::LOW_PRIORITY,
        &AnalysisPriority::HIGHEST_PRIORITY};
    Json values = Json::array();
    for (const auto* value : constants) {
        values.push_back(Json{{"priority", value->priority()}, {"text", value->toString()}});
    }
    const auto alias = AnalysisPriority::BLOCK_ANALYSIS;
    const AnalysisPriority equalValue("BLOCK", 200);
    const AnalysisPriority numeric(7);
    const AnalysisPriority emptyName(std::string{}, 7);
    const AnalysisPriority maximum(std::numeric_limits<std::int32_t>::max());
    const AnalysisPriority minimum(std::numeric_limits<std::int32_t>::min());
    return Json{{"constants", values}, {"alias_identity", alias == AnalysisPriority::BLOCK_ANALYSIS},
        {"equal_value_identity", equalValue == AnalysisPriority::BLOCK_ANALYSIS},
        {"numeric", numeric.toString()}, {"numeric_before", numeric.before().toString()},
        {"numeric_after", numeric.after().toString()}, {"empty_name", emptyName.toString()},
        {"initial", AnalysisPriority::getInitial("probe").toString()},
        {"next", numeric.getNext("next").toString()}, {"next_null", numeric.getNext(std::nullopt).toString()},
        {"before_identity", AnalysisPriority::BLOCK_ANALYSIS.before() == AnalysisPriority::BLOCK_ANALYSIS.before()},
        {"overflow_after", maximum.after().priority()}, {"overflow_before", minimum.before().priority()},
        {"overflow_next", maximum.getNext("next").priority()}};
}

/// Check every source storage mapping and the full pairwise precedence matrix.
/// @return JSON preserving equal AI/ANALYSIS precedence alongside distinct identities.
Json sourceContract() {
    using ghidra::program::model::symbol::SourceType;
    Json values = Json::array();
    Json comparisons = Json::array();
    for (std::int32_t index = 0; index < 5; ++index) {
        const auto& source = SourceType::getSourceType(index);
        values.push_back(Json{{"storage", source.getStorageId()}, {"priority", source.getPriority()},
            {"display", source.getDisplayString()}});
        for (std::int32_t otherIndex = 0; otherIndex < 5; ++otherIndex) {
            const auto& other = SourceType::getSourceType(otherIndex);
            comparisons.push_back(Json{{"left", index}, {"right", otherIndex},
                {"higher", source.isHigherPriorityThan(other)}, {"higher_equal", source.isHigherOrEqualPriorityThan(other)},
                {"lower", source.isLowerPriorityThan(other)}, {"lower_equal", source.isLowerOrEqualPriorityThan(other)},
                {"identity", source == other}});
        }
    }
    Json invalid = Json::array();
    const std::int32_t invalidIds[] = {-1, 5, std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()};
    for (const auto storage : invalidIds) {
        try {
            (void)SourceType::getSourceType(storage);
            throw std::logic_error("Undefined source storage ID was accepted.");
        } catch (const std::out_of_range& error) {
            // Compare the original failure diagnostic, not the language-specific exception class name.
            invalid.push_back(Json{{"storage", storage}, {"error", error.what()}});
        }
    }
    return Json{{"values", values}, {"comparisons", comparisons}, {"invalid", invalid}};
}

/// Observe every reference singleton and the full concrete-class/storage-ID equality matrix.
/// @return Exact predicates, names, display strings, signed IDs, hashes and null comparisons.
Json referenceContract() {
    using ghidra::program::model::symbol::RefType;
    using ghidra::program::model::symbol::FlowType;
    using ghidra::program::model::symbol::DataRefType;
    const RefType* const types[] = {
        &RefType::INVALID, &RefType::FLOW, &RefType::FALL_THROUGH, &RefType::UNCONDITIONAL_JUMP,
        &RefType::CONDITIONAL_JUMP, &RefType::UNCONDITIONAL_CALL, &RefType::CONDITIONAL_CALL,
        &RefType::TERMINATOR, &RefType::COMPUTED_JUMP, &RefType::CONDITIONAL_TERMINATOR,
        &RefType::COMPUTED_CALL, &RefType::CALL_TERMINATOR, &RefType::COMPUTED_CALL_TERMINATOR,
        &RefType::CONDITIONAL_CALL_TERMINATOR, &RefType::CONDITIONAL_COMPUTED_CALL,
        &RefType::CONDITIONAL_COMPUTED_JUMP, &RefType::JUMP_TERMINATOR, &RefType::INDIRECTION,
        &RefType::CALL_OVERRIDE_UNCONDITIONAL, &RefType::JUMP_OVERRIDE_UNCONDITIONAL,
        &RefType::CALLOTHER_OVERRIDE_CALL, &RefType::CALLOTHER_OVERRIDE_JUMP,
        &RefType::THUNK, &RefType::DATA, &RefType::PARAM, &RefType::DATA_IND, &RefType::READ,
        &RefType::WRITE, &RefType::READ_WRITE, &RefType::READ_IND, &RefType::WRITE_IND,
        &RefType::READ_WRITE_IND, &RefType::EXTERNAL_REF};
    Json values = Json::array();
    Json equality = Json::array();
    for (const auto* type : types) {
        values.push_back(Json{{"name", type->getName()}, {"value", type->getValue()},
            {"hash", type->hashCode()}, {"text", type->toString()}, {"display", type->getDisplayString()},
            {"data", type->isData()}, {"read", type->isRead()}, {"write", type->isWrite()},
            {"flow", type->isFlow()}, {"indirect", type->isIndirect()}, {"fallthrough", type->isFallthrough()},
            {"has_fallthrough", type->hasFallthrough()}, {"call", type->isCall()}, {"jump", type->isJump()},
            {"unconditional", type->isUnConditional()}, {"conditional", type->isConditional()},
            {"computed", type->isComputed()}, {"terminal", type->isTerminal()}, {"override", type->isOverride()},
            {"equals_null", type->equals(nullptr)}});
        Json row = Json::array();
        for (const auto* other : types) { row.push_back(type->equals(other)); }
        equality.push_back(std::move(row));
    }
    // Equal IDs compare equal only within the same final class, while singleton predicates remain identity-based.
    const auto duplicateFallthrough = FlowType::Builder(0, "FALL_THROUGH").setHasFall().build();
    const DataRefType differentClass(0, "FALL_THROUGH", 0);
    return Json{{"values", values}, {"equality", equality},
        {"duplicate_flow_equals", duplicateFallthrough.equals(&RefType::FALL_THROUGH)},
        {"duplicate_flow_is_fallthrough", duplicateFallthrough.isFallthrough()},
        {"duplicate_flow_display", duplicateFallthrough.getDisplayString()},
        {"different_class_equals", differentClass.equals(&RefType::FALL_THROUGH)}};
}

/// Observe every trigger category and its identity matrix, including separate function event families.
/// @return Exact original display names/descriptions and declaration ordering.
Json analyzerTypeContract() {
    using ghidra::app::services::AnalyzerType;
    Json values = Json::array();
    Json equality = Json::array();
    for (const auto* type : AnalyzerType::values()) {
        values.push_back(Json{{"name", type->getName()}, {"description", type->getDescription()}, {"text", type->toString()}});
        Json row = Json::array();
        for (const auto* other : AnalyzerType::values()) { row.push_back(*type == *other); }
        equality.push_back(std::move(row));
    }
    return Json{{"values", values}, {"equality", equality}};
}

/// Records accepted progress to verify TaskMonitor's default check-before-increment behavior.
class CountingMonitor final : public ghidra::util::task::TaskMonitorAdapter {
public:
    /// Total progress accepted before cooperative cancellation.
    std::int64_t accepted = 0;
    /// Enable the actual translated adapter's cancellation behavior.
    CountingMonitor() : TaskMonitorAdapter(true) {}
    /// Record accepted units. @param amount Increment that already passed the default cancellation check.
    void incrementProgress(std::int64_t amount) override { accepted += amount; }
};

/// Keeps a caller-owned observer alive while monitor weak membership is exercised.
class ProbeListener final : public ghidra::util::task::CancelledListener {
    /// Synchronous scenario callback; all captures outlive listener notification.
    std::function<void()> callback;
public:
    /// Retain the scenario. @param callback Invoked once per actual state notification.
    explicit ProbeListener(std::function<void()> callback) : callback(std::move(callback)) {}
    /// Record the monitor's current state through the original listener contract.
    void cancelled() override { callback(); }
};

/// Observe cancellation, reset notification, DUMMY identity, and checked increment ordering.
/// @return Complete ordered scenario data compared to the locked Java source implementation.
Json monitorContract() {
    using namespace ghidra::util::task;
    using ghidra::util::exception::CancelledException;
    TaskMonitorAdapter monitor;
    Json events = Json::array();
    const auto listener = std::make_shared<ProbeListener>([&] { events.push_back(monitor.isCancelled()); });
    monitor.addCancelledListener(listener);
    monitor.addCancelledListener(listener);
    monitor.cancel();
    const auto disabledIgnored = !monitor.isCancelled();
    monitor.setCancelEnabled(true);
    monitor.cancel();
    monitor.cancel();
    bool threwDefault = false;
    try { monitor.checkCancelled(); } catch (const CancelledException& error) { threwDefault = error.isDefaultMessage(); }
    monitor.clearCancelled();
    monitor.clearCancelled();
    monitor.removeCancelledListener(listener);
    monitor.cancel();
    CountingMonitor counting;
    counting.increment();
    counting.increment(4);
    counting.cancel();
    try { counting.increment(100); } catch (const CancelledException&) {}
    const auto adapterMessage = monitor.getMessage();
    return Json{{"disabled_ignored", disabledIgnored}, {"events", events}, {"threw_default", threwDefault},
        {"cancelled_after_remove", monitor.isCancelled()}, {"adapter_progress", monitor.getProgress()},
        {"adapter_maximum", monitor.getMaximum()}, {"adapter_message", adapterMessage ? Json(*adapterMessage) : Json(nullptr)},
        {"dummy_progress", TaskMonitor::DUMMY.getProgress()}, {"dummy_cancel", TaskMonitor::DUMMY.isCancelEnabled()},
        {"dummy_null_identity", &TaskMonitor::dummyIfNull(nullptr) == &TaskMonitor::DUMMY},
        {"monitor_identity", &TaskMonitor::dummyIfNull(&monitor) == &monitor}, {"accepted", counting.accepted},
        {"null_exception_default", CancelledException(std::nullopt).isDefaultMessage()}};
}

/// Observe real message clipping and independent status without normalization or preview truncation.
/// @return Full strings and nullable status decisions from the matching Java scenario.
Json messageLogContract() {
    using ghidra::app::util::importer::MessageLog;
    MessageLog log;
    log.setStatus("keep status");
    log.appendMsg(std::nullopt);
    log.appendMsg("\t\n\xe1\x9a\x80\xe2\x80\x80\xe2\x80\xa8\xe3\x80\x80");
    log.appendMsg("\xc2\xa0");
    log.appendMsg(std::nullopt, "plain");
    log.appendMsg("owner", std::nullopt);
    log.appendMsg(7, "line");
    const auto formatted = log.toString();
    log.clear();
    const auto preservedStatus = log.getStatus();
    for (int index = 0; index < 503; ++index) log.appendMsg("m" + std::to_string(index));
    const auto clipped = log.toString();
    MessageLog copied;
    copied.copyFrom(log);
    log.clear();
    log.setStatus(std::nullopt);
    const auto nullStatus = !log.getStatus();
    log.clearStatus();
    return Json{{"formatted", formatted}, {"preserved_status", *preservedStatus}, {"clipped", clipped},
        {"copied", copied.toString()}, {"null_status", nullStatus}, {"cleared_status", *log.getStatus()},
        {"cleared_messages", log.hasMessages()}};
}

/// Verify mandatory error logging preserves attribution while redacting native exception payloads.
/// @return Zero when the captured record has the expected severity, owner, category, and safe message.
int msgTelemetryContract() {
    telemetry::DiagnosticCaptureScope capture;
    const std::runtime_error cause("sensitive_exception_payload");
    ghidra::util::Msg::error("FunctionStartAnalyzer", "Pattern load failed", cause);
    const auto& logs = capture.logs();
    if (logs.size() != 1) {
        std::cerr << "Expected one mandatory Msg error record, observed " << logs.size() << '\n';
        return 1;
    }
    const auto& record = logs.front();
    bool ownerFound = false;
    bool categoryFound = false;
    bool payloadLeaked = record.message.find(cause.what()) != std::string::npos;
    for (const auto& field : record.fields) {
        const auto* value = std::get_if<std::string>(&field.value);
        if (!value) continue;
        if (field.key == "ghidra.msg.originator") ownerFound = *value == "FunctionStartAnalyzer";
        else if (field.key == "error.category") categoryFound = *value == "native_exception";
        payloadLeaked = payloadLeaked || value->find(cause.what()) != std::string::npos;
    }
    if (record.severity != telemetry::Severity::error || record.component != "analysis" ||
        record.message != "Pattern load failed" || !ownerFound || !categoryFound || payloadLeaked) {
        std::cerr << "Msg error record violated severity, ownership, category, or redaction contract\n";
        return 1;
    }
    return 0;
}

/// Chosen hash/equality keys expose bucket/resize order independently of native allocation.
class ProbeKey final {
public:
    /// Semantic key identity.
    int id;
    /// Raw hashCode bits selected by the matching Java scenario.
    int hash;
    /// Retain explicit key properties. @param id Equality identity. @param hash Raw Java hash.
    ProbeKey(int id, int hash) : id(id), hash(hash) {}
    /// @return The scenario's raw hashCode bits.
    int hashCode() const { return hash; }
    /// Compare semantic identity. @param other Nullable candidate. @return Matching equality identity.
    bool equals(const std::shared_ptr<ProbeKey>& other) const { return other && id == other->id; }
};

/// Preserve complete source collection traversal. @param set Actual translated set. @return IDs, including null.
Json setOrder(const ghidra::util::datastruct::JavaHashSet<std::shared_ptr<ProbeKey>>& set) {
    Json values = Json::array();
    auto iterator = set.iterator();
    while (iterator.hasNext()) { auto key = iterator.next(); values.push_back(key ? Json(key->id) : Json(nullptr)); }
    return values;
}

/// Observe ordinary collision chains, resize splitting, key identity and mutable/fail-fast iteration.
/// @return Full ordered observations; unsupported tree bins are separately documented rather than called equivalent.
Json hashSetContract() {
    using namespace ghidra::util::datastruct;
    JavaHashSet<std::shared_ptr<ProbeKey>> set;
    const auto original = std::make_shared<ProbeKey>(77, 77);
    set.add(original);
    const auto duplicate = set.add(std::make_shared<ProbeKey>(77, 77));
    const auto identity = set.iterator().next() == original;
    set.clear();
    set.add(nullptr);
    for (int index = 0; index < 80; ++index) set.add(std::make_shared<ProbeKey>(index, index * 131071 ^ index << 15));
    const auto before = setOrder(set);
    auto iterator = set.iterator();
    while (iterator.hasNext()) { const auto key = iterator.next(); if (!key || key->id % 3 == 0) iterator.remove(); }
    const auto after = setOrder(set);
    auto invalidated = set.iterator();
    set.add(std::make_shared<ProbeKey>(1000, -1));
    bool failedFast = false;
    try { invalidated.next(); } catch (const std::logic_error&) { failedFast = true; }
    JavaHashSet<std::shared_ptr<ProbeKey>> collisions;
    for (int index = 0; index < 14; ++index) collisions.add(std::make_shared<ProbeKey>(index, index * 16));
    const JavaObjectHash<std::string> stringHash;
    return Json{{"duplicate_added", duplicate}, {"original_identity", identity}, {"before", before}, {"after", after},
        {"failed_fast", failedFast}, {"collision_resize", setOrder(collisions)},
        {"string_hashes", Json::array({stringHash("x86"), stringHash("\xce\xa9"), stringHash("\xf0\x9f\x9a\x80")})}};
}

} // namespace

/// Run a real configured PE analysis using only the translated analyzer modules.
/// @param argc Process token count, including the executable.
/// @param argv Process tokens; real mode accepts --input, --sla and --output.
/// @return Zero after a fully reported run, two for usage errors, one for runtime failure.
int runAnalyzerCli(int argc, char* argv[]);

/// Export actual dependency observations for the Java/native differential verifier.
/// @param argc Process token count, including the executable.
/// @param argv Tokens for --contracts-json or --msg-telemetry-contract.
/// @return Zero on a completed probe, two for bad CLI usage, or one for I/O/runtime failure.
int contractMain(int argc, char* argv[]) {
    // Keep telemetry verification outside the Java value-contract JSON schema.
    if (argc == 2 && std::string_view(argv[1]) == "--msg-telemetry-contract") {
        return msgTelemetryContract();
    }
    if (argc != 3 || std::string_view(argv[1]) != "--contracts-json") {
        std::cerr << "Invalid dependency-contract mode arguments.\n";
        return 2;
    }
    telemetry::initialize("recode-analyzers-new");
    int result = 0;
    {
        const auto operationId = telemetry::make_operation_id();
        telemetry::Span span("analyzer.contract_probe", operationId, telemetry::SpanKind::internal, "analyzer");
        try {
            const auto observations = Json{{"schema_version", 1}, {"priority", priorityContract()},
                {"queue", queueContract()}, {"source", sourceContract()}, {"reference", referenceContract()},
                {"analyzer_type", analyzerTypeContract()}, {"monitor", monitorContract()},
                {"message_log", messageLogContract()}, {"hash_set", hashSetContract()}};
            const std::filesystem::path output(argv[2]);
            if (output.has_parent_path()) { std::filesystem::create_directories(output.parent_path()); }
            std::ofstream stream(output, std::ios::binary | std::ios::trunc);
            stream.exceptions(std::ios::failbit | std::ios::badbit);
            stream << observations.dump(2) << '\n';
            stream.close();
            span.attribute("recode.port.contract_group_count", std::int64_t{8});
            span.result("completed");
            telemetry::log(telemetry::Severity::info, "analyzer", "Independent port dependency contract probe completed");
            std::cout << "Dependency contract observations exported. operation_id=" << operationId.value()
                      << " trace_id=" << span.trace_id() << '\n';
        } catch (const std::exception& error) {
            span.fail("Dependency contract probe failed");
            telemetry::log_required(telemetry::Severity::error, "analyzer", "Independent port dependency contract probe failed");
            std::cerr << error.what() << '\n';
            result = 1;
        }
    }
    telemetry::shutdown();
    return result;
}

/// Keep dependency contracts isolated from input-driven analysis dispatch.
/// @param argc Process token count, including the executable.
/// @param argv Process tokens; contract modes preserve their existing argument shapes.
/// @return Selected mode's exit code.
int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << "Usage: analyzers_new_cli --contracts-json OUTPUT.json | --msg-telemetry-contract\n"
                     "       analyzers_new_cli --input PATH --sla PATH --output DIR [--config JSON] [--max-tasks N] [--constant-threads N]\n";
        return 0;
    }
    if (argc >= 2 && (std::string_view(argv[1]) == "--contracts-json" ||
                      std::string_view(argv[1]) == "--msg-telemetry-contract")) {
        return contractMain(argc, argv);
    }
    return runAnalyzerCli(argc, argv);
}
