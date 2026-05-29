# visualiseur-structures-donnees-c - Visualisateur Interactif de Structures de Données et Algorithmes en C (GTK+3)

**visualiseur-structures-donnees-c** (`projet_tri`) est un outil éducatif complet de visualisation en temps réel d'algorithmes et de structures de données. Développé en langage **C** avec l'interface graphique **GTK+3** (Cairo pour le rendu géométrique/graphique), le projet permet d'expérimenter et de comparer visuellement plusieurs concepts fondamentaux de l'informatique.

Ce projet inclut également un environnement de déploiement Windows 100% portable (`CD_Portable`), évitant toute installation complexe de dépendances (comme MSYS2/GTK+) sur les machines cibles.

---

## 🚀 Fonctionnalités Principales

Le logiciel est structuré en 4 modules thématiques majeurs :

### 1. Module Tableaux (Tri de Données)
*   **Algorithmes supportés** : Tri à Bulles (Bubble Sort), Tri par Insertion (Insertion Sort), Tri Shell (Shell Sort), et Tri Rapide (Quick Sort).
*   **Types de données** : Entiers (`int`), Réels (`float`), Caractères (`char`), et Chaînes de caractères (`string`).
*   **Modes d'entrée** : Génération aléatoire ou saisie manuelle.
*   **Analyse Comparative** : Tracé en temps réel de courbes de performance comparant les temps d'exécution (O(N²) vs O(N log N)) sur différents volumes de données.

### 2. Module Listes Chaînées
*   **Visualisation Géométrique** : Dessin vectoriel dynamique via Cairo des maillons, des pointeurs de liaison (`next` et `prev`), ainsi que de la tête/queue de liste.
*   **Structures supportées** : Listes Simplement Chaînées et Listes Doublement Chaînées.
*   **Opérations interactives** : Insertion à un index spécifique, suppression d'éléments et mise à jour des valeurs.

### 3. Module Arbres (Tree Visualizer)
*   **Structures supportées** : Arbres Binaires et Arbres N-aires (degré personnalisable).
*   **Parcours d'arbres interactifs** : Pré-ordre (Preorder), En-ordre (Inorder), Post-ordre (Postorder), et Parcours en largeur (Levelorder/BFS).
*   **Visualisation Dynamique** : Positionnement automatique des nœuds avec coloration adaptative lors des parcours.

### 4. Module Graphes (Graph Editor & Algorithms)
*   **Éditeur Graphique Interactif** : Création interactive de sommets par clic, tracé d'arêtes orientées ou non orientées, et spécification des poids.
*   **Physique de Layout** : Repositionnement des nœuds par drag-and-drop.
*   **Algorithmes de Chemins** :
    *   **Dijkstra** : Recherche du plus court chemin depuis une source avec mise en surbrillance du chemin.
    *   **Floyd-Warshall** : Calcul de tous les plus courts chemins (All-Pairs Shortest Path).

---

## 📁 Structure du Projet

```text
cdkh/
│
├── projet_tri_complet.c       # Fichier source principal unique en C
├── projet_tri.exe             # Exécutable compilé pour Windows (64-bit)
│
├── compile_release.bat        # Script de compilation optimisée avec GCC (-O3 -mwindows)
├── compile_temp.bat           # Script de compilation rapide pour le test
│
├── collect_dependencies.ps1    # Script PowerShell pour collecter les DLLs MSYS2
├── install_all_dependencies.ps1# Script PowerShell pour configurer l'environnement de build
├── verify_package.ps1         # Vérificateur de package et d'intégrité de DLLs
│
└── CD_Portable/               # Version autonome et portable pré-configurée (~60 Mo)
    ├── projet_tri.exe         # Exécutable de production
    ├── LANCER.bat             # Script de lancement automatique
    ├── LISEZ-MOI.txt          # Guide de démarrage rapide pour utilisateurs
    ├── *.dll                  # 149 DLLs GTK, Cairo, Glib, Pixbuf...
    ├── etc/                   # Configuration du thème GTK
    ├── lib/                   # Loaders d'images (PNG, JPEG, WebP, SVG)
    └── share/                 # Icônes (Adwaita) et schémas GLib
```

---

## 🛠️ Compilation et Build sous Windows

Pour compiler le projet vous-même, vous aurez besoin de **GCC** et du SDK **GTK+3** (généralement via [MSYS2](https://www.msys2.org/)).

### Compilation Automatique
Exécutez simplement le script batch fourni :
```cmd
compile_release.bat
```

### Ligne de commande GCC
Le projet compile à l'aide de la commande suivante :
```bash
gcc -O3 -mwindows projet_tri_complet.c -o projet_tri.exe \
  -IC:/msys64/mingw64/include/gtk-3.0 \
  -IC:/msys64/mingw64/include/cairo \
  -IC:/msys64/mingw64/include/pango-1.0 \
  -IC:/msys64/mingw64/include/harfbuzz \
  -IC:/msys64/mingw64/include/gdk-pixbuf-2.0 \
  -IC:/msys64/mingw64/include/atk-1.0 \
  -IC:/msys64/mingw64/include/glib-2.0 \
  -IC:/msys64/mingw64/lib/glib-2.0/include \
  -LC:/msys64/mingw64/lib \
  -lgtk-3 -lgdk-3 -lgdi32 -limm32 -lshell32 -lole32 -lwinmm -lcairo -lgobject-2.0 -lglib-2.0 -lintl
```

---

## 📦 Mode Portable (CD_Portable)

Le dossier `CD_Portable` est configuré pour être copié directement sur une **clé USB**, un **CD-ROM** ou partagé sur un réseau local.
*   **Lancement** : Double-cliquez sur `CD_Portable\LANCER.bat`.
*   **Zéro dépendance** : Fonctionne sur n'importe quel ordinateur sous Windows 7, 8, 10, 11 (64-bit), sans que GTK+3 ou MSYS2 n'y soit installé.

---

## ✒️ Auteur

Développé par **mesrour** (Compte GitHub).
