param(
    [string]$RootPath = "build/bin"
)

$ErrorActionPreference = "Stop"

$files = @(Get-ChildItem -LiteralPath $RootPath -Recurse -File |
    Where-Object { $_.Extension -in @(".exe", ".dll") })

if ($files.Count -eq 0) {
    throw "No PE executables or DLLs were found under '$RootPath'."
}

# These APIs are newer than the Windows 7 desktop API baseline. Calls that are
# intentionally resolved with GetProcAddress are not imports and are therefore
# not rejected by this check.
$forbiddenImports = @(
    "SetWaitableTimerEx",
    "GetSystemTimePreciseAsFileTime",
    "CreateFile2",
    "CreateFileMappingFromApp",
    "MapViewOfFileFromApp",
    "CreateFileMapping2",
    "VirtualAlloc2",
    "MapViewOfFile3",
    "UnmapViewOfFile2",
    "GetSystemCpuSetInformation",
    "SetThreadSelectedCpuSets",
    "SetThreadDescription",
    "GetThreadDescription",
    "SetProcessInformation",
    "GetDpiForWindow",
    "GetDpiForSystem",
    "GetDpiForMonitor",
    "GetSystemMetricsForDpi",
    "SetProcessDpiAwarenessContext",
    "SetProcessDpiAwareness",
    "AdjustWindowRectExForDpi",
    "GetPackageFamilyName",
    "GetPackageFullName",
    "GetPackagePath",
    "GetPackagePathByFullName",
    "GetOverlappedResultEx"
)

$violations = [System.Collections.Generic.List[string]]::new()

foreach ($file in $files) {
    $imports = & dumpbin.exe /nologo /imports $file.FullName 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "dumpbin failed for '$($file.FullName)': $imports"
    }

    $importText = $imports | Out-String
    foreach ($api in $forbiddenImports) {
        if ($importText -match "(?i)\b$([regex]::Escape($api))\b") {
            $violations.Add("$($file.FullName): $api")
        }
    }
}

if ($violations.Count -gt 0) {
    $violations | ForEach-Object { Write-Host $_ }
    throw "The Windows 7 import audit found APIs that are not available on Windows 7."
}

Write-Host "Windows 7 import audit passed for $($files.Count) PE file(s)."
