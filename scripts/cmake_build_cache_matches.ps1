# This helper is called by build.bat before CMake configuration to decide whether its existing
# Ninja graph can be reused. It checks only wrapper-owned cache settings; Ninja still tracks source
# and CMake inputs and regenerates the graph when those change. Exit 0 means reuse; any mismatch
# requests a normal CMake configure. Keep these properties synchronized with build.bat's -D options.
$cacheFile = Join-Path $env:BUILD_DIR 'CMakeCache.txt'
$buildGraph = Join-Path $env:BUILD_DIR 'build.ninja'
if (-not (Test-Path -LiteralPath $cacheFile) -or -not (Test-Path -LiteralPath $buildGraph)) {
    exit 1
}

$cache = @{}
Get-Content -LiteralPath $cacheFile | ForEach-Object {
    if ($_ -match '^([^:]+):[^=]*=(.*)$') {
        $cache[$matches[1]] = $matches[2]
    }
}

$sourceDirectory = [IO.Path]::GetFullPath($env:SCRIPT_DIR).Replace('\', '/').TrimEnd('/')
$vcpkgToolchain = [IO.Path]::GetFullPath((Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake')).Replace('\', '/')
$expected = [ordered]@{
    CMAKE_HOME_DIRECTORY = $sourceDirectory
    CMAKE_GENERATOR = 'Ninja'
    CMAKE_TOOLCHAIN_FILE = $vcpkgToolchain
    VCPKG_TARGET_TRIPLET = 'x64-windows'
    CMAKE_BUILD_TYPE = $env:BUILD_CONFIG
    BUILD_TESTING = $env:RUN_TESTS
    RECODE_ENABLE_VTUNE_PROFILING = $env:PROFILE_CMAKE_OPTION
}

if ($env:RUN_TESTS -eq '1') {
    $expected['RECODE_TEST_SNAPSHOT_MODE'] = $env:SNAPSHOT_MODE
}

# Profile mode and filters affect the generated profile target only when profiling is enabled.
if ($env:PROFILE_CMAKE_OPTION -eq 'ON') {
    $expected['RECODE_VTUNE_PROFILE_MODE'] = $env:MODE
    $expected['RECODE_VTUNE_TEST_FILTER'] = $env:TEST_FILTER
    $expected['RECODE_VTUNE_GTEST_FILTER'] = $env:GTEST_FILTER
}

foreach ($key in $expected.Keys) {
    $actual = [string]$cache[$key]
    $wanted = [string]$expected[$key]
    # CMake may normalize path separators, and Windows treats path casing as insignificant.
    if ($key -in @('CMAKE_HOME_DIRECTORY', 'CMAKE_TOOLCHAIN_FILE')) {
        $actual = [IO.Path]::GetFullPath($actual).Replace('\', '/').TrimEnd('/')
        $wanted = $wanted.TrimEnd('/')
        if (-not [string]::Equals($actual, $wanted, [StringComparison]::OrdinalIgnoreCase)) {
            exit 1
        }
    } elseif ($actual -cne $wanted) {
        exit 1
    }
}

exit 0
