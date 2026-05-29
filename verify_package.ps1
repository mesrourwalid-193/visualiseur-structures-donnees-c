# Script de vérification des dépendances
# Vérifie que toutes les DLLs nécessaires sont présentes

$ErrorActionPreference = "Continue"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Vérification du Package Portable" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Vérifier la structure de base
Write-Host "1. Vérification de la structure des dossiers..." -ForegroundColor Green
$requiredFolders = @("share", "etc", "lib")
$allFoldersOk = $true

foreach ($folder in $requiredFolders) {
    $path = ".\CD_Portable\$folder"
    if (Test-Path $path) {
        Write-Host "  [OK] Dossier '$folder' présent" -ForegroundColor Gray
    }
    else {
        Write-Host "  [ERREUR] Dossier '$folder' manquant!" -ForegroundColor Red
        $allFoldersOk = $false
    }
}

# Vérifier l'exécutable
Write-Host ""
Write-Host "2. Vérification de l'exécutable..." -ForegroundColor Green
if (Test-Path ".\CD_Portable\projet_tri.exe") {
    $size = (Get-Item ".\CD_Portable\projet_tri.exe").Length / 1KB
    Write-Host "  [OK] projet_tri.exe présent ($([math]::Round($size, 2)) KB)" -ForegroundColor Gray
}
else {
    Write-Host "  [ERREUR] projet_tri.exe manquant!" -ForegroundColor Red
}

# Vérifier les fichiers de documentation
Write-Host ""
Write-Host "3. Vérification des fichiers de documentation..." -ForegroundColor Green
$docFiles = @("README.txt", "Lancer_Application.bat")
foreach ($file in $docFiles) {
    $path = ".\CD_Portable\$file"
    if (Test-Path $path) {
        Write-Host "  [OK] $file présent" -ForegroundColor Gray
    }
    else {
        Write-Host "  [WARN] $file manquant" -ForegroundColor Yellow
    }
}

# Compter les DLLs
Write-Host ""
Write-Host "4. Vérification des DLLs..." -ForegroundColor Green
$dllCount = (Get-ChildItem -Path ".\CD_Portable\*.dll" -ErrorAction SilentlyContinue).Count
Write-Host "  [INFO] Nombre de DLLs à la racine: $dllCount" -ForegroundColor Gray

# Vérifier les DLLs critiques
$criticalDlls = @(
    "libgtk-3-0.dll", "libgdk-3-0.dll", "libglib-2.0-0.dll", "libgobject-2.0-0.dll",
    "libcairo-2.dll", "libpango-1.0-0.dll", "libfreetype-6.dll", "libfontconfig-1.dll",
    "libgcc_s_seh-1.dll", "libstdc++-6.dll"
)

# Liste étendue des DLLs souvent manquantes (Warning seulement)
$recommendedDlls = @(
    "libpixman-1-0.dll", "libxml2-2.dll", "liblzma-5.dll", "libzstd-1.dll",
    "libepoxy-0.dll", "libharfbuzz-0.dll", "libiconv-2.dll", "libffi-8.dll"
)

$allCriticalOk = $true
foreach ($dll in $criticalDlls) {
    $path = ".\CD_Portable\$dll"
    if (Test-Path $path) {
        Write-Host "  [OK] $dll" -ForegroundColor Gray
    }
    else {
        Write-Host "  [ERREUR] $dll manquante (critique!)" -ForegroundColor Red
        $allCriticalOk = $false
    }
}

foreach ($dll in $recommendedDlls) {
    $path = ".\CD_Portable\$dll"
    if (-not (Test-Path $path)) {
        # Check standard variations or skip warning if it's genuinely optional
        # But usually these are needed for clear functioning
        Write-Host "  [WARN] $dll manquante - pourrait être requise sur un PC vierge" -ForegroundColor Yellow
    }
}

# Vérifier les ressources GTK
Write-Host ""
Write-Host "5. Vérification des ressources GTK..." -ForegroundColor Green

# Schémas GLib
if (Test-Path ".\CD_Portable\share\glib-2.0\schemas\gschemas.compiled") {
    Write-Host "  [OK] Schémas GLib compilés" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Schémas GLib non compilés" -ForegroundColor Yellow
}

# Icônes
if (Test-Path ".\CD_Portable\share\icons\Adwaita") {
    $iconCount = (Get-ChildItem -Path ".\CD_Portable\share\icons\Adwaita" -Recurse -File).Count
    Write-Host "  [OK] Icônes Adwaita présentes ($iconCount fichiers)" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Icônes Adwaita manquantes" -ForegroundColor Yellow
}

# Loaders GdkPixbuf
if (Test-Path ".\CD_Portable\lib\gdk-pixbuf-2.0") {
    Write-Host "  [OK] Loaders GdkPixbuf présents" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Loaders GdkPixbuf manquants" -ForegroundColor Yellow
}

# Configuration GTK
if (Test-Path ".\CD_Portable\etc\gtk-3.0\settings.ini") {
    Write-Host "  [OK] Configuration GTK présente" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Configuration GTK manquante" -ForegroundColor Yellow
}

# Calculer la taille totale
Write-Host ""
Write-Host "6. Calcul de la taille totale..." -ForegroundColor Green
$totalSize = (Get-ChildItem -Path ".\CD_Portable" -Recurse -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum).Sum / 1MB
Write-Host "  [INFO] Taille totale: $([math]::Round($totalSize, 2)) MB" -ForegroundColor Gray

if ($totalSize -lt 700) {
    Write-Host "  [OK] Taille compatible avec un CD standard (700 MB)" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Taille supérieure à 700 MB" -ForegroundColor Yellow
}

# Résumé final
Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Résumé de la Vérification" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

if ($allFoldersOk -and $allCriticalOk) {
    Write-Host ""
    Write-Host "STATUS: SUCCES" -ForegroundColor Green
    Write-Host ""
    Write-Host "Le package portable semble prêt." -ForegroundColor Green
    Write-Host "Commandes recommandées:" -ForegroundColor White
    Write-Host "  .\copy_dependencies.ps1  (Pour s'assurer d'avoir toutes les DLLs)" -ForegroundColor White
    Write-Host "  .\verify_package.ps1     (Pour re-vérifier)" -ForegroundColor White
}
else {
    Write-Host ""
    Write-Host "STATUS: ERREURS DETECTEES" -ForegroundColor Red
    Write-Host ""
    Write-Host "Il manque des fichiers importants. Veuillez exécuter 'copy_dependencies.ps1' !" -ForegroundColor Yellow
}

Write-Host ""
pause
