/**
 * Export the oracle's function reports from a Program already open in the
 * Ghidra GUI. This Ghidra-native adapter exists because a normal GUI instance
 * cannot load the standalone PyGhidra Python provider; it reads the analyzed
 * Program directly, never starts auto-analysis, and writes the same report
 * concepts and compact inventory as run_ghidra.py.
 */
// @category Analysis

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.address.AddressRangeIterator;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.pcode.PcodeOp;
import ghidra.program.model.pcode.Varnode;
import ghidra.util.task.TaskMonitor;

import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.time.Instant;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

/**
 * Ghidra script entry point for report-only exports from an open analyzed program.
 * The MCP caller supplies the output directory and optional sample settings;
 * the executable path is taken from the selected current Program.
 */
public class RunGhidraMcpReportExport extends GhidraScript {

    /** The number of reports exported when the caller omits its limit. */
    private static final int DEFAULT_SAMPLE_LIMIT = 10;

    /** The per-function timeout retained from the PyGhidra report generator. */
    private static final int DECOMPILER_TIMEOUT_SECONDS = 120;

    /** Prefix used to remove only stale reports owned by this exporter. */
    private static final String GENERATED_PREFIX = "FUN_";

    /** Checkpoint file that exposes active progress and remains as a completion record. */
    private static final String PROGRESS_FILE_NAME = "export_progress.json";

    /** Maximum time between progress-file updates while work is advancing. */
    private static final long PROGRESS_UPDATE_INTERVAL_NANOS = 5_000_000_000L;

    /**
     * Read the already analyzed current Program and write its function artifacts.
     *
     * @throws Exception when arguments, Ghidra access, decompilation, or file
     *     output fails. The current Program is never modified or re-analyzed.
     */
    @Override
    public void run() throws Exception {
        String[] arguments = getScriptArgs();
        if (arguments.length < 1) {
            println("Usage: <output-directory> [max-functions] [shuffle] [--skip-existing]");
            throw new IllegalArgumentException("Expected an output directory and optional sample settings");
        }
        if (currentProgram == null) {
            throw new IllegalStateException("No open Ghidra program is selected");
        }

        List<String> parsedArguments = new ArrayList<>();
        boolean skipExisting = false;
        for (String argument : arguments) {
            String parsed = stripSurroundingQuotes(argument);
            if ("--skip-existing".equalsIgnoreCase(parsed)) {
                skipExisting = true;
            }
            else {
                parsedArguments.add(parsed);
            }
        }
        boolean shuffle = false;
        if (parsedArguments.size() > 1 && isBoolean(parsedArguments.get(parsedArguments.size() - 1))) {
            shuffle = Boolean.parseBoolean(stripSurroundingQuotes(
                parsedArguments.remove(parsedArguments.size() - 1)));
        }
        int sampleLimit = DEFAULT_SAMPLE_LIMIT;
        if (parsedArguments.size() > 1 && isInteger(stripSurroundingQuotes(
            parsedArguments.get(parsedArguments.size() - 1)))) {
            sampleLimit = Integer.parseInt(stripSurroundingQuotes(
                parsedArguments.remove(parsedArguments.size() - 1)));
        }
        if (parsedArguments.isEmpty()) {
            throw new IllegalArgumentException("Output directory is missing");
        }
        // Joining remaining tokens permits an MCP bridge that splits unquoted script arguments
        // to still preserve an output path containing spaces.
        Path outputDirectory = Paths.get(stripSurroundingQuotes(String.join(" ", parsedArguments)))
            .toAbsolutePath().normalize();
        Path inputExecutable = hostPath(currentProgram.getExecutablePath());
        if (sampleLimit < 0) {
            throw new IllegalArgumentException("max-functions must be zero (all functions) or a positive count");
        }
        if (!Files.isRegularFile(inputExecutable)) {
            throw new IOException("Input executable does not exist: " + inputExecutable);
        }

        Files.createDirectories(outputDirectory);
        ExportProgress progress = new ExportProgress(
            outputDirectory.resolve(PROGRESS_FILE_NAME),
            currentProgram.getName(),
            inputExecutable,
            outputDirectory,
            skipExisting
        );
        long reportStarted = System.nanoTime();
        try {
            progress.setPhase("enumerating_functions");
            List<Function> functions = getLocalFunctions(progress);
            progress.setFunctionCount(functions.size());
            List<FunctionRecord> records = new ArrayList<>();
            long metadataStarted = System.nanoTime();
            monitor.initialize(functions.size());
            progress.setPhase("collecting_function_metadata");
            for (int index = 0; index < functions.size(); index++) {
                monitor.checkCancelled();
                Function function = functions.get(index);
                monitor.setProgress(index);
                monitor.setMessage("Collecting metadata for " + function.getName());
                records.add(new FunctionRecord(function));
                progress.metadataCompleted(function);
            }
            double metadataSeconds = secondsSince(metadataStarted);

            long preparationStarted = System.nanoTime();
            progress.setPhase("preparing_reports");
            List<FunctionRecord> selected = selectFunctions(records, sampleLimit, shuffle);
            progress.setReportCount(selected.size());
            Set<String> exportedAddresses = new HashSet<>();
            for (FunctionRecord record : selected) {
                exportedAddresses.add(addressText(record.function.getEntryPoint()));
            }

            DecompInterface decompiler = new DecompInterface();
            if (!decompiler.openProgram(currentProgram)) {
                throw new IllegalStateException("Ghidra decompiler could not open the current program: " + decompiler.getLastMessage());
            }
            double preparationSeconds = secondsSince(preparationStarted);
            try {
                removeStaleFunctionReports(outputDirectory, selected);
                long markdownStarted = System.nanoTime();
                progress.setPhase("generating_function_reports");
                for (FunctionRecord record : selected) {
                    monitor.checkCancelled();
                    monitor.setMessage("Writing report for " + record.function.getName());
                    Path reportPath = outputDirectory.resolve(functionReportFilename(record.function));
                    progress.reportStarted(record);
                    if (skipExisting && Files.isRegularFile(reportPath)) {
                        // A report path appears only after atomic publication, so it is safe to reuse.
                        progress.reportCompleted(record.function, true);
                        continue;
                    }
                    Path temporaryReport = reportPath.resolveSibling(reportPath.getFileName() + ".tmp");
                    Files.writeString(
                        temporaryReport,
                        renderFunctionReport(record, decompiler, exportedAddresses),
                        StandardCharsets.UTF_8
                    );
                    moveAtomically(temporaryReport, reportPath);
                    progress.reportCompleted(record.function, false);
                }
                double markdownSeconds = secondsSince(markdownStarted);
                long jsonStarted = System.nanoTime();
                progress.setPhase("writing_functions_json");
                writeFunctionInventoryJsonAtomically(
                    outputDirectory.resolve("functions.json"), inputExecutable, records
                );
                double jsonSeconds = secondsSince(jsonStarted);
                progress.setPhase("writing_summary");
                writeAtomically(
                    outputDirectory.resolve("SUMMARY.md"),
                    renderSummary(inputExecutable, records, selected, shuffle, metadataSeconds,
                        preparationSeconds, markdownSeconds, jsonSeconds, secondsSince(reportStarted),
                        progress.reportsWritten, progress.reportsSkipped)
                );
                progress.complete();
                println("Exported " + progress.reportsWritten + " function reports; skipped " +
                    progress.reportsSkipped + " existing reports out of " + selected.size() + " selected.");
                println("Automatic analysis was not started; the open Program was used as-is.");
            }
            finally {
                decompiler.closeProgram();
                decompiler.dispose();
            }
        }
        catch (Exception error) {
            progress.fail(error);
            throw error;
        }
    }

    /**
     * Detect an optional positional boolean while allowing a path to contain spaces.
     *
     * @param value Candidate script argument.
     * @return True when the value is the literal `true` or `false`, case-insensitively.
     */
    private static boolean isBoolean(String value) {
        return "true".equalsIgnoreCase(value) || "false".equalsIgnoreCase(value);
    }

    /**
     * Detect an optional non-negative or negative decimal sample-limit token.
     *
     * @param value Candidate script argument.
     * @return True when the value parses as a base-10 integer.
     */
    private static boolean isInteger(String value) {
        try {
            Integer.parseInt(value);
            return true;
        }
        catch (NumberFormatException ignored) {
            return false;
        }
    }

    /**
     * Remove one matching pair of quotes retained by some Ghidra MCP bridges.
     *
     * @param value Script argument as received from Ghidra.
     * @return Argument without a matching outer single- or double-quote pair.
     */
    private static String stripSurroundingQuotes(String value) {
        if (value.length() >= 2 &&
            ((value.startsWith("\"") && value.endsWith("\"")) ||
                (value.startsWith("'") && value.endsWith("'")))) {
            return value.substring(1, value.length() - 1);
        }
        return value;
    }

    /**
     * Write one UTF-8 artifact through a sibling temporary file before publishing it.
     *
     * @param destination Final artifact path.
     * @param content Complete artifact content.
     * @throws IOException when writing or publishing the artifact fails.
     */
    private static void writeAtomically(Path destination, String content) throws IOException {
        Path temporary = destination.resolveSibling(destination.getFileName() + ".tmp");
        Files.writeString(temporary, content, StandardCharsets.UTF_8);
        moveAtomically(temporary, destination);
    }

    /**
     * Publish a fully written sibling file, falling back when the filesystem lacks atomic moves.
     *
     * @param temporary Complete temporary path on the destination filesystem.
     * @param destination Final path to replace or create.
     * @throws IOException when neither atomic nor replacement move succeeds.
     */
    private static void moveAtomically(Path temporary, Path destination) throws IOException {
        try {
            Files.move(temporary, destination, StandardCopyOption.ATOMIC_MOVE,
                StandardCopyOption.REPLACE_EXISTING);
        }
        catch (AtomicMoveNotSupportedException unsupported) {
            // Some mounted filesystems do not support atomic replacement; retain completion-before-publish.
            Files.move(temporary, destination, StandardCopyOption.REPLACE_EXISTING);
        }
    }

    /**
     * Convert Ghidra's slash-prefixed Windows executable path to a host Path.
     *
     * @param executablePath Program executable path reported by Ghidra.
     * @return Normalized absolute path usable by the active host filesystem.
     * @throws IllegalArgumentException when the open Program has no executable path.
     */
    private static Path hostPath(String executablePath) {
        if (executablePath == null || executablePath.isBlank()) {
            throw new IllegalArgumentException("The current Ghidra program does not expose an executable path");
        }
        String normalized = executablePath;
        if (normalized.matches("^/[A-Za-z]:/.*")) {
            normalized = normalized.substring(1).replace('/', '\\');
        }
        return Paths.get(normalized).toAbsolutePath().normalize();
    }

    /**
     * Return local functions in stable ascending entry-address order.
     *
     * @return Non-external Ghidra functions, including local thunks.
     */
    private List<Function> getLocalFunctions(ExportProgress progress) throws IOException {
        List<Function> functions = new ArrayList<>();
        FunctionIterator iterator = currentProgram.getFunctionManager().getFunctions(true);
        while (iterator.hasNext()) {
            Function function = iterator.next();
            if (!function.isExternal()) {
                functions.add(function);
                progress.functionEnumerated(function);
            }
        }
        Collections.sort(functions, Comparator.comparing(function -> function.getEntryPoint()));
        return functions;
    }

    /**
     * Select a bounded sample, randomizing membership only when requested.
     *
     * @param records Complete address-ordered function inventory.
     * @param limit Maximum reports, or zero to select every function.
     * @param shuffle Whether to randomize which functions enter a limited sample.
     * @return Selected records restored to address order for stable output.
     */
    private List<FunctionRecord> selectFunctions(List<FunctionRecord> records, int limit, boolean shuffle) {
        List<FunctionRecord> selected = new ArrayList<>(records);
        if (limit > 0 && limit < selected.size()) {
            if (shuffle) {
                Collections.shuffle(selected);
            }
            selected = new ArrayList<>(selected.subList(0, limit));
        }
        Collections.sort(selected, Comparator.comparing(record -> record.function.getEntryPoint()));
        return selected;
    }

    /**
     * Remove stale files that match this exporter's address-based filename contract.
     *
     * @param outputDirectory Destination directory owned by this report run.
     * @param selected Functions whose report files will be replaced.
     * @throws IOException when directory contents cannot be enumerated or removed.
     */
    private void removeStaleFunctionReports(Path outputDirectory, List<FunctionRecord> selected) throws IOException {
        Set<String> expected = new HashSet<>();
        for (FunctionRecord record : selected) {
            expected.add(functionReportFilename(record.function));
        }
        try (java.util.stream.Stream<Path> paths = Files.list(outputDirectory)) {
            paths.filter(Files::isRegularFile).forEach(path -> {
                String name = path.getFileName().toString();
                if (name.startsWith(GENERATED_PREFIX) && name.endsWith(".md") &&
                    name.substring(GENERATED_PREFIX.length(), name.length() - 3).matches("[0-9A-F]+") &&
                    !expected.contains(name)) {
                    try {
                        Files.delete(path);
                    }
                    catch (IOException error) {
                        throw new java.io.UncheckedIOException(error);
                    }
                }
            });
        }
        catch (java.io.UncheckedIOException error) {
            throw error.getCause();
        }
    }

    /**
     * Convert an elapsed monotonic interval into fractional seconds.
     *
     * @param startedAtNanos Value previously returned by {@link System#nanoTime()}.
     * @return Non-negative elapsed time in seconds.
     */
    private static double secondsSince(long startedAtNanos) {
        return (System.nanoTime() - startedAtNanos) / 1_000_000_000.0;
    }

    /**
     * Build the stable uppercase hexadecimal identity used by report files.
     *
     * @param address Ghidra address to format.
     * @return Uppercase unpadded hexadecimal address with a `0x` prefix.
     */
    private static String addressText(Address address) {
        return "0x" + Long.toHexString(address.getOffset()).toUpperCase(Locale.ROOT);
    }

    /**
     * Build an address-based file name that remains stable across symbol renames.
     *
     * @param function Function whose entry point identifies its report.
     * @return `FUN_<ADDRESS>.md` using uppercase hexadecimal digits.
     */
    private static String functionReportFilename(Function function) {
        return "FUN_" + Long.toHexString(function.getEntryPoint().getOffset()).toUpperCase(Locale.ROOT) + ".md";
    }

    /**
     * Escape arbitrary metadata for one Markdown table cell or inline field.
     *
     * @param value Value originating in Ghidra metadata.
     * @return Text with pipes and line breaks made safe for Markdown.
     */
    private static String markdownCell(Object value) {
        return String.valueOf(value).replace("|", "\\|").replace("\r", "").replace("\n", "<br>");
    }

    /**
     * Escape a string for a JSON string value without a third-party library.
     *
     * @param value Source text to encode.
     * @return JSON-escaped content without surrounding quotes.
     */
    private static String jsonEscape(String value) {
        StringBuilder escaped = new StringBuilder();
        for (int index = 0; index < value.length(); index++) {
            char character = value.charAt(index);
            switch (character) {
                case '"': escaped.append("\\\""); break;
                case '\\': escaped.append("\\\\"); break;
                case '\b': escaped.append("\\b"); break;
                case '\f': escaped.append("\\f"); break;
                case '\n': escaped.append("\\n"); break;
                case '\r': escaped.append("\\r"); break;
                case '\t': escaped.append("\\t"); break;
                default:
                    if (character < 0x20) {
                        escaped.append(String.format(Locale.ROOT, "\\u%04X", (int) character));
                    }
                    else {
                        escaped.append(character);
                    }
            }
        }
        return escaped.toString();
    }

    /**
     * Render discontiguous body ranges in deterministic address order.
     *
     * @param function Function whose body ranges are listed.
     * @return Comma-separated `start-end` addresses, or an empty-body marker.
     */
    private static String bodyRanges(Function function) {
        List<AddressRange> ranges = new ArrayList<>();
        AddressRangeIterator iterator = function.getBody().getAddressRanges();
        while (iterator.hasNext()) {
            ranges.add(iterator.next());
        }
        Collections.sort(ranges, Comparator.comparing(AddressRange::getMinAddress));
        List<String> rendered = new ArrayList<>();
        for (AddressRange range : ranges) {
            rendered.add(addressText(range.getMinAddress()) + "-" + addressText(range.getMaxAddress()));
        }
        return rendered.isEmpty() ? "<empty body>" : String.join(", ", rendered);
    }

    /**
     * Format one p-code varnode while preserving its address-space identity.
     *
     * @param varnode Input or output varnode to display.
     * @return Register, constant, unique, or address-space representation.
     */
    private String varnodeText(Varnode varnode) {
        long offset = varnode.getAddress().getOffset();
        int size = varnode.getSize();
        if (varnode.isConstant()) {
            // The Python oracle formats signed Java offsets with a leading minus, so preserve that text contract.
            return "0x" + Long.toString(offset, 16).toUpperCase(Locale.ROOT) + ":" + size;
        }
        if (varnode.isRegister()) {
            try {
                if (currentProgram.getRegister(varnode) != null) {
                    return currentProgram.getRegister(varnode).getName();
                }
            }
            catch (Exception ignored) {
                // Partial-width aliases may lack a register name; preserve their exact storage below.
            }
        }
        if (varnode.isUnique()) {
            return "unique_" + Long.toHexString(offset).toUpperCase(Locale.ROOT) + ":" + size;
        }
        return varnode.getAddress().getAddressSpace().getName() + "[0x" +
            Long.toHexString(offset).toUpperCase(Locale.ROOT) + "]:" + size;
    }

    /**
     * Format one low-p-code operation as an assignment-like expression.
     *
     * @param operation Instruction-level operation returned by Ghidra.
     * @return Opcode and operands, with a left-hand side when the operation writes output.
     */
    private String pcodeText(PcodeOp operation) {
        List<String> inputs = new ArrayList<>();
        for (int index = 0; index < operation.getNumInputs(); index++) {
            inputs.add(varnodeText(operation.getInput(index)));
        }
        String expression = operation.getMnemonic() + "(" + String.join(", ", inputs) + ")";
        return operation.getOutput() == null ? expression :
            varnodeText(operation.getOutput()) + " = " + expression;
    }

    /**
     * Count machine instructions and successfully extracted p-code operations.
     *
     * @param function Local function whose body is measured.
     * @return Three-element array containing original-instruction, p-code,
     *     and extraction-error counts.
     */
    private int[] instructionCounts(Function function) {
        int instructionCount = 0;
        int operationCount = 0;
        int pcodeErrorCount = 0;
        InstructionIterator iterator = currentProgram.getListing().getInstructions(function.getBody(), true);
        while (iterator.hasNext()) {
            Instruction instruction = iterator.next();
            instructionCount++;
            try {
                operationCount += instruction.getPcode().length;
            }
            catch (Exception ignored) {
                // Per-instruction extraction failures remain visible in the report renderer.
                pcodeErrorCount++;
            }
        }
        return new int[] { instructionCount, operationCount, pcodeErrorCount };
    }

    /**
     * Query unique local callees/callers and retain independent failure details.
     *
     * @param function Local function whose relationships are read.
     * @return Relationship data with an empty list for successful zero results.
     */
    private RelationshipInfo relationships(Function function) {
        List<Function> callees = new ArrayList<>();
        List<Function> callers = new ArrayList<>();
        String calleeError = null;
        String callerError = null;
        try {
            for (Function related : function.getCalledFunctions(TaskMonitor.DUMMY)) {
                if (!related.isExternal()) {
                    callees.add(related);
                }
            }
            Collections.sort(callees, Comparator.comparing((Function item) -> item.getEntryPoint())
                .thenComparing((Function item) -> item.getName()));
        }
        catch (Exception error) {
            callees = null;
            calleeError = error.toString();
        }
        try {
            for (Function related : function.getCallingFunctions(TaskMonitor.DUMMY)) {
                if (!related.isExternal()) {
                    callers.add(related);
                }
            }
            Collections.sort(callers, Comparator.comparing((Function item) -> item.getEntryPoint())
                .thenComparing((Function item) -> item.getName()));
        }
        catch (Exception error) {
            callers = null;
            callerError = error.toString();
        }
        return new RelationshipInfo(callees, callers, calleeError, callerError);
    }

    /**
     * Render one function's identity and prototype information.
     *
     * @param function Function represented by this report.
     * @return Markdown section lines matching the headless oracle's fields.
     */
    private List<String> functionInformation(Function function) {
        List<String> lines = new ArrayList<>();
        lines.add("## Function information");
        lines.add("");
        lines.add("- **Entry address:** `" + addressText(function.getEntryPoint()) + "`");
        lines.add("- **Name:** `" + markdownCell(function.getName()) + "`");
        lines.add("- **Namespace:** `" + markdownCell(function.getParentNamespace()) + "`");
        lines.add("- **Signature:** `" + markdownCell(function.getSignature()) + "`");
        lines.add("- **Body ranges:** `" + bodyRanges(function) + "`");
        lines.add("- **Body address count:** `" + function.getBody().getNumAddresses() + "`");
        lines.add("- **Function kind:** `" + (function.isThunk() ? "thunk" : "ordinary") + "`");
        lines.add("- **Thunk:** `" + function.isThunk() + "`");
        lines.add("- **No return:** `" + function.hasNoReturn() + "`");
        lines.add("- **Calling convention:** `" + markdownCell(function.getCallingConventionName()) + "`");
        lines.add("");
        return lines;
    }

    /**
     * Render the count summary and address-based caller/callee links.
     *
     * @param record Function and cached call relationships.
     * @param exportedAddresses Entry addresses whose reports are included in this sample.
     * @return Markdown section lines with detail lists inside a collapsible block.
     */
    private List<String> callRelationships(FunctionRecord record, Set<String> exportedAddresses) {
        RelationshipInfo relationships = record.relationships;
        List<String> lines = new ArrayList<>();
        lines.add("## Call relationships");
        lines.add("");
        lines.add("- **Called local functions:** `" + (relationships.callees == null ? "unavailable" : relationships.callees.size()) + "`");
        lines.add("- **Calling local functions:** `" + (relationships.callers == null ? "unavailable" : relationships.callers.size()) + "`");
        lines.add("");
        lines.add("<details>");
        lines.add("<summary>Show called and calling functions</summary>");
        lines.add("");
        appendRelationshipList(lines, "### Functions called", relationships.callees,
            relationships.calleeError, exportedAddresses);
        appendRelationshipList(lines, "### Calling functions", relationships.callers,
            relationships.callerError, exportedAddresses);
        lines.add("</details>");
        lines.add("");
        return lines;
    }

    /**
     * Append one ordered relationship list with explicit sample-omission notes.
     *
     * @param lines Destination Markdown lines.
     * @param heading Section heading for callees or callers.
     * @param related Related local functions, or null when Ghidra query failed.
     * @param error Query diagnostic shown when related is null.
     * @param exportedAddresses Addresses represented by reports in this run.
     */
    private void appendRelationshipList(List<String> lines, String heading, List<Function> related,
        String error, Set<String> exportedAddresses) {
        lines.add(heading);
        lines.add("");
        if (related == null) {
            lines.add("- <call-reference query failed: " + markdownCell(error) + ">");
            lines.add("");
            return;
        }
        if (related.isEmpty()) {
            lines.add("- None");
            lines.add("");
            return;
        }
        for (Function function : related) {
            String address = addressText(function.getEntryPoint());
            String note = exportedAddresses.contains(address) ? "" : " *(report not included in this sample)*";
            lines.add("- [" + functionReportFilename(function) + "](" + functionReportFilename(function) +
                ") — `" + markdownCell(function.getName()) + "` at `" + address + "`" + note);
        }
        lines.add("");
    }

    /**
     * Render low p-code for every instruction while preserving extraction failures.
     *
     * @param function Function whose instructions are serialized.
     * @return Markdown section lines with instruction and operation counts.
     */
    private List<String> lowPcode(Function function) {
        List<Instruction> instructions = new ArrayList<>();
        InstructionIterator iterator = currentProgram.getListing().getInstructions(function.getBody(), true);
        int operationCount = 0;
        while (iterator.hasNext()) {
            instructions.add(iterator.next());
        }
        List<List<String>> renderedOperations = new ArrayList<>();
        for (Instruction instruction : instructions) {
            List<String> operations = new ArrayList<>();
            try {
                PcodeOp[] pcode = instruction.getPcode();
                if (pcode.length == 0) {
                    operations.add("<instruction has no p-code operations>");
                }
                else {
                    for (PcodeOp operation : pcode) {
                        operations.add(pcodeText(operation));
                    }
                    operationCount += operations.size();
                }
            }
            catch (Exception error) {
                operations.clear();
                operations.add("<p-code extraction failed: " + error + ">");
            }
            renderedOperations.add(operations);
        }

        List<String> lines = new ArrayList<>();
        lines.add("## Low p-code");
        lines.add("");
        lines.add("- **Original instructions:** `" + instructions.size() + "`");
        lines.add("- **P-code instructions (operations):** `" + operationCount + "`");
        lines.add("");
        lines.add("<details>");
        lines.add("<summary>Expand low p-code</summary>");
        lines.add("");
        for (int index = 0; index < instructions.size(); index++) {
            Instruction instruction = instructions.get(index);
            lines.add("### `" + addressText(instruction.getAddress()) + "` `" + instruction + "`");
            lines.add("");
            lines.add("```text");
            lines.add(String.join("\n", renderedOperations.get(index)));
            lines.add("```");
            lines.add("");
        }
        lines.add("</details>");
        lines.add("");
        return lines;
    }

    /**
     * Decompile one function, returning a visible diagnostic if Ghidra fails.
     *
     * @param decompiler Open interface associated with the current Program.
     * @param function Function to decompile.
     * @return Decompiled C or a diagnostic string embedded in its code fence.
     */
    private String decompile(DecompInterface decompiler, Function function) {
        DecompileResults result = decompiler.decompileFunction(function, DECOMPILER_TIMEOUT_SECONDS, monitor);
        if (result == null) {
            return "<decompiler returned no result: " + decompiler.getLastMessage() + ">";
        }
        if (!result.decompileCompleted()) {
            return "<decompilation failed: " + result.getErrorMessage() + ">";
        }
        return result.getDecompiledFunction() == null ?
            "<decompiler produced no C source: " + decompiler.getLastMessage() + ">" :
            result.getDecompiledFunction().getC();
    }

    /**
     * Fence arbitrary code so embedded backticks cannot terminate its block.
     *
     * @param content Code, p-code, or diagnostic text.
     * @param language Optional Markdown language hint.
     * @return Complete Markdown fenced block.
     */
    private static String codeFence(String content, String language) {
        int longest = 0;
        java.util.regex.Matcher matcher = java.util.regex.Pattern.compile("`+").matcher(content);
        while (matcher.find()) {
            longest = Math.max(longest, matcher.group().length());
        }
        String fence = "`".repeat(Math.max(3, longest + 1));
        return fence + language + "\n" + content.stripTrailing() + "\n" + fence;
    }

    /**
     * Assemble one Markdown function report from cached analyzed-program data.
     *
     * @param record Function metadata and counts collected once for all artifacts.
     * @param decompiler Decompiler for source rendering.
     * @param exportedAddresses Function entries whose Markdown reports are emitted.
     * @return Full Markdown report without memory-block listings.
     */
    private String renderFunctionReport(FunctionRecord record, DecompInterface decompiler,
        Set<String> exportedAddresses) {
        List<String> lines = new ArrayList<>();
        Function function = record.function;
        lines.add("# Function `" + markdownCell(function.getName()) + "` at `" +
            addressText(function.getEntryPoint()) + "`");
        lines.add("");
        lines.addAll(functionInformation(function));
        lines.addAll(callRelationships(record, exportedAddresses));
        lines.addAll(lowPcode(function));
        lines.add("## Decompiled C");
        lines.add("");
        lines.add(codeFence(decompile(decompiler, function), "c"));
        lines.add("");
        return String.join("\n", lines);
    }

    /**
     * Stream the complete compact function inventory to an atomically published JSON file.
     *
     * @param destination Final JSON path.
     * @param inputExecutable Executable path read from the selected Ghidra Program.
     * @param records Complete metadata inventory in address order.
     * @throws Exception when the input cannot be hashed or serialization fails.
     */
    private void writeFunctionInventoryJsonAtomically(Path destination, Path inputExecutable,
        List<FunctionRecord> records) throws Exception {
        Path temporary = destination.resolveSibling(destination.getFileName() + ".tmp");
        try (BufferedWriter json = Files.newBufferedWriter(temporary, StandardCharsets.UTF_8)) {
            json.write("{\n  \"schema_version\": 1,\n");
            json.write("  \"generated_at_utc\": \"");
            json.write(jsonEscape(Instant.now().toString()));
            json.write("\",\n  \"input\": {\n");
            json.write("    \"path\": \"");
            json.write(jsonEscape(portableInputPath(inputExecutable)));
            json.write("\",\n    \"sha256\": \"");
            json.write(sha256(inputExecutable));
            json.write("\",\n    \"format\": \"");
            json.write(jsonEscape(currentProgram.getExecutableFormat()));
            json.write("\",\n    \"language_id\": \"");
            json.write(jsonEscape(currentProgram.getLanguageID().toString()));
            json.write("\"\n  },\n  \"function_count\": ");
            json.write(Integer.toString(records.size()));
            json.write(",\n  \"functions\": [\n");
            for (int index = 0; index < records.size(); index++) {
                json.write(renderFunctionJson(records.get(index)));
                json.write(index + 1 == records.size() ? "\n" : ",\n");
            }
            json.write("  ]\n}\n");
        }
        moveAtomically(temporary, destination);
    }

    /**
     * Serialize one function's compact identity, instruction, p-code, and graph fields.
     *
     * @param record Function data collected for this export.
     * @return One indented JSON object without a trailing comma.
     */
    private String renderFunctionJson(FunctionRecord record) {
        Function function = record.function;
        StringBuilder json = new StringBuilder("    {\n");
        appendJsonString(json, "entry_address", addressText(function.getEntryPoint()), true);
        appendJsonString(json, "name", function.getName(), true);
        appendJsonString(json, "namespace", function.getParentNamespace().toString(), true);
        appendJsonString(json, "signature", function.getSignature().toString(), true);
        json.append("      \"body_ranges\": [");
        List<String> ranges = new ArrayList<>();
        AddressRangeIterator iterator = function.getBody().getAddressRanges();
        while (iterator.hasNext()) {
            AddressRange range = iterator.next();
            ranges.add("{\"start\":\"" + addressText(range.getMinAddress()) + "\",\"end\":\"" +
                addressText(range.getMaxAddress()) + "\"}");
        }
        json.append(String.join(", ", ranges)).append("],\n");
        json.append("      \"body_address_count\": ").append(function.getBody().getNumAddresses()).append(",\n");
        json.append("      \"function_kind\": \"").append(function.isThunk() ? "thunk" : "ordinary").append("\",\n");
        json.append("      \"is_thunk\": ").append(function.isThunk()).append(",\n");
        json.append("      \"no_return\": ").append(function.hasNoReturn()).append(",\n");
        appendJsonString(json, "calling_convention", function.getCallingConventionName(), true);
        json.append("      \"original_instruction_count\": ").append(record.instructionCount).append(",\n");
        json.append("      \"pcode_operation_count\": ").append(record.pcodeOperationCount).append(",\n");
        json.append("      \"pcode_extraction_error_count\": ").append(record.pcodeErrorCount).append(",\n");
        appendNullableCount(json, "called_function_count", record.relationships.callees, true);
        appendNullableCount(json, "calling_function_count", record.relationships.callers,
            record.relationships.calleeError != null || record.relationships.callerError != null);
        if (record.relationships.calleeError != null || record.relationships.callerError != null) {
            json.append("      \"call_relationship_errors\": {");
            boolean needsComma = false;
            if (record.relationships.calleeError != null) {
                json.append("\"called_functions\": \"")
                    .append(jsonEscape(record.relationships.calleeError)).append('\"');
                needsComma = true;
            }
            if (record.relationships.callerError != null) {
                if (needsComma) {
                    json.append(", ");
                }
                json.append("\"calling_functions\": \"")
                    .append(jsonEscape(record.relationships.callerError)).append('\"');
            }
            json.append("}\n");
        }
        json.append("    }");
        return json.toString();
    }

    /**
     * Append an escaped JSON string field with optional comma/newline formatting.
     *
     * @param json JSON builder receiving the field.
     * @param key Field name.
     * @param value Field value.
     * @param comma Whether the field is followed by a comma.
     */
    private static void appendJsonString(StringBuilder json, String key, String value, boolean comma) {
        json.append("      \"").append(jsonEscape(key)).append("\": \"")
            .append(jsonEscape(String.valueOf(value))).append("\"")
            .append(comma ? ",\n" : "\n");
    }

    /**
     * Append a call-count JSON field, retaining null for a failed graph query.
     *
     * @param json JSON builder receiving the count.
     * @param key Count field name.
     * @param functions Related local functions or null on query failure.
     * @param comma Whether the field is followed by a comma.
     */
    private static void appendNullableCount(StringBuilder json, String key, List<Function> functions, boolean comma) {
        json.append("      \"").append(key).append("\": ")
            .append(functions == null ? "null" : Integer.toString(functions.size()))
            .append(comma ? ",\n" : "\n");
    }

    /**
     * Hash the input executable in bounded-memory chunks for the JSON manifest.
     *
     * @param executable Existing executable supplied by the MCP caller.
     * @return Lowercase hexadecimal SHA-256 digest.
     * @throws Exception when the file cannot be read or SHA-256 is unavailable.
     */
    private static String sha256(Path executable) throws Exception {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        try (java.io.InputStream stream = Files.newInputStream(executable)) {
            byte[] buffer = new byte[1024 * 1024];
            int read;
            while ((read = stream.read(buffer)) != -1) {
                digest.update(buffer, 0, read);
            }
        }
        StringBuilder hex = new StringBuilder();
        for (byte value : digest.digest()) {
            hex.append(String.format(Locale.ROOT, "%02x", value & 0xff));
        }
        return hex.toString();
    }

    /**
     * Keep repository inputs portable while identifying external inputs by name.
     *
     * @param executable Existing executable path.
     * @return Repository-relative forward-slash path when the repository root
     *     can be found, otherwise the executable's file name.
     */
    private static String portableInputPath(Path executable) {
        Path absolute = executable.toAbsolutePath().normalize();
        for (Path parent = absolute.getParent(); parent != null; parent = parent.getParent()) {
            if (Files.exists(parent.resolve(".git"))) {
                return parent.relativize(absolute).toString().replace('\\', '/');
            }
        }
        return absolute.getFileName().toString();
    }

    /**
     * Render an index that states this export reused the open analyzed program.
     *
     * @param inputExecutable Executable path supplied by the MCP caller.
     * @param records Complete local-function inventory.
     * @param selected Functions whose Markdown reports were emitted.
     * @param shuffle Whether a limited sample was randomized.
     * @param metadataSeconds Time spent collecting all-function metadata and call graph.
     * @param preparationSeconds Time spent selecting reports and opening the decompiler.
     * @param markdownSeconds Time spent writing or reusing selected Markdown reports.
     * @param jsonSeconds Time spent rendering and writing functions.json.
     * @param reportSeconds Total time for this report-only invocation, including metadata collection.
     * @param reportsWritten Number of Markdown reports newly published during this invocation.
     * @param reportsSkipped Number of existing Markdown reports preserved during this invocation.
     * @return Summary Markdown with sample index and report-only execution details.
     */
    private String renderSummary(Path inputExecutable, List<FunctionRecord> records,
        List<FunctionRecord> selected, boolean shuffle, double metadataSeconds,
        double preparationSeconds, double markdownSeconds, double jsonSeconds, double reportSeconds,
        int reportsWritten, int reportsSkipped) {
        List<String> lines = new ArrayList<>();
        lines.add("# Ghidra Analyzer Integration Snapshot");
        lines.add("");
        lines.add("> Generated from an already analyzed open Ghidra program; this export did not run automatic analysis.");
        lines.add("");
        lines.add("## Run and input");
        lines.add("");
        lines.add("- **Generated at (UTC):** `" + Instant.now().toString() + "`");
        lines.add("- **Input executable:** `" + markdownCell(inputExecutable.toString().replace('\\', '/')) + "`");
        lines.add("- **Executable format:** `" + markdownCell(currentProgram.getExecutableFormat()) + "`");
        lines.add("- **Compiler specification:** `" + currentProgram.getCompilerSpec().getCompilerSpecID() + "`");
        lines.add("- **Program:** `" + markdownCell(currentProgram.getName()) + "`");
        lines.add("");
        lines.add("## Timing (seconds)");
        lines.add("");
        lines.add("No analysis was started. Timings below cover this script invocation and exclude the host application's existing analysis time and MCP transport. With `--skip-existing`, the Markdown pass checks existing files and renders only reports that are missing; timings from earlier invocations are not included.");
        lines.add("");
        lines.add("- **Existing analyzed program setup and automatic analysis:** `not performed by this export`");
        lines.add("- **Function metadata and call-graph collection:** `" + String.format(Locale.ROOT, "%.2f", metadataSeconds) + "`");
        lines.add("- **Sample selection and report preparation:** `" + String.format(Locale.ROOT, "%.2f", preparationSeconds) + "`");
        lines.add("- **Markdown report pass (write or skip checks):** `" + String.format(Locale.ROOT, "%.2f", markdownSeconds) + "`");
        lines.add("- **Markdown reports newly written this invocation:** `" + reportsWritten + "`");
        lines.add("- **Existing Markdown reports reused this invocation:** `" + reportsSkipped + "`");
        lines.add("- **Complete functions.json:** `" + String.format(Locale.ROOT, "%.2f", jsonSeconds) + "`");
        lines.add("- **Total report-only invocation (metadata, Markdown pass, JSON):** `" + String.format(Locale.ROOT, "%.2f", reportSeconds) + "`");
        lines.add("");
        lines.add("## Function counts");
        lines.add("");
        lines.add("- **Local functions in open program:** `" + records.size() + "`");
        lines.add("- **Reports available for selected functions:** `" + selected.size() + "`");
        lines.add("- **Sample selection:** `" + (shuffle && selected.size() < records.size() ? "random subset, displayed by entry address" : "ascending entry address") + "`");
        lines.add("- **Complete function JSON:** `functions.json`");
        lines.add("");
        lines.add("## Exported functions");
        lines.add("");
        lines.add("| Entry address | Name | Report |");
        lines.add("| --- | --- | --- |");
        for (FunctionRecord record : selected) {
            String address = addressText(record.function.getEntryPoint());
            String filename = functionReportFilename(record.function);
            lines.add("| `" + address + "` | `" + markdownCell(record.function.getName()) + "` | [" + filename + "](" + filename + ") |");
        }
        lines.add("");
        lines.add("## Complete local function inventory");
        lines.add("");
        lines.add("`functions.json` contains compact metadata for every local function, including instruction, p-code, and unique local caller/callee counts.");
        lines.add("");
        return String.join("\n", lines);
    }

    /**
     * Persist resumable export checkpoints so long report runs expose their current phase.
     * The JSON is replaced atomically; completed markdown reports are separately published
     * atomically, making file existence a reliable signal for `--skip-existing`.
     */
    private final class ExportProgress {
        /** Destination for the atomically replaced progress checkpoint. */
        private final Path file;
        /** Name of the open Program selected by the MCP caller. */
        private final String programName;
        /** Executable represented by the selected open Program. */
        private final Path executable;
        /** Directory receiving reports, inventory, summary, and this checkpoint. */
        private final Path outputDirectory;
        /** UTC time at which this export attempt began. */
        private final String startedAt = Instant.now().toString();
        /** Monotonic start time used for elapsed-duration reporting. */
        private final long startedNanos = System.nanoTime();
        /** Last monotonic checkpoint time used to bound progress-file I/O. */
        private long lastCheckpointNanos;
        /** Current phase name written into the progress JSON. */
        private String phase = "initializing";
        /** Running or completed state, changed to failed when an exception escapes. */
        private String status = "running";
        /** Current function address, or null while no individual function is active. */
        private String currentAddress;
        /** Current function name, or null while no individual function is active. */
        private String currentFunction;
        /** Last failure message, if the export did not complete. */
        private String lastError;
        /** Number of local functions discovered so far. */
        private int enumeratedFunctions;
        /** Total local functions, or -1 until enumeration finishes. */
        private int totalFunctions = -1;
        /** Number of local functions whose compact metadata has been collected. */
        private int metadataFunctionsCompleted;
        /** Number of reports selected for this run. */
        private int reportsTargeted;
        /** Number of selected reports either written or skipped. */
        private int reportsProcessed;
        /** Number of report files newly written by this attempt. */
        private int reportsWritten;
        /** Number of pre-existing report files skipped by `--skip-existing`. */
        private int reportsSkipped;
        /** Whether this run preserves reports that already exist. */
        private final boolean skipExisting;

        /**
         * Create a progress writer bound to one open program and output directory.
         *
         * @param destination JSON checkpoint path inside the report directory.
         * @param selectedProgram Name of the analyzed open Ghidra Program.
         * @param inputExecutable Executable path used to identify the Program.
         * @param reportDirectory Destination directory for every artifact.
         * @param preserveExisting True when complete report files are reused.
         */
        private ExportProgress(Path destination, String selectedProgram, Path inputExecutable,
            Path reportDirectory, boolean preserveExisting) {
            file = destination;
            programName = selectedProgram;
            executable = inputExecutable;
            outputDirectory = reportDirectory;
            skipExisting = preserveExisting;
        }

        /**
         * Begin a new phase and immediately publish that state for external monitoring.
         *
         * @param nextPhase Stable machine-readable phase identifier.
         * @throws IOException when the checkpoint cannot be written.
         */
        private void setPhase(String nextPhase) throws IOException {
            phase = nextPhase;
            currentAddress = null;
            currentFunction = null;
            checkpoint(true);
        }

        /**
         * Record a newly enumerated local function and periodically publish scan progress.
         *
         * @param function Function just added to the local inventory.
         * @throws IOException when a due checkpoint cannot be written.
         */
        private void functionEnumerated(Function function) throws IOException {
            enumeratedFunctions++;
            setCurrentFunction(function);
            checkpoint(false);
        }

        /**
         * Set the exact count once the function manager scan has finished.
         *
         * @param count Number of discovered non-external functions.
         * @throws IOException when the checkpoint cannot be written.
         */
        private void setFunctionCount(int count) throws IOException {
            totalFunctions = count;
            checkpoint(true);
        }

        /**
         * Record one completed metadata row and expose the latest active function.
         *
         * @param function Function whose graph and instruction metadata was collected.
         * @throws IOException when a due checkpoint cannot be written.
         */
        private void metadataCompleted(Function function) throws IOException {
            metadataFunctionsCompleted++;
            setCurrentFunction(function);
            checkpoint(false);
        }

        /**
         * Store the number of markdown reports selected for the run.
         *
         * @param count Number of selected local functions.
         * @throws IOException when the checkpoint cannot be written.
         */
        private void setReportCount(int count) throws IOException {
            reportsTargeted = count;
            checkpoint(true);
        }

        /**
         * Mark the function whose report is about to be written or skipped.
         *
         * @param record Function and complexity counts for the current report.
         * @throws IOException when a due checkpoint cannot be written.
         */
        private void reportStarted(FunctionRecord record) throws IOException {
            setCurrentFunction(record.function);
            // Large functions can hold the script inside decompilation beyond the normal checkpoint interval.
            boolean likelySlow = record.instructionCount >= 1000 || record.pcodeOperationCount >= 5000;
            checkpoint(reportsProcessed == 0 || likelySlow);
        }

        /**
         * Update report counters only after a report has been published or skipped.
         *
         * @param function Function whose report handling just finished.
         * @param skipped True if a completed report already existed and was preserved.
         * @throws IOException when a due checkpoint cannot be written.
         */
        private void reportCompleted(Function function, boolean skipped) throws IOException {
            reportsProcessed++;
            if (skipped) {
                reportsSkipped++;
            }
            else {
                reportsWritten++;
            }
            setCurrentFunction(function);
            checkpoint(false);
        }

        /**
         * Mark all requested artifacts complete and force the final checkpoint to disk.
         *
         * @throws IOException when the final completion checkpoint cannot be written.
         */
        private void complete() throws IOException {
            status = "completed";
            phase = "completed";
            currentAddress = null;
            currentFunction = null;
            checkpoint(true);
        }

        /**
         * Preserve the latest phase and failure reason before the script propagates an error.
         *
         * @param error Exception that terminated the export.
         */
        private void fail(Exception error) {
            status = "failed";
            lastError = error.getClass().getSimpleName() + ": " + String.valueOf(error.getMessage());
            try {
                checkpoint(true);
            }
            catch (IOException checkpointError) {
                error.addSuppressed(checkpointError);
            }
        }

        /**
         * Update current-function fields before making a checkpoint decision.
         *
         * @param function Current Ghidra function, including during a slow decompile.
         */
        private void setCurrentFunction(Function function) {
            currentAddress = addressText(function.getEntryPoint());
            currentFunction = function.getName();
        }

        /**
         * Atomically publish progress when forced or after the configured time interval.
         *
         * @param force True to publish regardless of the interval.
         * @throws IOException when JSON writing or replacement fails.
         */
        private void checkpoint(boolean force) throws IOException {
            long now = System.nanoTime();
            if (!force && lastCheckpointNanos != 0 &&
                now - lastCheckpointNanos < PROGRESS_UPDATE_INTERVAL_NANOS) {
                return;
            }
            StringBuilder json = new StringBuilder(1024);
            json.append("{\n  \"schema_version\": 1,\n");
            appendProgressJson(json, "status", status, true);
            appendProgressJson(json, "phase", phase, true);
            appendProgressJson(json, "program", programName, true);
            appendProgressJson(json, "executable", executable.toString(), true);
            appendProgressJson(json, "output_directory", outputDirectory.toString(), true);
            json.append("  \"skip_existing\": ").append(skipExisting).append(",\n");
            appendProgressJson(json, "started_at_utc", startedAt, true);
            appendProgressJson(json, "updated_at_utc", Instant.now().toString(), true);
            json.append("  \"elapsed_seconds\": ")
                .append(String.format(Locale.ROOT, "%.3f", secondsSince(startedNanos))).append(",\n");
            appendProgressCount(json, "total_functions", totalFunctions, true);
            appendProgressCount(json, "enumerated_functions", enumeratedFunctions, true);
            appendProgressCount(json, "metadata_functions_completed", metadataFunctionsCompleted, true);
            appendProgressCount(json, "reports_targeted", reportsTargeted, true);
            appendProgressCount(json, "reports_processed", reportsProcessed, true);
            appendProgressCount(json, "reports_written", reportsWritten, true);
            appendProgressCount(json, "reports_skipped_existing", reportsSkipped, true);
            appendProgressJson(json, "current_entry_address", currentAddress, true);
            appendProgressJson(json, "current_function", currentFunction, true);
            appendProgressJson(json, "last_error", lastError, false);
            json.append("}\n");
            writeAtomically(file, json.toString());
            lastCheckpointNanos = now;
        }

        /**
         * Append an optional escaped JSON string field to a progress object.
         *
         * @param json Destination builder.
         * @param key JSON field name.
         * @param value Nullable field value.
         * @param comma True when another field follows.
         */
        private void appendProgressJson(StringBuilder json, String key, String value, boolean comma) {
            json.append("  \"").append(jsonEscape(key)).append("\": ");
            if (value == null) {
                json.append("null");
            }
            else {
                json.append('\"').append(jsonEscape(value)).append('\"');
            }
            json.append(comma ? ",\n" : "\n");
        }

        /**
         * Append a numeric count, using JSON null before the total is known.
         *
         * @param json Destination builder.
         * @param key JSON field name.
         * @param value Count, or -1 when not available yet.
         * @param comma True when another field follows.
         */
        private void appendProgressCount(StringBuilder json, String key, int value, boolean comma) {
            json.append("  \"").append(jsonEscape(key)).append("\": ")
                .append(value < 0 ? "null" : Integer.toString(value))
                .append(comma ? ",\n" : "\n");
        }
    }

    /**
     * Hold one function's metadata, instruction totals, and graph results.
     * This record is shared by the JSON and Markdown writers so counts agree.
     */
    private final class FunctionRecord {
        /** Ghidra function represented by this record. */
        private final Function function;
        /** Successful unique local callee and caller sets. */
        private final RelationshipInfo relationships;
        /** Number of machine instructions in the function body. */
        private final int instructionCount;
        /** Number of successfully extracted instruction-level p-code operations. */
        private final int pcodeOperationCount;
        /** Number of instructions whose p-code extraction raised an exception. */
        private final int pcodeErrorCount;

        /**
         * Collect report and inventory data for one local function.
         *
         * @param target Function whose analyzed metadata is cached.
         */
        private FunctionRecord(Function target) {
            function = target;
            relationships = RunGhidraMcpReportExport.this.relationships(target);
            int[] counts = instructionCounts(target);
            instructionCount = counts[0];
            pcodeOperationCount = counts[1];
            pcodeErrorCount = counts[2];
        }
    }

    /**
     * Hold unique caller/callee lists plus independent query diagnostics.
     */
    private static final class RelationshipInfo {
        /** Local functions called from the owner, or null if that query failed. */
        private final List<Function> callees;
        /** Local functions that call the owner, or null if that query failed. */
        private final List<Function> callers;
        /** Error details for a failed callee query. */
        private final String calleeError;
        /** Error details for a failed caller query. */
        private final String callerError;

        /**
         * Capture both call-graph directions and their independent outcomes.
         *
         * @param callees Unique local callees or null on query failure.
         * @param callers Unique local callers or null on query failure.
         * @param calleeError Callee-query error, or null on success.
         * @param callerError Caller-query error, or null on success.
         */
        private RelationshipInfo(List<Function> callees, List<Function> callers,
            String calleeError, String callerError) {
            this.callees = callees;
            this.callers = callers;
            this.calleeError = calleeError;
            this.callerError = callerError;
        }
    }
}
