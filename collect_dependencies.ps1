# Script PowerShell pour collecter toutes les dépendances GTK
# Ce script copie toutes les DLLs nécessaires depuis MSYS2/MinGW vers le dossier portable

$ErrorActionPreference = "Continue"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Collecte des Dépendances GTK (Mode Flat)" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Chemins de base
$mingwBin = "C:\msys64\mingw64\bin"
$mingwLib = "C:\msys64\mingw64\lib"
$mingwShare = "C:\msys64\mingw64\share"

# Structure plate : Exe et DLLs a la racine
$targetRoot = ".\CD_Portable"
$targetBin = $targetRoot  # DLLs a la racine
$targetLib = "$targetRoot\lib"
$targetShare = "$targetRoot\share"
$targetEtc = "$targetRoot\etc"

# Nettoyage prealable
if (Test-Path $targetRoot) {
    Write-Host "Nettoyage du dossier existant..." -ForegroundColor Yellow
    Remove-Item -Path $targetRoot -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $targetRoot | Out-Null

# Copie de l'executable
if (Test-Path "projet_tri.exe") {
    Copy-Item "projet_tri.exe" -Destination "$targetRoot\projet_tri.exe" -Force
    Write-Host "Executable copié." -ForegroundColor Green
}
else {
    Write-Host "ERREUR: projet_tri.exe introuvable!" -ForegroundColor Red
    exit 1
}

# Vérifier que MSYS2 existe
if (-not (Test-Path $mingwBin)) {
    Write-Host "ERREUR: MSYS2/MinGW64 introuvable à C:\msys64\mingw64\" -ForegroundColor Red
    exit 1
}

Write-Host "Etape 1: Collecte des DLLs GTK principales..." -ForegroundColor Green

# Liste complète des DLLs GTK et dépendances
$dlls = @(
    # GTK Core
    "libgtk-3-0.dll",
    "libgdk-3-0.dll",
    
    # GLib family
    "libglib-2.0-0.dll",
    "libgobject-2.0-0.dll",
    "libgio-2.0-0.dll",
    "libgmodule-2.0-0.dll",
    "libgthread-2.0-0.dll",
    
    # Cairo
    "libcairo-2.dll",
    "libcairo-gobject-2.dll",
    
    # Pango
    "libpango-1.0-0.dll",
    "libpangocairo-1.0-0.dll",
    "libpangowin32-1.0-0.dll",
    "libpangoft2-1.0-0.dll",
    
    # Pixbuf
    "libgdk_pixbuf-2.0-0.dll",
    
    # ATK
    "libatk-1.0-0.dll",
    
    # HarfBuzz et FreeType
    "libharfbuzz-0.dll",
    "libfreetype-6.dll",
    
    # Epoxy (OpenGL)
    "libepoxy-0.dll",
    
    # Autres dépendances
    "libffi-8.dll",
    "libintl-8.dll",
    "libiconv-2.dll",
    "libpcre2-8-0.dll",
    "zlib1.dll",
    "libpng16-16.dll",
    "libfontconfig-1.dll",
    "libexpat-1.dll",
    "libbz2-1.dll",
    "libbrotlidec.dll",
    "libbrotlicommon.dll",
    "libgraphite2.dll",
    "libjbig-0.dll",
    "libLerc.dll",
    "libsharpyuv-0.dll",
    "libzstd.dll",
    "libdeflate.dll",
    "libtiff-6.dll",
    "libwebp-7.dll",
    "libwebpdecoder-3.dll",
    "libwebpdemux-2.dll",
    "libwebpmux-3.dll",
    "libfribidi-0.dll",
    "libpixman-1-0.dll",
    "libdatrie-1.dll",
    "libthai-0.dll",
    
    # Pixbuf loaders
    "libpixbufloader-png.dll",
    "libpixbufloader-jpeg.dll",
    "libpixbufloader-svg.dll",
    
    # Rsvg (pour SVG)
    "librsvg-2-2.dll",
    "libxml2-2.dll",
    "libcroco-0.6-3.dll",
    
    # JPEG support (CRITIQUE!)
    "libjpeg-8.dll",
    "libjpeg-9.dll",
    "libjpeg-62.dll",
    "libturbojpeg.dll",
    
    # Additional image formats
    "liblzma-5.dll",
    "libjasper-4.dll",
    "libjasper-1.dll",
    
    # Additional compression libraries
    "libxz.dll",
    "liblzo2-2.dll",
    
    # Win32
    "libwinpthread-1.dll",
    "libgcc_s_seh-1.dll",
    "libstdc++-6.dll"
)

$copiedCount = 0
$missingCount = 0
$missingDlls = @()

foreach ($dll in $dlls) {
    if ($dll -ne "") {
        $sourcePath = Join-Path $mingwBin $dll
        $destPath = Join-Path $targetBin $dll
        
        if (Test-Path $sourcePath) {
            Copy-Item -Path $sourcePath -Destination $destPath -Force
            $copiedCount++
            Write-Host "  [OK] $dll" -ForegroundColor Gray
        }
        else {
            $missingCount++
            $missingDlls += $dll
            Write-Host "  [SKIP] $dll (non trouvé)" -ForegroundColor DarkYellow
        }
    }
}

Write-Host ""
Write-Host "Résumé: $copiedCount DLLs copiées, $missingCount non trouvées" -ForegroundColor Cyan
Write-Host ""

# Etape 2: Copier les loaders gdk-pixbuf
Write-Host "Etape 2: Copie des loaders gdk-pixbuf..." -ForegroundColor Green

$pixbufLoaders = "$mingwLib\gdk-pixbuf-2.0"
if (Test-Path $pixbufLoaders) {
    Copy-Item -Path $pixbufLoaders -Destination $targetLib -Recurse -Force
    Write-Host "  [OK] Loaders gdk-pixbuf copiés" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Dossier loaders introuvable" -ForegroundColor Yellow
}
Write-Host ""

# Etape 3: Copier les schémas GLib
Write-Host "Etape 3: Copie des schémas GLib..." -ForegroundColor Green

$glibSchemas = "$mingwShare\glib-2.0\schemas"
$targetSchemas = "$targetShare\glib-2.0\schemas"
if (Test-Path $glibSchemas) {
    New-Item -ItemType Directory -Force -Path "$targetShare\glib-2.0" | Out-Null
    Copy-Item -Path $glibSchemas -Destination "$targetShare\glib-2.0\" -Recurse -Force
    Write-Host "  [OK] Schémas GLib copiés" -ForegroundColor Gray
    
    # Compiler les schémas
    $compilerPath = Join-Path $mingwBin "glib-compile-schemas.exe"
    if (Test-Path $compilerPath) {
        Copy-Item -Path $compilerPath -Destination $targetBin -Force
        Write-Host "  [OK] Compilateur de schémas copié" -ForegroundColor Gray
        
        # Compiler
        & "$targetBin\glib-compile-schemas.exe" $targetSchemas 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) {
            Write-Host "  [OK] Schémas compilés" -ForegroundColor Gray
        }
        else {
            Write-Host "  [WARN] Compilation des schémas a échoué" -ForegroundColor Yellow
        }
    }
}
else {
    Write-Host "  [WARN] Schémas GLib introuvables" -ForegroundColor Yellow
}
Write-Host ""

# Etape 4: Copier les icônes (thème Adwaita minimal)
Write-Host "Etape 4: Copie des icônes (thème Adwaita)..." -ForegroundColor Green

$iconsPath = "$mingwShare\icons\Adwaita"
$targetIcons = "$targetShare\icons\Adwaita"
if (Test-Path $iconsPath) {
    New-Item -ItemType Directory -Force -Path "$targetShare\icons" | Out-Null
    Copy-Item -Path "$iconsPath\index.theme" -Destination "$targetShare\icons\Adwaita\" -Force -ErrorAction SilentlyContinue
    
    # Copier quelques dossiers d'icônes critiques (version allégée)
    $iconFolders = @("16x16", "22x22", "24x24", "32x32", "48x48", "scalable")
    foreach ($folder in $iconFolders) {
        $folderPath = "$iconsPath\$folder"
        if (Test-Path $folderPath) {
            Copy-Item -Path $folderPath -Destination "$targetIcons\" -Recurse -Force -ErrorAction SilentlyContinue
        }
    }
    Write-Host "  [OK] Icônes Adwaita copiées (version allégée)" -ForegroundColor Gray
}
else {
    Write-Host "  [WARN] Icônes Adwaita introuvables" -ForegroundColor Yellow
}
Write-Host ""

# Etape 5: Créer les fichiers de configuration
Write-Host "Etape 5: Création des fichiers de configuration..." -ForegroundColor Green

# Créer le cache des loaders pixbuf
$loadersCachePath = "$targetLib\gdk-pixbuf-2.0\2.10.0\loaders.cache"
if (Test-Path "$targetLib\gdk-pixbuf-2.0") {
    $queryLoaders = Join-Path $mingwBin "gdk-pixbuf-query-loaders.exe"
    if (Test-Path $queryLoaders) {
        Copy-Item -Path $queryLoaders -Destination $targetBin -Force
        
        # Générer le cache avec chemins relatifs
        Push-Location "CD_Portable"
        $loaderFiles = Get-ChildItem -Path "lib\gdk-pixbuf-2.0\2.10.0\loaders\*.dll" -ErrorAction SilentlyContinue
        if ($loaderFiles) {
            & ".\gdk-pixbuf-query-loaders.exe" $loaderFiles.FullName > "lib\gdk-pixbuf-2.0\2.10.0\loaders.cache" 2>&1
            
            # Remplacer les chemins absolus par des chemins relatifs
            
            if (Test-Path "lib\gdk-pixbuf-2.0\2.10.0\loaders.cache") {
                $content = Get-Content "lib\gdk-pixbuf-2.0\2.10.0\loaders.cache" -Raw
                $currentPath = (Get-Location).Path
                # Normaliser slash/backslash
                $content = $content -replace [regex]::Escape($currentPath), "."
                $content = $content -replace [regex]::Escape($currentPath.Replace('\', '/')), "."
                $content | Set-Content "lib\gdk-pixbuf-2.0\2.10.0\loaders.cache" -NoNewline
                Write-Host "  [OK] Cache des loaders pixbuf créé" -ForegroundColor Gray
            }
        }
        Pop-Location
    }
}

# Créer settings.ini pour GTK
$gtkSettingsPath = "$targetEtc\gtk-3.0"
New-Item -ItemType Directory -Force -Path $gtkSettingsPath | Out-Null
$settingsContent = @"
[Settings]
gtk-theme-name = Adwaita
gtk-icon-theme-name = Adwaita
gtk-font-name = Segoe UI 10
gtk-cursor-theme-size = 0
gtk-toolbar-style = GTK_TOOLBAR_BOTH_HORIZ
gtk-toolbar-icon-size = GTK_ICON_SIZE_LARGE_TOOLBAR
gtk-button-images = 0
gtk-menu-images = 0
gtk-enable-event-sounds = 1
gtk-enable-input-feedback-sounds = 0
gtk-xft-antialias = 1
gtk-xft-hinting = 1
gtk-xft-hintstyle = hintfull
gtk-xft-rgba = rgb
"@
$settingsContent | Out-File -FilePath "$gtkSettingsPath\settings.ini" -Encoding UTF8
Write-Host "  [OK] Configuration GTK créée" -ForegroundColor Gray
Write-Host ""

# Résumé
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Collecte Terminée!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "DLLs copiées: $copiedCount" -ForegroundColor White
if ($missingCount -gt 0) {
    Write-Host "DLLs manquantes: $missingCount" -ForegroundColor Yellow
    Write-Host "  Note: Certaines DLLs optionnelles peuvent ne pas être présentes" -ForegroundColor DarkGray
}
Write-Host ""
Write-Host "Le dossier CD_Portable est prêt!" -ForegroundColor Green
Write-Host ""

# Calculer la taille
$size = (Get-ChildItem -Path "CD_Portable" -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB
Write-Host "Taille totale: $([math]::Round($size, 2)) MB" -ForegroundColor Cyan
Write-Host ""
