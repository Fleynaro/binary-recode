add_library(recode_pcode_emulator STATIC)
target_sources(recode_pcode_emulator PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        pcode_session.cppm
        pcode_machine.cppm
        pcode_debug_session.cppm
)
add_library(ReCode::PcodeEmulator ALIAS recode_pcode_emulator)
target_link_libraries(recode_pcode_emulator PUBLIC
    ReCode::Core
    ReCode::Decompiler
    ReCode::Observability
)
target_compile_features(recode_pcode_emulator PUBLIC cxx_std_23)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()


