"""Transfer the complete constant vocabulary of two simple original Ghidra event enums.

This development tool translates only their declarations/getId implementation;
it is not a Java transpiler or an analyzer runtime dependency. Unknown enum syntax
fails instead of silently omitting a constant. Each generated native type keeps
the original event ID generator, enum names, declaration order and source links.
"""
from pathlib import Path
import os
import re


def translate(source: Path, relative: str, destination: Path, namespace: str, name: str) -> None:
    """Generate one complete enum-handle module from the locked original vocabulary.

    @param source Original Ghidra source root.
    @param relative Original repository-relative Java path.
    @param destination Native class-specific module output.
    @param namespace Original package represented as a C++ namespace.
    @param name Original enum class name.
    """
    text = (source / relative).read_text(encoding="utf-8")
    body = text.split(f"public enum {name} implements EventType {{", 1)[1].split("private final int id", 1)[0]
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    constants = []
    for line in body.splitlines():
        code, _, comment = line.partition("//")
        if not code.strip():
            continue
        match = re.fullmatch(r"\s*([A-Z][A-Z0-9_]*)[,;]\s*", code)
        if match is None:
            raise ValueError(f"Untranslated event declaration in {relative}: {code}")
        constants.append((match[1], comment.strip()))
    if not constants or len(set(item[0] for item in constants)) != len(constants):
        raise ValueError(f"Invalid event vocabulary: {relative}")
    license_text = text[:text.index("package ")].rstrip()
    lines = [license_text,
        "// Module purpose: retain every original event enum constant and its per-run compact",
        "// identity. Portable event comparisons use names because Java IDs vary by run.",
        f"export module analyzers_new.model:{name};", "import std;", "export import :EventType;",
        "import :DomainObjectEventIdGenerator;", "", f"export namespace {namespace} {{",
        f"/// Immutable Java enum handles for {name}; fixed objects have process lifetime.",
        f"class {name} final : public ghidra::framework::model::EventType {{",
        "    /// Original enum identifier, retained as portable event metadata.", "    std::string_view name_;",
        "    /// Unique compact identity shared with every other registered event family.", "    std::int32_t id_;",
        "    /// Register the source enum instance. @param name Original enum identifier.", f"    /// Original: {relative}",
        f"    explicit {name}(std::string_view name) : name_(name), id_(ghidra::framework::model::DomainObjectEventIdGenerator::next()) {{}}",
        "public:"]
    for identifier, comment in constants:
        lines.extend([f"    /// {comment or 'Original ' + identifier + ' event category.'}", f"    static const {name} {identifier};"])
    lines.extend(["    /// @return Original compact per-run identity.", f"    /// Original: {relative}",
        "    std::int32_t getId() const override { return id_; }",
        "    /// @return Original enum identifier used by Enum.toString.", f"    /// Original: {relative}",
        "    std::string_view toString() const override { return name_; }",
        "    /// Retain Java enum identity after caller handles are released. @return Owning copied identity handle.", f"    /// Original: {relative}",
        f"    std::shared_ptr<const ghidra::framework::model::EventType> retain() const override {{ return std::make_shared<{name}>(*this); }}",
        "    /// Compare copied enum handles. @param other Event from this family. @return Original enum identity equality.", f"    /// Original: {relative}",
        f"    bool operator==(const {name}& other) const {{ return id_ == other.id_; }}",
        "    /// @return Every original enum instance in declaration order.", f"    /// Original: {relative}",
        f"    static std::array<const {name}*, {len(constants)}> values() {{ return {{" + ", ".join("&" + item[0] for item in constants) + "}; }", "};"])
    lines.extend(f'inline const {name} {name}::{identifier}{{"{identifier}"}};' for identifier, _ in constants)
    lines.extend(["}", ""])
    destination.write_text("\n".join(lines), encoding="utf-8")
    print(f"Transferred {name}: {len(constants)} constants")


if __name__ == "__main__":
    source = Path(os.environ["GHIDRA_SOURCE_DIR"])
    output = Path(__file__).resolve().parent.parent / "shared/model"
    translate(source, "Ghidra/Framework/Project/src/main/java/ghidra/framework/model/DomainObjectEvent.java",
              output / "DomainObjectEvent.cppm", "ghidra::framework::model", "DomainObjectEvent")
    translate(source, "Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/ProgramEvent.java",
              output / "ProgramEvent.cppm", "ghidra::program::util", "ProgramEvent")
