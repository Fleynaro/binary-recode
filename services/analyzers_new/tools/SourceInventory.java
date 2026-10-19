/*
 * Module purpose: Inventory the real Java syntax trees used by the independent
 * C++ analyzer port. javac parses without resolving Ghidra dependencies, so
 * constructors, overloads, nested classes and anonymous callbacks are recorded
 * without relying on regular expressions or requiring a Ghidra build. This is
 * development tooling only; the native analysis runtime does not execute Java.
 */
import com.sun.source.tree.ClassTree;
import com.sun.source.tree.CompilationUnitTree;
import com.sun.source.tree.ImportTree;
import com.sun.source.tree.MethodTree;
import com.sun.source.util.JavacTask;
import com.sun.source.util.TreePathScanner;
import com.sun.source.util.Trees;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.MessageDigest;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.HexFormat;
import java.util.List;
import javax.tools.DiagnosticCollector;
import javax.tools.JavaFileObject;
import javax.tools.ToolProvider;

/** Owns source hashing and AST extraction; it never modifies the source checkout. */
public final class SourceInventory {
    /** Prevent construction because the tool owns no persistent or shared state. */
    private SourceInventory() {}

    /**
     * Record source files listed in a repository-relative UTF-8 manifest.
     * @param args source root, source-list file and output JSON, in that order.
     * @throws Exception if parsing, hashing or writing fails; no success file is emitted.
     */
    public static void main(String[] args) throws Exception {
        if (args.length != 3) {
            throw new IllegalArgumentException("Usage: java SourceInventory.java SOURCE_ROOT SOURCE_LIST OUTPUT_JSON");
        }
        Path root = Path.of(args[0]).toRealPath();
        List<String> records = new ArrayList<>();
        for (String line : Files.readAllLines(Path.of(args[1]), StandardCharsets.UTF_8)) {
            String relative = line.strip();
            if (relative.isEmpty() || relative.startsWith("#")) {
                continue;
            }
            Path source = root.resolve(relative).normalize();
            if (!source.startsWith(root)) {
                throw new IllegalArgumentException("Source path escapes the reference root: " + relative);
            }
            records.add(inspect(source, relative));
        }
        Path output = Path.of(args[2]);
        if (output.toAbsolutePath().getParent() != null) {
            Files.createDirectories(output.toAbsolutePath().getParent());
        }
        String json = "{\n  \"schema_version\": 1,\n  \"source_revision\": " + quote(revision(root)) +
            ",\n  \"files\": [\n" + String.join(",\n", records) + "\n  ]\n}\n";
        Files.writeString(output, json, StandardCharsets.UTF_8);
        System.out.println("Inventoried " + records.size() + " source files into " + output.getFileName());
    }

    /**
     * Parse one file without attribution, retaining method bodies' exact line-normalized hashes.
     * @param source resolved source file, read only.
     * @param relative portable Ghidra-root-relative identity, retained in JSON.
     * @return JSON containing file hash, package, imports and all declared methods.
     * @throws Exception on missing compiler, malformed Java, unreadable source or hashing failure.
     */
    private static String inspect(Path source, String relative) throws Exception {
        String text = Files.readString(source, StandardCharsets.UTF_8).replace("\r\n", "\n");
        var compiler = ToolProvider.getSystemJavaCompiler();
        if (compiler == null) {
            throw new IllegalStateException("A JDK with javac is required for syntax-tree inventory.");
        }
        var diagnostics = new DiagnosticCollector<JavaFileObject>();
        try (var manager = compiler.getStandardFileManager(diagnostics, null, StandardCharsets.UTF_8)) {
            var inputs = manager.getJavaFileObjects(source);
            var task = (JavacTask) compiler.getTask(null, manager, diagnostics,
                List.of("-proc:none", "--enable-preview", "--source", Integer.toString(Runtime.version().feature())),
                null, inputs);
            var parsed = task.parse().iterator().next();
            for (var diagnostic : diagnostics.getDiagnostics()) {
                if (diagnostic.getKind() == javax.tools.Diagnostic.Kind.ERROR) {
                    throw new IOException(relative + ": " + diagnostic.getMessage(null));
                }
            }
            var scanner = new MethodScanner(Trees.instance(task), parsed, text);
            scanner.scan(parsed, null);
            List<String> imports = new ArrayList<>();
            for (ImportTree imported : parsed.getImports()) {
                imports.add(quote(imported.getQualifiedIdentifier().toString()));
            }
            return "    {\"path\": " + quote(relative) + ", \"sha256_lf\": " + quote(hash(text)) +
                ", \"package\": " + quote(parsed.getPackageName().toString()) +
                ", \"imports\": [" + String.join(", ", imports) + "],\n      \"methods\": [\n" +
                String.join(",\n", scanner.methods) + "\n      ]}";
        }
    }

    /**
     * Resolve the immutable reference revision without writing to its checkout.
     * @param root source tree whose Git identity is required.
     * @return full Git commit ID; dirty source contents remain covered by per-file hashes.
     * @throws Exception if Git cannot identify the checkout within the bounded wait.
     */
    private static String revision(Path root) throws Exception {
        Process process = new ProcessBuilder("git", "-C", root.toString(), "rev-parse", "HEAD").start();
        if (!process.waitFor(10, java.util.concurrent.TimeUnit.SECONDS)) {
            process.destroyForcibly();
            throw new IOException("Timed out reading the Ghidra source revision.");
        }
        if (process.exitValue() != 0) {
            throw new IOException("Could not read the Ghidra source revision.");
        }
        return new String(process.getInputStream().readAllBytes(), StandardCharsets.UTF_8).strip();
    }

    /**
     * Hash text after the caller has normalized only CRLF line endings.
     * @param text source or complete method declaration and body.
     * @return lowercase SHA-256, independent of the machine's file newline convention.
     */
    private static String hash(String text) {
        try {
            return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256")
                .digest(text.getBytes(StandardCharsets.UTF_8)));
        }
        catch (java.security.NoSuchAlgorithmException error) {
            throw new IllegalStateException("The JDK does not supply SHA-256.", error);
        }
    }

    /**
     * Escape every JSON control character rather than depending on external JSON libraries.
     * @param value arbitrary Java source text or metadata.
     * @return one quoted JSON string, with no unescaped control characters.
     */
    private static String quote(String value) {
        StringBuilder result = new StringBuilder("\"");
        for (int index = 0; index < value.length(); index++) {
            char character = value.charAt(index);
            switch (character) {
                case '"' -> result.append("\\\"");
                case '\\' -> result.append("\\\\");
                case '\n' -> result.append("\\n");
                case '\r' -> result.append("\\r");
                case '\t' -> result.append("\\t");
                default -> {
                    if (character < 32) {
                        result.append(String.format("\\u%04x", (int) character));
                    }
                    else {
                        result.append(character);
                    }
                }
            }
        }
        return result.append('"').toString();
    }

    /** Traverses lexical class scopes so overloaded and nested methods remain distinguishable. */
    private static final class MethodScanner extends TreePathScanner<Void, Void> {
        /** Compiler-owned source-position service, valid throughout the current parse task. */
        private final Trees trees;
        /** Compilation unit against which all recorded source offsets are interpreted. */
        private final CompilationUnitTree unit;
        /** Exact LF-normalized source used to hash complete declarations and method bodies. */
        private final String text;
        /** Lexical class names, including stable source-line identifiers for anonymous classes. */
        private final ArrayDeque<String> owners = new ArrayDeque<>();
        /** Complete JSON records in declaration order, including abstract methods and constructors. */
        private final List<String> methods = new ArrayList<>();

        /**
         * Bind the visitor to one compiler parse task and its immutable text.
         * @param trees source positions from the active JavacTask.
         * @param unit parsed source unit.
         * @param text LF-normalized source corresponding to the compiler's raw offsets.
         */
        private MethodScanner(Trees trees, CompilationUnitTree unit, String text) {
            this.trees = trees;
            this.unit = unit;
            // javac reads original newlines. Offset extraction below explicitly normalizes substrings.
            try {
                this.text = unit.getSourceFile().getCharContent(true).toString();
            }
            catch (IOException error) {
                throw new IllegalStateException("Could not reread compiler source.", error);
            }
            if (!this.text.replace("\r\n", "\n").equals(text)) {
                throw new IllegalStateException("Source changed while being inventoried.");
            }
        }

        /**
         * Push a lexical owner while visiting every nested declaration.
         * @param node named or anonymous class/interface/enum/record.
         * @param unused no traversal state is needed outside the owner stack.
         * @return null, as this traversal accumulates records rather than synthesizing trees.
         */
        @Override public Void visitClass(ClassTree node, Void unused) {
            String name = node.getSimpleName().toString();
            long start = trees.getSourcePositions().getStartPosition(unit, node);
            owners.addLast(name.isEmpty() ? "<anonymous@" + unit.getLineMap().getLineNumber(start) + ">" : name);
            super.visitClass(node, unused);
            owners.removeLast();
            return null;
        }

        /**
         * Record the full method signature and span before visiting local/nested declarations.
         * @param node constructor, concrete method or abstract/interface declaration.
         * @param unused unused visitor payload.
         * @return null; records are appended in source order.
         */
        @Override public Void visitMethod(MethodTree node, Void unused) {
            long start = trees.getSourcePositions().getStartPosition(unit, node);
            long end = trees.getSourcePositions().getEndPosition(unit, node);
            if (start < 0 || end < start) {
                throw new IllegalStateException("javac returned an invalid method source span.");
            }
            List<String> parameters = new ArrayList<>();
            for (var parameter : node.getParameters()) {
                parameters.add(parameter.toString());
            }
            String signature = (node.getReturnType() == null ? "" : node.getReturnType() + " ") +
                node.getName() + "(" + String.join(", ", parameters) + ")";
            String source = text.substring(Math.toIntExact(start), Math.toIntExact(end)).replace("\r\n", "\n");
            methods.add("        {\"owner\": " + quote(String.join(".", owners)) +
                ", \"signature\": " + quote(signature) + ", \"line\": " + unit.getLineMap().getLineNumber(start) +
                ", \"end_line\": " + unit.getLineMap().getLineNumber(end - 1) +
                ", \"sha256_lf\": " + quote(hash(source)) + ", \"has_body\": " + (node.getBody() != null) + "}");
            return super.visitMethod(node, unused);
        }
    }
}
