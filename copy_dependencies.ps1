# Script to copy missing dependencies for portable distribution
# Run this script to gather all necessary DLLs into CD_Portable

$ErrorActionPreference = "Stop"

$searchPaths = @(
    "C:\msys64\ucrt64\bin",
    "C:\msys64\mingw64\bin",
    "C:\Program Files\GTK3-Runtime Win64\bin"
)

$destDir = "$PSScriptRoot\CD_Portable"

# Ensure destination exists
if (-not (Test-Path $destDir)) {
    Write-Host "Error: CD_Portable directory not found at $destDir" -ForegroundColor Red
    exit 1
}

# Find valid source path
$sourcePath = $null
foreach ($path in $searchPaths) {
    if ((Test-Path "$path\libgtk-3-0.dll") -and (Test-Path "$path\libglib-2.0-0.dll")) {
        $sourcePath = $path
        Write-Host "Found GTK environment at: $sourcePath" -ForegroundColor Green
        break
    }
}

if (-not $sourcePath) {
    Write-Host "Could not find a standard GTK installation (msys64 or GTK-Runtime)." -ForegroundColor Yellow
    $sourcePath = Read-Host "Please enter the full path to your GTK/MinGW bin directory"
    if (-not (Test-Path "$sourcePath\libgtk-3-0.dll")) {
        Write-Host "Invalid path. Exiting." -ForegroundColor Red
        exit 1
    }
}

# List of DLLs to copy (Recursive dependencies usually needed)
$dlls = @(
    # Core GTK/Gdk/Pango/Cairo
    "libgtk-3-0.dll", "libgdk-3-0.dll", "libpangocairo-1.0-0.dll", "libpango-1.0-0.dll",
    "libpangoft2-1.0-0.dll", "libpangowin32-1.0-0.dll", "libcairo-2.dll", "libcairo-gobject-2.dll",
    "libgobject-2.0-0.dll", "libglib-2.0-0.dll", "libgio-2.0-0.dll", "libgmodule-2.0-0.dll",
    "libgthread-2.0-0.dll", "libatk-1.0-0.dll", "libgdk_pixbuf-2.0-0.dll",
    
    # Common dependencies often missed
    "libfontconfig-1.dll", "libfreetype-6.dll", "libharfbuzz-0.dll", "libpixman-1-0.dll",
    "libpng16-16.dll", "libtiff-*.dll", "libjpeg-8.dll", "librsvg-2-2.dll", "libxml2-2.dll",
    "libepoxy-0.dll", "zlib1.dll", "liblzma-5.dll", "libzstd-1.dll", "libiconv-2.dll",
    "libintl-8.dll", "libffi-8.dll", "libbrotlicommon.dll", "libbrotlidec.dll",
    "libfribidi-0.dll", "libthai-0.dll", "libdatrie-1.dll", "libgraphite2.dll",
    "libexpat-1.dll", "libbz2-1.dll", "libpcre2-8-0.dll",
    
    # Compiler Runtime (MinGW specific)
    "libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll"
)

Write-Host "1. Copying DLL dependencies to $destDir..." -ForegroundColor Cyan

foreach ($dllPattern in $dlls) {
    # Handle wildcards like libtiff-*.dll
    $files = Get-ChildItem -Path $sourcePath -Filter $dllPattern -ErrorAction SilentlyContinue
    
    foreach ($file in $files) {
        $destFile = Join-Path $destDir $file.Name
        if (-not (Test-Path $destFile)) {
            Copy-Item $file.FullName -Destination $destFile
            Write-Host "  [DLL] Copying $($file.Name)" -ForegroundColor Gray
        }
        else {
            # Check if we should overwrite (e.g. if size differs significantly, though skipped for safety/speed usually)
            # Write-Host "  Skipping $($file.Name) (already exists)" -ForegroundColor DarkGray
        }
    }
}

# Copy Resources (share, etc, lib)
Write-Host ""
Write-Host "2. Copying GTK Resources (share, etc, lib)..." -ForegroundColor Cyan

# Define resource paths relative to the MinGW root (parent of bin)
$mingwRoot = Split-Path -Parent $sourcePath

$resourceDirs = @(
    @{ Source = "share\glib-2.0\schemas"; Dest = "share\glib-2.0\schemas" },
    @{ Source = "share\icons\Adwaita"; Dest = "share\icons\Adwaita" },
    @{ Source = "etc\gtk-3.0"; Dest = "etc\gtk-3.0" },
    @{ Source = "lib\gdk-pixbuf-2.0"; Dest = "lib\gdk-pixbuf-2.0" }
)

foreach ($res in $resourceDirs) {
    $srcFull = Join-Path $mingwRoot $res.Source
    $destFull = Join-Path $destDir $res.Dest
    
    if (Test-Path $srcFull) {
        if (-not (Test-Path $destFull)) {
            New-Item -Path $destFull -ItemType Directory -Force | Out-Null
        }
        Write-Host "  [RES] Syncing $($res.Source)..." -ForegroundColor Gray
        Copy-Item -Path "$srcFull\*" -Destination $destFull -Recurse -Force
    }
    else {
        Write-Host "  [WARN] Resource source not found: $srcFull" -ForegroundColor Yellow
    }
}

# Copy gdbus.exe/gspawn helper if present (useful for some GLib functions)
$helpers = @("gdbus.exe", "gspawn-win64-helper.exe", "gspawn-win64-helper-console.exe")
foreach ($helper in $helpers) {
    if (Test-Path "$sourcePath\$helper") {
        if (-not (Test-Path "$destDir\$helper")) {
            Copy-Item "$sourcePath\$helper" -Destination "$destDir\$helper"
            Write-Host "  Copying helper $helper" -ForegroundColor Gray
        }
    }
}

Write-Host "Dependency copy complete." -ForegroundColor Green
Write-Host "Please run '.\verify_package.ps1' to verify the package." -ForegroundColor Cyan
