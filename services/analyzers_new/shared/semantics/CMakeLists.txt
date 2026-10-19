# Compile-ready independent dependencies. Model-dependent semantic algorithms are
# listed in their feature CMake files and are enabled only after dependency closure.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        BigInteger.cppm
        AssertException.cppm
        IOException.cppm
        SemanticErrors.cppm
        SetFlowOverrideCmd.cppm
        CharWidth.cppm
        CharSetRecognizer.cppm
        AsciiCharSetRecognizer.cppm
        ReentrantLock.cppm
        ProgressTracker.cppm
        SystemUtilities.cppm
        GThreadPool.cppm
        QCallback.cppm
        QResult.cppm
        QItemListener.cppm
        QProgressListener.cppm
        FutureTaskMonitor.cppm
        ConcurrentQ.cppm
        ConcurrentQBuilder.cppm
        Concurrent.cppm
)
target_link_libraries(analyzers_new_shared PUBLIC OpenSSL::Crypto)
