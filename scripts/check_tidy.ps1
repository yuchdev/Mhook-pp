# Tidy gate (INFORMATIONAL): run clang-tidy over tracked C/C++ product sources
# using a Ninja compile database in build-tidy/. Never modifies sources (no
# --fix).
#
# Usage:   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check_tidy.ps1
# Exit:    0  clang-tidy ran; findings are reported but do NOT fail the gate
#          1  tooling failure (configure failed, compile errors, clang-tidy crash)
#          2  a required tool (clang-tidy, Visual Studio) could not be found
#
# Why informational: story 02.0 task 03 only requires the tidy gate to run
# without a tooling error. The pre-rewrite sources produce hundreds of findings
# (about 650 in mhook.cpp alone), which the rewrite milestones (0005-0007)
# resolve as each file converts. Milestone 0008 decides when findings start
# failing the gate.
#
# Legacy files: unlike the format gate, the tidy gate does NOT exclude the
# three legacy files. They are today's only C++ sources, so excluding them
# would leave nothing to analyse, and an informational run cannot block on
# them. disasm/ is excluded here (never passed as a main file) and in
# .clang-tidy (ExcludeHeaderFilterRegex, for its headers).
#
# Compile database: the Visual Studio generator does not emit one, so this
# configures build-tidy/ with Ninja inside a VS developer environment
# (vcvars64.bat) unless cl.exe and ninja.exe are already on PATH.
#
# Tool lookup: $env:CLANG_TIDY, then clang-tidy on PATH, then the LLVM bundled
# with the latest Visual Studio (found via vswhere).
#
# Mirrors scripts/check_tidy.sh; keep the two in sync. See
# docs/dev/clang_tooling.md, "Running the gate scripts".
# Compatible with Windows PowerShell 5.1 and PowerShell 7.
$ErrorActionPreference = 'Stop'

Set-Location (git rev-parse --show-toplevel)

# --- Analysed product directories -------------------------------------------
# Later milestones append theirs here (disasm-pp/ in 0004, test dirs, ...).
$productDirs = @('mhook', 'mhook-test-app')

# --- Exclusions (the only place they live in this script) -------------------
# disasm/: vendored and frozen in its entirety; never analysed.
$excludes = @(
    ':(exclude)disasm/**'
)

$buildDir = 'build-tidy'
$report = "$buildDir/clang-tidy-report.txt"
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

function Get-VsInstallDir {
    if (-not (Test-Path $vswhere)) { return $null }
    $vs = & $vswhere -latest -products '*' -property installationPath
    if ($vs) { return $vs }
    return $null
}

function Find-ClangTidy {
    if ($env:CLANG_TIDY) { return $env:CLANG_TIDY }
    $onPath = Get-Command clang-tidy -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }
    $vs = Get-VsInstallDir
    if ($vs) {
        $candidate = Join-Path $vs 'VC\Tools\Llvm\x64\bin\clang-tidy.exe'
        if (Test-Path $candidate) { return $candidate }
    }
    return $null
}

$clangTidy = Find-ClangTidy
if (-not $clangTidy) {
    [Console]::Error.WriteLine("check_tidy: clang-tidy not found (set CLANG_TIDY, put it on PATH, " +
        "or install the VS 'C++ Clang tools for Windows' component)")
    exit 2
}

$extensions = @('.c', '.cc', '.cpp', '.cxx')
$files = @(git ls-files -- @productDirs @excludes |
    Where-Object { $extensions -contains [IO.Path]::GetExtension($_).ToLowerInvariant() })

if ($files.Count -eq 0) {
    Write-Output "check_tidy: no source files in product dirs ($($productDirs -join ' ')) - nothing to analyse."
    exit 0
}

# --- Configure the compile database ------------------------------------------
# -Wno-deprecated hides CMake's "Compatibility with CMake < 3.10" notice about
# the root cmake_minimum_required(3.4); it only affects configure output.
$cmakeArgs = @('-S', '.', '-B', $buildDir, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Debug',
    '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON', '-DCMAKE_POLICY_VERSION_MINIMUM=3.5', '-Wno-deprecated')

Write-Output "check_tidy: configuring $buildDir (Ninja compile database)..."
if ((Get-Command cl.exe -ErrorAction SilentlyContinue) -and (Get-Command ninja -ErrorAction SilentlyContinue)) {
    & cmake @cmakeArgs | Out-Null
    $configureStatus = $LASTEXITCODE
}
else {
    $vs = Get-VsInstallDir
    if (-not $vs) {
        [Console]::Error.WriteLine('check_tidy: cl.exe/ninja not on PATH and Visual Studio not found via vswhere')
        exit 2
    }
    $vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
    # A throwaway .bat avoids cmd.exe quoting problems.
    $bat = Join-Path ([IO.Path]::GetTempPath()) ("check_tidy_configure_{0}.bat" -f [Guid]::NewGuid())
    @(
        '@echo off',
        "call `"$vcvars`" >nul 2>&1 || exit /b 1",
        "cd /d `"$((Get-Location).Path)`" || exit /b 1",
        "cmake $($cmakeArgs -join ' ') >nul"
    ) | Set-Content -Encoding ascii $bat
    try {
        & cmd.exe /c $bat
        $configureStatus = $LASTEXITCODE
    }
    finally {
        Remove-Item -Force $bat -ErrorAction SilentlyContinue
    }
}
if ($configureStatus -ne 0) {
    [Console]::Error.WriteLine('check_tidy: CMake configure failed')
    exit 1
}
if (-not (Test-Path "$buildDir/compile_commands.json")) {
    [Console]::Error.WriteLine("check_tidy: $buildDir/compile_commands.json was not generated")
    exit 1
}

# --- Run clang-tidy ------------------------------------------------------------
# Header filter: our product dirs only; .clang-tidy's ExcludeHeaderFilterRegex
# additionally drops disasm/ headers.
$headerFilter = '(^|[/\\])(' + ($productDirs -join '|') + ')[/\\]'

$version = (& $clangTidy --version | Select-String -Pattern 'version' | Select-Object -First 1).Line.Trim()
Write-Output "check_tidy: $version"
Write-Output "check_tidy: analysing $($files.Count) file(s): $($files -join ' ')"

# Native stderr merged into the pipeline must not throw under 'Stop' (PS 5.1).
$ErrorActionPreference = 'Continue'
& $clangTidy -p $buildDir "--header-filter=$headerFilter" @files 2>&1 |
    ForEach-Object { "$_" } | Set-Content -Encoding utf8 $report
$tidyStatus = $LASTEXITCODE
$ErrorActionPreference = 'Stop'

$findingLines = @(Select-String -Path $report -Pattern ': (warning|error): ' | ForEach-Object { $_.Line })
Write-Output "check_tidy: $($findingLines.Count) finding(s); full output in $report"
$findingLines | ForEach-Object { $_ -replace ':\d+:\d+: .*$', '' } | Group-Object | Sort-Object Name |
    ForEach-Object { '{0,7} {1}' -f $_.Count, $_.Name }

if ($tidyStatus -ne 0) {
    [Console]::Error.WriteLine("check_tidy: clang-tidy exited with $tidyStatus (tooling failure or compile errors; see $report)")
    exit 1
}
Write-Output 'check_tidy: done (informational gate: findings do not fail the run).'
exit 0
