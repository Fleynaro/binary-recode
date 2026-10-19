/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: provide the original resource-file operations used by pattern
// discovery over an unpacked Ghidra resource corpus. Filesystem transport is a
// native platform seam; JAR resource traversal is explicitly unsupported until
// its original JarResource dependency is transferred, never treated as a file.
export module analyzers_new.ResourceFile;
import std;
import analyzers_new.InputStream;

export namespace generic::jar {
/// FileInputStream implementation preserving one-read/EOF semantics for native files.
class ResourceInputStream final : public java::io::InputStream {
    /// Owned binary file stream, closed by native lifetime.
    std::ifstream stream;
public:
    /// Open a source file stream.
    /// @param path Native source resource path; failures disclose only its leaf name.
    /// Original use: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java (FileResource.getInputStream)
    explicit ResourceInputStream(std::filesystem::path const& path) : stream(path, std::ios::binary) {
        if (!stream) throw std::runtime_error("Cannot open pattern resource: " + path.filename().string());
    }
    using java::io::InputStream::read;
    /// Read one byte-array range.
    /// @param bytes Destination. @param offset First destination byte. @param amount Maximum requested bytes.
    /// @return Actual positive count, zero for zero length, or -1 at EOF.
    /// Original use: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java (FileInputStream)
    std::int32_t read(std::span<std::int8_t> bytes, std::int32_t offset, std::int32_t amount) override {
        if (offset < 0 || amount < 0 || static_cast<std::size_t>(offset) + static_cast<std::size_t>(amount) > bytes.size())
            throw std::out_of_range("InputStream byte-array range");
        if (amount == 0) return 0;
        stream.read(reinterpret_cast<char*>(bytes.data() + offset), amount);
        auto count = stream.gcount();
        if (stream.bad()) throw std::runtime_error("Pattern resource read failed");
        return count > 0 ? static_cast<std::int32_t>(count) : -1;
    }
    /// Read one original unsigned byte. @return 0–255 or -1 at EOF.
    /// Original use: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java (FileInputStream)
    std::int32_t read() override {
        auto byte = stream.get();
        if (stream.bad()) throw std::runtime_error("Pattern resource read failed");
        return byte == std::char_traits<char>::eof() ? -1 : static_cast<unsigned char>(byte);
    }
};

/// Original ResourceFile's used unpacked-file subset; all paths remain supplied by callers.
/// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
class ResourceFile {
    /// Native path implementing FileResource for an unpacked corpus.
    std::filesystem::path path;
public:
    /// Construct an unpacked filesystem resource from the original String path.
    /// @param absolutePath Caller-supplied file path, optionally prefixed by file:.
    /// @throws std::runtime_error For JAR URLs whose resource backend is pending.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    explicit ResourceFile(std::string absolutePath) {
        if (absolutePath.starts_with("jar:file:")) throw std::runtime_error("ResourceFile JarResource dependency is pending");
        if (absolutePath.starts_with("file:")) absolutePath.erase(0, 5);
        path = std::filesystem::path(absolutePath);
    }
    /// Resolve a child resource through its original parent-file constructor.
    /// @param resourceFile Parent resource.
    /// @param childPath Relative child path.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    ResourceFile(ResourceFile const& resourceFile, std::string const& childPath) : path(resourceFile.path / childPath) {}
    /// Read absolute source path. @return Native absolute resource path.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    std::string getAbsolutePath() const { return std::filesystem::absolute(path).string(); }
    /// Read canonical source path. @return Canonical native path or filesystem error.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    std::string getCanonicalPath() const { return std::filesystem::canonical(path).string(); }
    /// Read leaf filename. @return Original resource filename.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    std::string getName() const { return path.filename().string(); }
    /// Test resource existence. @return Native filesystem existence result.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    bool exists() const { std::error_code error; return std::filesystem::exists(path, error); }
    /// Test resource directory kind. @return True for an existing directory.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    bool isDirectory() const { std::error_code error; return std::filesystem::is_directory(path, error); }
    /// Test resource file kind. @return True for an existing regular file.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    bool isFile() const { std::error_code error; return std::filesystem::is_regular_file(path, error); }
    /// Open original input bytes with caller-owned lifetime.
    /// @return Owned Java InputStream analogue; open failures throw.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    std::unique_ptr<java::io::InputStream> getInputStream() const { return std::make_unique<ResourceInputStream>(path); }
    /// Render resource path as in original diagnostics. @return Source path string.
    /// Original: Ghidra/Framework/Utility/src/main/java/generic/jar/ResourceFile.java
    std::string toString() const { return path.string(); }
};
}
