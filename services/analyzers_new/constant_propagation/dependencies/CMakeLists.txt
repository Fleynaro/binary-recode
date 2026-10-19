# Keep the p-code engine and its evaluator contracts owned by this analyzer port.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET constant_propagation_dependency_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        src/VarnodeValue.cppm
        src/VarnodeContext.cppm
        src/ContextEvaluator.cppm
        src/ContextEvaluatorAdapter.cppm
        src/ConstantPropagationContextEvaluator.cppm
        src/SymbolicPropogator.cppm
)
