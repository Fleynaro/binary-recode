// Supplies a harmless entry point only when the materialized program has no recovered `main` definition.
#if defined(_MSC_VER) && defined(_M_X64)
#pragma comment(linker, "/alternatename:main=recode_materialized_placeholder_main")
#endif

extern "C" int recode_materialized_placeholder_main(int, char**) noexcept {
    return 0;
}
