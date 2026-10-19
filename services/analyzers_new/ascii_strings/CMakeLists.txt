# Keep the byte-stream matcher state machine next to the local string datatype module
# that it consumes; no model or structural dependency is copied into this feature.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET ascii_string_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/../shared/semantics"
    FILES
        src/FoundString.cppm
        src/MultiByteCharMatcher.cppm
        src/NGramUtils.cppm
        src/StringAndScores.cppm
        src/StringDataTypes.cppm
        src/StringSearcher.cppm
        src/StringsAnalyzer.cppm
        ../shared/semantics/ByteStreamCharMatcher.cppm
        ../shared/semantics/MinLengthCharSequenceMatcher.cppm
        ../shared/semantics/Sequence.cppm
)
