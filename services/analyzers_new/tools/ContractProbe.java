// Module purpose: Observe the original, unported Ghidra dependency classes for
// comparison with the native CLI. The probe calls actual methods and preserves
// identity, null, overflow and queue order. It contains no analyzer algorithms.
import ghidra.app.services.AnalysisPriority;
import ghidra.app.services.AnalyzerType;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.RefType;
import ghidra.util.datastruct.PriorityQueue;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.HashSet;
import ghidra.app.util.importer.MessageLog;
import ghidra.util.task.TaskMonitor;
import ghidra.util.task.TaskMonitorAdapter;
import ghidra.util.task.CancelledListener;
import ghidra.util.exception.CancelledException;

/** Calls original Java dependencies and writes portable JSON observations. */
public final class ContractProbe {
    /** Prevent construction because this probe owns no state outside main. */
    private ContractProbe() {}

    /**
     * Export reference observations without running or importing a program.
     * @param args exactly one destination JSON file.
     * @throws Exception on invalid CLI input or output I/O failure.
     */
    public static void main(String[] args) throws Exception {
        if (args.length != 1) { throw new IllegalArgumentException("Expected OUTPUT.json"); }
        Files.writeString(Path.of(args[0]), json(row("schema_version", 1,
            "priority", priorityContract(), "queue", queueContract(), "source", sourceContract(),
            "reference", referenceContract(), "analyzer_type", analyzerTypeContract(),
            "monitor", monitorContract(), "message_log", messageLogContract(), "hash_set", hashSetContract())) + "\n",
            StandardCharsets.UTF_8);
    }

    /**
     * Observe all priority methods, including identity and defined signed wrapping.
     * @return reference values corresponding exactly to the native CLI scenario.
     */
    private static Map<String, Object> priorityContract() {
        AnalysisPriority[] constants = {AnalysisPriority.FORMAT_ANALYSIS, AnalysisPriority.BLOCK_ANALYSIS,
            AnalysisPriority.DISASSEMBLY, AnalysisPriority.CODE_ANALYSIS, AnalysisPriority.FUNCTION_ANALYSIS,
            AnalysisPriority.REFERENCE_ANALYSIS, AnalysisPriority.DATA_ANALYSIS, AnalysisPriority.FUNCTION_ID_ANALYSIS,
            AnalysisPriority.DATA_TYPE_PROPOGATION, AnalysisPriority.LOW_PRIORITY, AnalysisPriority.HIGHEST_PRIORITY};
        List<Object> values = new ArrayList<>();
        for (AnalysisPriority value : constants) {
            values.add(row("priority", value.priority(), "text", value.toString()));
        }
        AnalysisPriority alias = AnalysisPriority.BLOCK_ANALYSIS;
        AnalysisPriority equalValue = new AnalysisPriority("BLOCK", 200);
        AnalysisPriority numeric = new AnalysisPriority(7);
        AnalysisPriority maximum = new AnalysisPriority(Integer.MAX_VALUE);
        AnalysisPriority minimum = new AnalysisPriority(Integer.MIN_VALUE);
        return row("constants", values, "alias_identity", alias == AnalysisPriority.BLOCK_ANALYSIS,
            "equal_value_identity", equalValue == AnalysisPriority.BLOCK_ANALYSIS,
            "numeric", numeric.toString(), "numeric_before", numeric.before().toString(),
            "numeric_after", numeric.after().toString(), "empty_name", new AnalysisPriority("", 7).toString(),
            "initial", AnalysisPriority.getInitial("probe").toString(), "next", numeric.getNext("next").toString(),
            "next_null", numeric.getNext(null).toString(),
            "before_identity", AnalysisPriority.BLOCK_ANALYSIS.before() == AnalysisPriority.BLOCK_ANALYSIS.before(),
            "overflow_after", maximum.after().priority(), "overflow_before", minimum.before().priority(),
            "overflow_next", maximum.getNext("next").priority());
    }

    /**
     * Inspect queue state without mutating it.
     * @param queue original Java queue under observation.
     * @return all Java read-only queue results, retaining null priorities and payloads.
     */
    private static Map<String, Object> observeQueue(PriorityQueue<String> queue) {
        return row("size", queue.size(), "empty", queue.isEmpty(), "first", queue.getFirst(),
            "last", queue.getLast(), "first_priority", queue.getFirstPriority(), "last_priority", queue.getLastPriority());
    }

    /**
     * Interleave equal-priority insertions, both removal ends, clear and signed extremes.
     * @return complete ordered state observations; the scenario matches native execution.
     */
    private static List<Object> queueContract() {
        PriorityQueue<String> queue = new PriorityQueue<>();
        List<Object> observations = new ArrayList<>();
        observations.add(observeQueue(queue));
        queue.add("middle", 600);
        queue.add("early-first", 398);
        queue.add("early-second", 398);
        queue.add(null, 700);
        queue.add("late", 900);
        observations.add(observeQueue(queue));
        observations.add(row("removed_first", queue.removeFirst(), "removed_last", queue.removeLast()));
        observations.add(observeQueue(queue));
        observations.add(row("removed_null", queue.removeLast() == null, "size", queue.size()));
        observations.add(observeQueue(queue));
        queue.clear();
        observations.add(observeQueue(queue));
        observations.add(row("remove_first_empty", queue.removeFirst() == null, "remove_last_empty", queue.removeLast() == null));
        queue.add("max", Integer.MAX_VALUE);
        queue.add("min", Integer.MIN_VALUE);
        observations.add(observeQueue(queue));
        return observations;
    }

    /**
     * Read every source identity, pairwise precedence relation and representative invalid ID.
     * @return reference observations with original invalid-ID diagnostic spelling.
     */
    private static Map<String, Object> sourceContract() {
        List<Object> values = new ArrayList<>();
        List<Object> comparisons = new ArrayList<>();
        for (int index = 0; index < 5; index++) {
            SourceType source = SourceType.getSourceType(index);
            values.add(row("storage", source.getStorageId(), "priority", source.getPriority(), "display", source.getDisplayString()));
            for (int otherIndex = 0; otherIndex < 5; otherIndex++) {
                SourceType other = SourceType.getSourceType(otherIndex);
                comparisons.add(row("left", index, "right", otherIndex,
                    "higher", source.isHigherPriorityThan(other), "higher_equal", source.isHigherOrEqualPriorityThan(other),
                    "lower", source.isLowerPriorityThan(other), "lower_equal", source.isLowerOrEqualPriorityThan(other),
                    "identity", source == other));
            }
        }
        List<Object> invalid = new ArrayList<>();
        for (int storage : new int[]{-1, 5, Integer.MIN_VALUE, Integer.MAX_VALUE}) {
            try {
                SourceType.getSourceType(storage);
                throw new IllegalStateException("Undefined source storage ID was accepted.");
            }
            catch (java.util.NoSuchElementException error) {
                invalid.add(row("storage", storage, "error", error.getMessage()));
            }
        }
        return row("values", values, "comparisons", comparisons, "invalid", invalid);
    }

    /**
     * Observe every original reference singleton and all pairwise equality results.
     * @return complete predicate table plus class-versus-identity edge cases.
     * @throws Exception if original protected builders cannot be reflected in the unnamed test module.
     */
    private static Map<String, Object> referenceContract() throws Exception {
        String[] names = {"INVALID", "FLOW", "FALL_THROUGH", "UNCONDITIONAL_JUMP", "CONDITIONAL_JUMP",
            "UNCONDITIONAL_CALL", "CONDITIONAL_CALL", "TERMINATOR", "COMPUTED_JUMP", "CONDITIONAL_TERMINATOR",
            "COMPUTED_CALL", "CALL_TERMINATOR", "COMPUTED_CALL_TERMINATOR", "CONDITIONAL_CALL_TERMINATOR",
            "CONDITIONAL_COMPUTED_CALL", "CONDITIONAL_COMPUTED_JUMP", "JUMP_TERMINATOR", "INDIRECTION",
            "CALL_OVERRIDE_UNCONDITIONAL", "JUMP_OVERRIDE_UNCONDITIONAL", "CALLOTHER_OVERRIDE_CALL",
            "CALLOTHER_OVERRIDE_JUMP", "THUNK", "DATA", "PARAM", "DATA_IND", "READ", "WRITE", "READ_WRITE",
            "READ_IND", "WRITE_IND", "READ_WRITE_IND", "EXTERNAL_REF"};
        List<RefType> types = new ArrayList<>();
        for (String name : names) { types.add((RefType) RefType.class.getField(name).get(null)); }
        List<Object> values = new ArrayList<>();
        List<Object> equality = new ArrayList<>();
        for (RefType type : types) {
            values.add(row("name", type.getName(), "value", type.getValue(), "hash", type.hashCode(),
                "text", type.toString(), "display", type.getDisplayString(), "data", type.isData(),
                "read", type.isRead(), "write", type.isWrite(), "flow", type.isFlow(), "indirect", type.isIndirect(),
                "fallthrough", type.isFallthrough(), "has_fallthrough", type.hasFallthrough(), "call", type.isCall(),
                "jump", type.isJump(), "unconditional", type.isUnConditional(), "conditional", type.isConditional(),
                "computed", type.isComputed(), "terminal", type.isTerminal(), "override", type.isOverride(),
                "equals_null", type.equals(null)));
            List<Object> equalRow = new ArrayList<>();
            for (RefType other : types) { equalRow.add(type.equals(other)); }
            equality.add(equalRow);
        }
        // Reflection only exposes original package-protected construction; it does not replace the implementation.
        Class<?> builderClass = Class.forName("ghidra.program.model.symbol.FlowType$Builder");
        var constructor = builderClass.getDeclaredConstructor(byte.class, String.class);
        constructor.setAccessible(true);
        Object builder = constructor.newInstance((byte) 0, "FALL_THROUGH");
        var setHasFall = builderClass.getDeclaredMethod("setHasFall");
        setHasFall.setAccessible(true);
        setHasFall.invoke(builder);
        var build = builderClass.getDeclaredMethod("build");
        build.setAccessible(true);
        RefType duplicate = (RefType) build.invoke(builder);
        var dataConstructor = Class.forName("ghidra.program.model.symbol.DataRefType")
            .getDeclaredConstructor(byte.class, String.class, int.class);
        dataConstructor.setAccessible(true);
        RefType differentClass = (RefType) dataConstructor.newInstance((byte) 0, "FALL_THROUGH", 0);
        return row("values", values, "equality", equality,
            "duplicate_flow_equals", duplicate.equals(RefType.FALL_THROUGH),
            "duplicate_flow_is_fallthrough", duplicate.isFallthrough(),
            "duplicate_flow_display", duplicate.getDisplayString(),
            "different_class_equals", differentClass.equals(RefType.FALL_THROUGH));
    }

    /**
     * Observe all six original trigger categories without conflating function event families.
     * @return exact display metadata, declaration order and complete enum identity matrix.
     */
    private static Map<String, Object> analyzerTypeContract() {
        List<Object> values = new ArrayList<>();
        List<Object> equality = new ArrayList<>();
        for (AnalyzerType type : AnalyzerType.values()) {
            values.add(row("name", type.getName(), "description", type.getDescription(), "text", type.toString()));
            List<Object> equalRow = new ArrayList<>();
            for (AnalyzerType other : AnalyzerType.values()) { equalRow.add(type == other); }
            equality.add(equalRow);
        }
        return row("values", values, "equality", equality);
    }

    /** Tracks the default increment/check ordering without replacing monitor cancellation. */
    private static final class CountingMonitor extends TaskMonitorAdapter {
        /** Number of progress units accepted through the original TaskMonitor defaults. */
        private long accepted;
        /** Enable real source cancellation for the ordering scenario. */
        CountingMonitor() { super(true); }
        /** @param amount units accepted after the default cancellation check. */
        @Override public void incrementProgress(long amount) { accepted += amount; }
    }

    /** @return complete source monitor state transitions, including the clear notification oddity. */
    private static Map<String, Object> monitorContract() throws Exception {
        TaskMonitorAdapter monitor = new TaskMonitorAdapter();
        List<Object> events = new ArrayList<>();
        CancelledListener listener = () -> events.add(monitor.isCancelled());
        monitor.addCancelledListener(listener);
        monitor.addCancelledListener(listener);
        monitor.cancel();
        boolean disabledIgnored = !monitor.isCancelled();
        monitor.setCancelEnabled(true);
        monitor.cancel();
        monitor.cancel();
        boolean threwDefault = false;
        try { monitor.checkCancelled(); }
        catch (CancelledException error) { threwDefault = error.isDefaultMessage(); }
        monitor.clearCancelled();
        monitor.clearCancelled();
        monitor.removeCancelledListener(listener);
        monitor.cancel();
        CountingMonitor counting = new CountingMonitor();
        counting.increment();
        counting.increment(4);
        counting.cancel();
        try { counting.increment(100); } catch (CancelledException expected) {}
        return row("disabled_ignored", disabledIgnored, "events", events, "threw_default", threwDefault,
            "cancelled_after_remove", monitor.isCancelled(), "adapter_progress", monitor.getProgress(),
            "adapter_maximum", monitor.getMaximum(), "adapter_message", monitor.getMessage(),
            "dummy_progress", TaskMonitor.DUMMY.getProgress(), "dummy_cancel", TaskMonitor.DUMMY.isCancelEnabled(),
            "dummy_null_identity", TaskMonitor.dummyIfNull(null) == TaskMonitor.DUMMY,
            "monitor_identity", TaskMonitor.dummyIfNull(monitor) == monitor, "accepted", counting.accepted,
            "null_exception_default", new CancelledException(null).isDefaultMessage());
    }

    /** @return exact clipping, blank filtering, origin formatting and independent status behavior. */
    private static Map<String, Object> messageLogContract() {
        MessageLog log = new MessageLog();
        log.setStatus("keep status");
        log.appendMsg((String) null);
        log.appendMsg("\t\n\u1680\u2000\u2028\u3000");
        log.appendMsg("\u00a0");
        log.appendMsg((String) null, "plain");
        log.appendMsg("owner", null);
        log.appendMsg(7, "line");
        String formatted = log.toString();
        log.clear();
        String preservedStatus = log.getStatus();
        for (int index = 0; index < 503; index++) log.appendMsg("m" + index);
        String clipped = log.toString();
        MessageLog copied = new MessageLog();
        copied.copyFrom(log);
        log.clear();
        log.setStatus(null);
        boolean nullStatus = log.getStatus() == null;
        log.clearStatus();
        return row("formatted", formatted, "preserved_status", preservedStatus, "clipped", clipped,
            "copied", copied.toString(), "null_status", nullStatus, "cleared_status", log.getStatus(),
            "cleared_messages", log.hasMessages());
    }

    /** Explicit hash/equality keys distinguish Java bucket order from native container order. */
    private static final class ProbeKey {
        /** Semantic identity used by equals. */ private final int id;
        /** Chosen raw hash, permitting controlled collisions. */ private final int hash;
        /** @param id equality identity. @param hash raw hashCode bits. */
        ProbeKey(int id, int hash) { this.id = id; this.hash = hash; }
        /** @return chosen raw Java hash. */ @Override public int hashCode() { return hash; }
        /** @param other nullable candidate. @return semantic identity equality. */
        @Override public boolean equals(Object other) { return other instanceof ProbeKey key && id == key.id; }
    }

    /** @param set actual Java set. @return source iteration order, retaining the null key. */
    private static List<Object> setOrder(HashSet<ProbeKey> set) {
        List<Object> values = new ArrayList<>();
        for (ProbeKey key : set) values.add(key == null ? null : key.id);
        return values;
    }

    /** @return ordinary-chain resizing, duplicate identity, mutable iteration and fail-fast observations. */
    private static Map<String, Object> hashSetContract() {
        HashSet<ProbeKey> set = new HashSet<>();
        ProbeKey original = new ProbeKey(77, 77);
        set.add(original);
        boolean duplicate = set.add(new ProbeKey(77, 77));
        boolean identity = set.iterator().next() == original;
        set.clear();
        set.add(null);
        for (int index = 0; index < 80; index++) set.add(new ProbeKey(index, index * 131071 ^ index << 15));
        List<Object> before = setOrder(set);
        var iterator = set.iterator();
        while (iterator.hasNext()) { ProbeKey key = iterator.next(); if (key == null || key.id % 3 == 0) iterator.remove(); }
        List<Object> after = setOrder(set);
        var invalidated = set.iterator();
        set.add(new ProbeKey(1000, -1));
        boolean failedFast = false;
        try { invalidated.next(); } catch (java.util.ConcurrentModificationException expected) { failedFast = true; }
        HashSet<ProbeKey> collisions = new HashSet<>();
        for (int index = 0; index < 14; index++) collisions.add(new ProbeKey(index, index * 16));
        return row("duplicate_added", duplicate, "original_identity", identity, "before", before, "after", after,
            "failed_fast", failedFast, "collision_resize", setOrder(collisions),
            "string_hashes", List.of("x86".hashCode(), "\u03a9".hashCode(), "\ud83d\ude80".hashCode()));
    }

    /**
     * Create JSON objects that can contain null values, unlike Map.of.
     * @param pairs alternating string keys and arbitrary JSON-compatible values.
     * @return insertion-ordered object, preserving the scenario's readable field order.
     */
    private static Map<String, Object> row(Object... pairs) {
        Map<String, Object> result = new LinkedHashMap<>();
        for (int index = 0; index < pairs.length; index += 2) {
            result.put((String) pairs[index], pairs[index + 1]);
        }
        return result;
    }

    /**
     * Serialize the bounded probe vocabulary without a third-party Java dependency.
     * @param value null, scalar, list or string-keyed map.
     * @return valid JSON with escaped control characters.
     * @throws IllegalArgumentException for a value outside the probe vocabulary.
     */
    private static String json(Object value) {
        if (value == null) { return "null"; }
        if (value instanceof Number || value instanceof Boolean) { return value.toString(); }
        if (value instanceof String text) {
            StringBuilder result = new StringBuilder("\"");
            for (char character : text.toCharArray()) {
                if (character == '\\' || character == '"') { result.append('\\').append(character); }
                else if (character < 32) { result.append(String.format("\\u%04x", (int) character)); }
                else { result.append(character); }
            }
            return result.append('"').toString();
        }
        if (value instanceof List<?> list) {
            return "[" + String.join(",", list.stream().map(ContractProbe::json).toList()) + "]";
        }
        if (value instanceof Map<?, ?> map) {
            List<String> entries = new ArrayList<>();
            for (var entry : map.entrySet()) {
                entries.add(json(entry.getKey()) + ":" + json(entry.getValue()));
            }
            return "{" + String.join(",", entries) + "}";
        }
        throw new IllegalArgumentException("Unsupported JSON probe value: " + value.getClass());
    }
}
