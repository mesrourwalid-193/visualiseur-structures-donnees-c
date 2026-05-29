# Script d'analyse ultra-détaillée des dépendances manquantes
# Utilise dumpbin (si disponible) ou copie TOUTES les DLLs de MSYS2

$ErrorActionPreference = "Continue"

Write-Host "═══════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  ANALYSE EXHAUSTIVE DES DÉPENDANCES MANQUANTES" -ForegroundColor Cyan
Write-Host "═══════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""

$mingwBin = "C:\msys64\mingw64\bin"
$targetDir = ".\CD_Portable"

if (-not (Test-Path $mingwBin)) {
    Write-Host "ERREUR: MSYS2 introuvable!" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path $targetDir)) {
    Write-Host "ERREUR: CD_Portable introuvable!" -ForegroundColor Red
    exit 1
}

# Méthode 1: Copier TOUTES les DLLs de MinGW64 qui ne sont pas déjà présentes
Write-Host "📦 Analyse de toutes les DLLs disponibles dans MSYS2..." -ForegroundColor Yellow
Write-Host ""

$allMsysDlls = Get-ChildItem -Path $mingwBin -Filter "*.dll" | Sort-Object Name
$totalDlls = $allMsysDlls.Count
Write-Host "  Trouvé $totalDlls DLLs dans MSYS2/MinGW64" -ForegroundColor White
Write-Host ""

$copiedNew = 0
$alreadyPresent = 0
$skippedSystem = 0

# Liste des DLLs système Windows à ne PAS copier
$systemDlls = @(
    "kernel32.dll", "user32.dll", "gdi32.dll", "advapi32.dll",
    "shell32.dll", "ole32.dll", "oleaut32.dll", "comdlg32.dll",
    "comctl32.dll", "ws2_32.dll", "msvcrt.dll", "ntdll.dll",
    "rpcrt4.dll", "setupapi.dll", "version.dll", "winmm.dll",
    "winspool.drv", "d3d", "opengl32.dll"
)

Write-Host "🔍 Vérification et copie des DLLs manquantes..." -ForegroundColor Yellow
Write-Host ""

foreach ($dll in $allMsysDlls) {
    $dllName = $dll.Name
    $destPath = Join-Path $targetDir $dllName
    
    # Ignorer les DLLs système Windows
    $isSystemDll = $false
    foreach ($sysDll in $systemDlls) {
        if ($dllName -like "*$sysDll*") {
            $isSystemDll = $true
            break
        }
    }
    
    if ($isSystemDll) {
        $skippedSystem++
        continue
    }
    
    # Vérifier si la DLL existe déjà
    if (Test-Path $destPath) {
        $alreadyPresent++
    }
    else {
        # Copier la DLL manquante
        try {
            Copy-Item -Path $dll.FullName -Destination $destPath -Force -ErrorAction Stop
            Write-Host "  ✅ COPIÉ: $dllName" -ForegroundColor Green
            $copiedNew++
        }
        catch {
            Write-Host "  ⚠️  ERREUR: $dllName - $_" -ForegroundColor Red
        }
    }
}

Write-Host ""
Write-Host "═══════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  RÉSUMÉ DE L'ANALYSE" -ForegroundColor Cyan
Write-Host "═══════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
Write-Host "  📚 Total DLLs dans MSYS2: $totalDlls" -ForegroundColor White
Write-Host "  ✅ Nouvellement copiées: $copiedNew" -ForegroundColor Green
Write-Host "  ⏭️  Déjà présentes: $alreadyPresent" -ForegroundColor Gray
Write-Host "  🚫 DLLs système ignorées: $skippedSystem" -ForegroundColor Yellow
Write-Host ""

# Calculer la nouvelle taille
$newSize = [math]::Round((Get-ChildItem -Path $targetDir -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB, 2)
$dllCount = (Get-ChildItem -Path $targetDir -Filter "*.dll").Count

Write-Host "  📊 Taille totale: $newSize MB" -ForegroundColor Cyan
Write-Host "  📦 Total DLLs dans CD_Portable: $dllCount" -ForegroundColor Cyan
Write-Host ""

if ($copiedNew -gt 0) {
    Write-Host "🎉 $copiedNew nouvelles bibliothèques ont été ajoutées!" -ForegroundColor Green
}
else {
    Write-Host "✅ Toutes les bibliothèques sont déjà présentes!" -ForegroundColor Green
}

Write-Host ""
Write-Host "═══════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
