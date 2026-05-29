# Script complet pour copier TOUTES les dépendances manquantes
# Exécute une vérification exhaustive et copie automatiquement

$ErrorActionPreference = "Continue"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Vérification et Copie des DLLs Manquantes" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$mingwBin = "C:\msys64\mingw64\bin"
$targetDir = ".\CD_Portable"

# Liste EXHAUSTIVE de toutes les DLLs possibles
$allPossibleDlls = @(
    # GTK Core
    "libgtk-3-0.dll", "libgdk-3-0.dll",
    
    # GLib family
    "libglib-2.0-0.dll", "libgobject-2.0-0.dll", "libgio-2.0-0.dll",
    "libgmodule-2.0-0.dll", "libgthread-2.0-0.dll",
    
    # Cairo
    "libcairo-2.dll", "libcairo-gobject-2.dll",
    
    # Pango
    "libpango-1.0-0.dll", "libpangocairo-1.0-0.dll",
    "libpangowin32-1.0-0.dll", "libpangoft2-1.0-0.dll",
    
    # Pixbuf
    "libgdk_pixbuf-2.0-0.dll",
    
    # ATK
    "libatk-1.0-0.dll",
    
    # HarfBuzz et FreeType
    "libharfbuzz-0.dll", "libfreetype-6.dll",
    
    # Epoxy (OpenGL)
    "libepoxy-0.dll",
    
    # Bases
    "libffi-8.dll", "libintl-8.dll", "libiconv-2.dll",
    "libpcre2-8-0.dll", "zlib1.dll",
    
    # Images - PNG
    "libpng16-16.dll", "libpng16.dll", "libpng.dll",
    
    # Images - JPEG (TOUTES LES VARIANTES!)
    "libjpeg-8.dll", "libjpeg-9.dll", "libjpeg-62.dll",
    "libjpeg.dll", "libturbojpeg.dll",
    
    # Images - TIFF
    "libtiff-6.dll", "libtiff-5.dll", "libtiff.dll", "libtiffxx-6.dll",
    "libjbig-0.dll", "libLerc.dll", "libdeflate.dll",
    
    # Images - WebP
    "libwebp-7.dll", "libwebpdecoder-3.dll",
    "libwebpdemux-2.dll", "libwebpmux-3.dll", "libsharpyuv-0.dll",
    
    # Images - Autres
    "librsvg-2-2.dll", "libjasper-4.dll", "libjasper-1.dll",
    
    # Compression
    "libbz2-1.dll", "liblzma-5.dll", "libzstd.dll",
    "libbrotlidec.dll", "libbrotlicommon.dll", "libbrotlienc.dll",
    "liblzo2-2.dll", "libxz.dll",
    
    # Fonts
    "libfontconfig-1.dll", "libexpat-1.dll",
    "libgraphite2.dll", "libfribidi-0.dll",
    "libdatrie-1.dll", "libthai-0.dll", "libpixman-1-0.dll",
    
    # XML/SVG
    "libxml2-2.dll", "libxml2.dll", "libcroco-0.6-3.dll",
    
    # Runtime
    "libwinpthread-1.dll", "libgcc_s_seh-1.dll", "libstdc++-6.dll",
    
    # Helpers
    "gspawn-win64-helper.exe", "gspawn-win64-helper-console.exe",
    "glib-compile-schemas.exe", "gdk-pixbuf-query-loaders.exe"
)

if (-not (Test-Path $mingwBin)) {
    Write-Host "ERREUR: MSYS2/MinGW64 introuvable!" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path $targetDir)) {
    Write-Host "ERREUR: Dossier CD_Portable introuvable!" -ForegroundColor Red
    exit 1
}

$copiedCount = 0
$skippedCount = 0
$missingCount = 0

Write-Host "Vérification et copie des fichiers..." -ForegroundColor Green
Write-Host ""

foreach ($file in $allPossibleDlls) {
    $sourcePath = Join-Path $mingwBin $file
    $destPath = Join-Path $targetDir $file
    
    if (Test-Path $sourcePath) {
        if (-not (Test-Path $destPath)) {
            Copy-Item -Path $sourcePath -Destination $destPath -Force
            Write-Host "  [COPIÉ] $file" -ForegroundColor Green
            $copiedCount++
        }
        else {
            Write-Host "  [EXISTE] $file" -ForegroundColor Gray
            $skippedCount++
        }
    }
    else {
        $missingCount++
        # N'afficher que les DLLs critiques manquantes
        if ($file -like "*gtk*" -or $file -like "*glib*" -or $file -like "*jpeg*") {
            Write-Host "  [MANQUE] $file (non trouvé dans MSYS2)" -ForegroundColor Yellow
        }
    }
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Résumé:" -ForegroundColor Cyan
Write-Host "  Nouvellement copiés: $copiedCount" -ForegroundColor Green
Write-Host "  Déjà présents: $skippedCount" -ForegroundColor White
Write-Host "  Non trouvés: $missingCount" -ForegroundColor Yellow
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Calculer la taille
$size = (Get-ChildItem -Path $targetDir -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB
Write-Host "Taille totale du package: $([math]::Round($size, 2)) MB" -ForegroundColor Cyan
Write-Host ""
Write-Host "Terminé! Le dossier CD_Portable contient toutes les dépendances." -ForegroundColor Green
