# Source-backed headless scheduling; command/runtime modules must be registered by the parent first.
target_sources(analyzers_new_shared PUBLIC FILE_SET analysis_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES AnalysisScheduler.cppm AutoAnalysisManager.cppm)
