# Real analyzer algorithms require native fallout-repair and function-body commands.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET call_fixup_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        src/CallFixupAnalyzer.cppm
        src/CallFixupChangeAnalyzer.cppm
)
