/*
 * Development utility: freeze the Java Character primitives consumed by the
 * original ditted-sequence parser into exact native lookup ranges. It examines
 * every UTF-16 char; generated data is implementation input, not oracle analyzer
 * output. Native runtime code does not invoke Java or query the oracle.
 */
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

/** Produces compact exact tables for the active reference JDK's char primitives. */
public final class CharacterDataGenerator {
    /** Numeric run: value(first+n) is base+n*step for every char in the interval. */
    private record NumericRange(int first, int last, int base, int step) {}
    /** Whitespace run including every UTF-16 char in the interval. */
    private record SpaceRange(int first, int last) {}

    /**
     * Write the C++ module after exhaustive enumeration of all UTF-16 char values.
     * @param args One native output-module path; its parent directory must exist.
     * @throws Exception For an invalid argument count or filesystem failure.
     */
    public static void main(String[] args) throws Exception {
        if (args.length != 1) throw new IllegalArgumentException("Expected one output module path");
        var numeric = new ArrayList<NumericRange>();
        var whitespace = new ArrayList<SpaceRange>();
        for (int cp = 0; cp <= 0xffff;) {
            int base = Character.getNumericValue((char) cp);
            if (base == -1) { ++cp; continue; }
            int first = cp;
            int step = cp < 0xffff ? Character.getNumericValue((char) (cp + 1)) - base : 0;
            if (step != 0 && step != 1) step = 0;
            while (cp < 0xffff && Character.getNumericValue((char) (cp + 1)) == base + (cp + 1 - first) * step) ++cp;
            numeric.add(new NumericRange(first, cp, base, step));
            ++cp;
        }
        for (int cp = 0; cp <= 0xffff; ++cp) {
            if (!Character.isWhitespace((char) cp)) continue;
            int first = cp;
            while (cp < 0xffff && Character.isWhitespace((char) (cp + 1))) ++cp;
            whitespace.add(new SpaceRange(first, cp));
        }
        var out = new StringBuilder();
        out.append("// Generated Java Character primitive data. Runtime: ").append(System.getProperty("java.runtime.version")).append("\n");
        out.append("// Module purpose: preserve all UTF-16 char numeric/whitespace results used by\n// Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java.\n");
        out.append("export module analyzers_new.CharacterData;\nimport std;\nexport namespace java::lang::detail {\n");
        out.append("/// Exact arithmetic run of Character.getNumericValue(char).\nstruct NumericRange {\n    /// First included UTF-16 value.\n    std::uint16_t first;\n    /// Last included UTF-16 value.\n    std::uint16_t last;\n    /// Numeric value at first.\n    std::int32_t base;\n    /// Per-code-unit increment, zero or one.\n    std::int32_t step;\n};\n");
        out.append("/// Exhaustive compact numeric-value runs; omitted code units return -1.\ninline constexpr std::array<NumericRange, ").append(numeric.size()).append("> numericRanges{{\n");
        for (var r : numeric) out.append("    {").append(r.first()).append(", ").append(r.last()).append(", ").append(r.base()).append(", ").append(r.step()).append("},\n");
        out.append("}};\n/// Exact inclusive Character.isWhitespace(char) interval.\nstruct SpaceRange {\n    /// First included UTF-16 value.\n    std::uint16_t first;\n    /// Last included UTF-16 value.\n    std::uint16_t last;\n};\n");
        out.append("/// Exhaustive whitespace intervals for UTF-16 char values.\ninline constexpr std::array<SpaceRange, ").append(whitespace.size()).append("> whitespaceRanges{{\n");
        for (var r : whitespace) out.append("    {").append(r.first()).append(", ").append(r.last()).append("},\n");
        out.append("}};\n}\n");
        Files.writeString(Path.of(args[0]), out);
        System.out.println("Generated " + numeric.size() + " numeric ranges and " + whitespace.size() + " whitespace ranges from 65,536 char values");
    }
}
