#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <gtk/gtk.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


// --- Definitions des Constantes et Couleurs ---
#define MAX_N 1000000 // Supporte jusqu'a un million d'elements
#define MAX_LIST_SIZE 1000
#define NODE_WIDTH 80.0
#define NODE_HEIGHT 40.0
#define SPACING 30.0

const GdkRGBA WHITE_COLOR = {1.0, 1.0, 1.0, 1.0};
const GdkRGBA BLACK_COLOR = {0.0, 0.0, 0.0, 1.0};
const GdkRGBA BACKGROUND_COLOR = {248.0/255.0, 248.0/255.0, 248.0/255.0, 1.0};

// Couleurs des courbes (RGB, A=1.0 implicite)
const GdkRGBA GRAPH_COLORS[4][1] = {
    {{1.0, 0.5, 0.0, 1.0}},   // Bubble Sort (Orange)
    {{0.0, 0.8, 0.8, 1.0}},   // Insertion Sort (Cyan)
    {{1.0, 0.8, 0.0, 1.0}},   // Shell Sort (Jaune d'or)
    {{0.2, 0.6, 1.0, 1.0}}    // Quick Sort (Bleu ciel)
};

const gchar *METHOD_NAMES[] = {"Tri a Bulles", "Tri par Insertion", "Tri Shell", "Tri Rapide"};
const gchar *LIST_METHOD_NAMES[] = {"Tri a Bulles", "Tri par Insertion", "Tri Shell", "Tri Rapide"};


// --- [LISTES] --- Definitions des Structures de Liste
typedef struct Node {
    void *data;
    struct Node *next;
    struct Node *prev; // Pour les listes doubles
} Node;

typedef struct List {
    Node *head;
    size_t size;
    size_t element_size;
    int (*compare_func)(const void *, const void *);
    const gchar *structure_type; // "Liste Simple" ou "Liste Double"
    const gchar *element_type;
} List;

// Definition du type de fonction de tri sur tableau
typedef void (*SortFunction)(void *, size_t, size_t, int (*)(const void *, const void *));

// --- Definitions de la fonction de tri (PROTOTYPES pour la compilation) ---
static void bubble_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *));
static void insertion_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *));
static void shell_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *));
static void quick_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *));


// --- [ARBRES] --- Definitions des Structures d'Arbres

// Structure pour un nœud d'arbre binaire
typedef struct BinaryTreeNode {
    void *data;
    struct BinaryTreeNode *left;
    struct BinaryTreeNode *right;
} BinaryTreeNode;

// Structure pour un arbre binaire
typedef struct BinaryTree {
    BinaryTreeNode *root;
    size_t size;              // Nombre de nœuds
    size_t element_size;      // Taille de l'élément (int, float, char, char*)
    int (*compare_func)(const void *, const void *);
    const gchar *element_type; // "Entiers (Int)", "Réels (Float)", etc.
} BinaryTree;

// Structure pour un nœud d'arbre N-aire
typedef struct NaryTreeNode {
    void *data;
    struct NaryTreeNode **children;  // Tableau dynamique d'enfants
    int num_children;                // Nombre d'enfants
    int capacity;                    // Capacité du tableau
} NaryTreeNode;

// Structure pour un arbre N-aire
typedef struct NaryTree {
    NaryTreeNode *root;
    size_t size;
    size_t element_size;
    int max_children;            // Degré maximal (N)
    int (*compare_func)(const void *, const void *);
    const gchar *element_type;
} NaryTree;

// Enum pour type de parcours
typedef enum {
    TRAVERSAL_PREORDER,
    TRAVERSAL_INORDER,
    TRAVERSAL_POSTORDER,
    TRAVERSAL_LEVELORDER
} TreeTraversalType;

// --- [GRAPHES] --- Structures pour Graphes

// Structure pour une arête (edge)
typedef struct Edge {
    int destination;        // Indice du sommet destination
    double weight;          // Poids de l'arête
    struct Edge *next;      // Prochaine arête dans la liste d'adjacence
} Edge;

// Structure pour un sommet (vertex)
typedef struct Vertex {
    int id;                 // Identifiant unique du sommet
    char label[32];         // Étiquette du sommet (A, B, C, etc.)
    void *data;             // Données associées au sommet
    double x, y;            // Position pour la visualisation
    Edge *adj_list;         // Liste d'adjacence
} Vertex;

// Structure pour le graphe
typedef struct Graph {
    Vertex *vertices;       // Tableau de sommets
    int num_vertices;       // Nombre de sommets
    int capacity;           // Capacité allouée
    gboolean is_directed;   // Graphe orienté ou non

    // Métadonnées pour le type de données
    const gchar *element_type;
    size_t element_size;
    int (*compare_func)(const void *, const void *);
} Graph;

// Résultat d'un algorithme de plus court chemin
typedef struct ShortestPathResult {
    double *distances;      // Distance depuis la source vers chaque sommet
    int *predecessors;      // Prédécesseur de chaque sommet dans le chemin
    int source;             // Sommet source
    gboolean *visited;      // Pour Dijkstra
    int num_vertices;       // Nombre de sommets
} ShortestPathResult;

// Pour Floyd-Warshall (all-pairs shortest paths)
typedef struct AllPairsResult {
    double **distances;     // Matrice des distances
    int **next;             // Matrice pour reconstruction du chemin
    int num_vertices;
} AllPairsResult;

// Pour l'analyse syntaxique (parsing) du texte manuel
typedef struct ParsedEdge {
    char *src_label;
    char *dst_label;
    double weight;
    struct ParsedEdge *next;
} ParsedEdge;

// --- Structure de Donnees Globale
typedef struct {
    // Module Tableaux
    GtkSpinButton *size_input;
    GtkComboBoxText *type_combo;
    GtkWidget *random_control_box;
    GtkWidget *manual_control_box; // New container for manual input
    GtkWidget *manual_input_view;
    GtkTextView *unsorted_view;
    GtkTextView *sorted_view;
    GtkWidget *parent_window;

    int input_source; // 0: Aleatoire, 1: Manuel
    int is_single_sort_mode; // 1: Tri simple, 0: Comparaison (Courbes)

    // Donnees pour la comparaison des courbes
    double comparison_times[4][5]; // 4 methodes, 5 points N
    int N_initial;

    // Donné©es du tableau actuel
    void *initial_data_ptr;
    size_t current_N;
    size_t element_size;
    const gchar *current_type;

    // Module Listes Chaé®né©es
    List *current_list;
    GtkComboBoxText *list_type_combo;
    GtkWidget *list_drawing_area;
    GtkTextView *list_info_view;
    GtkWidget *list_manual_entry;     // Entry field for manual insertion
    GtkWidget *list_random_controls;  // Container for random mode controls
    GtkWidget *list_manual_controls;  // Container for manual mode controls
    int list_input_mode;              // 0: Random, 1: Manual
    int list_selected_index;          // Selected node index for insert/delete (-1 if none)

    // Temps de comparaison des listes (4 algos, 5 points)
    double list_comparison_times[4][5];
    int list_N_initial;

    // Module Arbres
    BinaryTree *current_binary_tree;
    NaryTree *current_nary_tree;

    GtkComboBoxText *tree_type_combo;        // "Binaire" ou "N-Aire"
    GtkSpinButton *tree_size_input;          // Taille de l'arbre
    GtkSpinButton *tree_degree_input;        // Degré N (pour N-aire)
    GtkComboBoxText *tree_data_type_combo;   // Int/Float/Char/String
    GtkComboBoxText *tree_traversal_combo;   // Type de parcours
    GtkWidget *tree_drawing_area;            // Zone de dessin Cairo
    GtkTextView *tree_info_view;             // Statistiques

    int tree_input_mode;                     // 0: Aléatoire, 1: Manuel
    TreeTraversalType current_traversal;     // Type de parcours actuel
    
    // Widgets pour insertion manuelle
    GtkWidget *tree_manual_value_entry;      // Champ de saisie valeur
    GtkWidget *tree_random_controls;         // Container pour contrôles aléatoires
    GtkWidget *tree_manual_controls;         // Container pour contrôles manuels

    // --- [GRAPHES] --- Module Graphes
    Graph *current_graph;
    GtkWidget *graph_drawing_area;
    GtkTextView *graph_info_view;
    GtkSpinButton *graph_vertices_input;
    GtkSpinButton *graph_edges_input;
    GtkComboBoxText *graph_algo_combo;
    GtkComboBoxText *graph_source_input;
    GtkComboBoxText *graph_target_input;
    GtkCheckButton *graph_directed_check;
    GtkComboBoxText *graph_type_combo;      // Selection du type de donnees (Int/Float/...)

    // Input mode for graph generation
    int graph_input_mode;  // 0: Random, 1: Manual
    GtkWidget *graph_random_controls;  // Container for random generation controls
    GtkWidget *graph_manual_controls;   // Container for manual input controls


    // État de construction du graphe
    int graph_mode;  // 0: visualisation, 1: ajout de sommet, 2: ajout d'arête
    int selected_vertex_1;  // Premier sommet sélectionné pour une arête
    int selected_vertex_2;  // Deuxième sommet sélectionné
    ShortestPathResult *current_path_result;  // Résultat du dernier calcul
    AllPairsResult *current_all_pairs;  // Pour Floyd-Warshall
    int highlight_target;  // Sommet cible à mettre en surbrillance
    int dragged_vertex;    // Sommet en cours de déplacement (-1 si aucun)
    guint layout_timer_id; // ID du timer pour le layout dynamique

} AppData;

void create_list_curve_window(GtkWidget *parent_window, AppData *app_data, const gchar *report_text);
static void list_insert(List *list, const void *value, int index);

// =========================================================================
//                             FONCTIONS UTILITAIRES DE DONNé‰ES
// =========================================================================


// --- Fonctions de Comparaison pour qsort/Tri ---

static gboolean get_value_from_user(GtkWidget *parent, const gchar *element_type, void *value_out);


static int compare_int(const void *a, const void *b) {
    int val_a = *(const int *)a;
    int val_b = *(const int *)b;
    if (val_a < val_b) return -1;
    if (val_a > val_b) return 1;
    return 0;
}

static int compare_float(const void *a, const void *b) {
    float val_a = *(const float *)a;
    float val_b = *(const float *)b;
    if (val_a < val_b) return -1;
    if (val_a > val_b) return 1;
    return 0;
}

static int compare_char(const void *a, const void *b) {
    char val_a = *(const char *)a;
    char val_b = *(const char *)b;
    if (val_a < val_b) return -1;
    if (val_a > val_b) return 1;
    return 0;
}

// Comparaison de chaé®nes (par pointeur)
static int compare_string(const void *a, const void *b) {
    const char *str_a = *(const char **)a;
    const char *str_b = *(const char **)b;
    return strcmp(str_a, str_b);
}

// --- Information sur les types ---

static void get_type_info(const gchar *type, size_t *element_size, int (**compare_func)(const void *, const void *)) {
    if (g_strcmp0(type, "Entiers (Int)") == 0) {
        *element_size = sizeof(int);
        *compare_func = compare_int;
    } else if (g_strcmp0(type, "Reels (Float)") == 0 || g_strcmp0(type, "Ré©els (Float)") == 0) {
        *element_size = sizeof(float);
        *compare_func = compare_float;
    } else if (g_strcmp0(type, "Caracteres (Char)") == 0 || g_strcmp0(type, "Caracté¨res (Char)") == 0) {
        *element_size = sizeof(char);
        *compare_func = compare_char;
    } else if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaé®ne de Caracté¨res") == 0) {
        *element_size = sizeof(char *);
        *compare_func = compare_string;
    } else {
        *element_size = sizeof(int);
        *compare_func = compare_int;
    }
}

// --- Gé©né©ration de Donné©es ---

static char *generate_random_string(size_t len) {
    const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    char *result = malloc(len + 1);
    if (!result) return NULL;

    for (size_t i = 0; i < len; i++) {
        int index = rand() % (int)(sizeof(charset) - 1);
        result[i] = charset[index];
    }
    result[len] = '\0';
    return result;
}

static void *generate_random_data(int N, const gchar *type, size_t *element_size, int (**compare_func)(const void *, const void *)) {
    get_type_info(type, element_size, compare_func);

    void *data = malloc(N * (*element_size));
    if (!data) return NULL;

    if (g_strcmp0(type, "Entiers (Int)") == 0) {
        int *int_data = (int *)data;
        for (int i = 0; i < N; i++) {
            int_data[i] = rand() % 100000;
        }
    } else if (g_strcmp0(type, "Reels (Float)") == 0 || g_strcmp0(type, "Ré©els (Float)") == 0) {
        float *float_data = (float *)data;
        for (int i = 0; i < N; i++) {
            float_data[i] = (float)rand() / RAND_MAX * 100000.0f;
        }
    } else if (g_strcmp0(type, "Caracteres (Char)") == 0 || g_strcmp0(type, "Caracté¨res (Char)") == 0) {
        char *char_data = (char *)data;
        for (int i = 0; i < N; i++) {
            char_data[i] = 'A' + (rand() % 26);
        }
    } else if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaé®ne de Caracté¨res") == 0) {
        char **string_data = (char **)data;
        for (int i = 0; i < N; i++) {
            string_data[i] = generate_random_string(5 + rand() % 11);
        }
    }

    return data;
}

// --- Liberation de Memoire ---

static void free_data(void *data, size_t N, const gchar *type) {
    if (!data) return;

    if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaine de Caracteres") == 0) {
        // Liberation de chaque chaine individuellement
        char **string_data = (char **)data;
        for (size_t i = 0; i < N; i++) {
            if (string_data[i]) {
                free(string_data[i]);
            }
        }
    }

    // Liberation du tableau conteneur lui-meme (quel que soit le type)
    free(data);
}

// --- Affichage des donnees (Affiche tous les elements avec formatage par ligne) ---

static void display_array_in_view(GtkWidget *view, const void *data, size_t N, size_t element_size, const gchar *type, const gchar *title) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    GString *output = g_string_new(title);

    if (!data) {
        gtk_text_buffer_set_text(buffer, "Erreur: Aucune donnee generee.", -1);
        g_string_free(output, TRUE);
        return;
    }

    g_string_append_printf(output, "\n\nDimension N totale: %lu\nType: %s\n", N, type);

    g_string_append(output, "\n=== Elements (affichage optimise) ===\n\n");

    const char *data_ptr = (const char *)data;

    for (size_t i = 0; i < N; i++) {
        // Ajoute un separateur visuel tous les 10 elements
        if (i > 0 && i % 10 == 0) {
            g_string_append(output, "\n");
        }

        // Ajoute l'element - support ancien ET nouveau format
        if (g_strcmp0(type, "Entiers (Int)") == 0) {
            int value = *(const int *)(data_ptr + i * element_size);
            g_string_append_printf(output, "%6d ", value);
        } else if (g_strcmp0(type, "Reels (Float)") == 0) {
            float value = *(const float *)(data_ptr + i * element_size);
            g_string_append_printf(output, "%8.2f ", value);
        } else if (g_strcmp0(type, "Caracteres (Char)") == 0) {
            char value = *(const char *)(data_ptr + i * element_size);
            g_string_append_printf(output, "'%c' ", value);
        } else if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaine de Caracteres") == 0) {
            const char *value = *(const char **)(data_ptr + i * element_size);
            g_string_append_printf(output, "\"%s\" ", value ? value : "NULL");
        } else {
            g_string_append(output, "?? ");
        }

        // Nouvelle ligne tous les 10 elements pour meilleure lisibilite
        if (i < N - 1) {
            if ((i + 1) % 10 == 0) {
                g_string_append(output, "\n");
            } else {
                g_string_append(output, ", ");
            }
        }
    }

    gtk_text_buffer_set_text(buffer, output->str, -1);
    g_string_free(output, TRUE);
}

// =========================================================================
//                       MESURE DU TEMPS D'EXECUTION
// =========================================================================
// Fonction qui mesure le temps ré©el d'exé©cution d'un algorithme de tri
// Utilise clock() pour une pré©cision en millisecondes

static double measure_time(SortFunction sort_func, void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (!sort_func || !data || N == 0) return 0.0;  // Validation

#ifdef _WIN32
    LARGE_INTEGER frequency;
    LARGE_INTEGER start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    sort_func(data, N, element_size, compare_func);
    QueryPerformanceCounter(&end);
    // Retourne le temps en secondes
    return (double)(end.QuadPart - start.QuadPart) / frequency.QuadPart;
#else
    clock_t start = clock();
    sort_func(data, N, element_size, compare_func);
    clock_t end = clock();
    // Retourne le temps en secondes
    return (double)(end - start) / CLOCKS_PER_SEC;
#endif
}


// =========================================================================
//                    IMPLEMENTATION DES ALGORITHMES DE TRI
// =========================================================================
// Les algorithmes sont implementes de maniere generique pour supporter
// tous les types de donnees (int, float, char, string)

// Fonction utilitaire pour echanger deux elements
static void swap(void *a, void *b, size_t element_size) {
    void *temp = malloc(element_size);
    memcpy(temp, a, element_size);
    memcpy(a, b, element_size);
    memcpy(b, temp, element_size);
    free(temp);
}

// --- TRI A BULLES (Bubble Sort) ---
// Complexite: O(N^2) - Simple mais inefficace pour grandes donnees
static void bubble_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (N <= 1) return;  // Cas trivial
    char *ptr = (char *)data;
    for (size_t i = 0; i < N - 1; i++) {
        for (size_t j = 0; j < N - i - 1; j++) {
            if (compare_func(ptr + j * element_size, ptr + (j + 1) * element_size) > 0) {
                swap(ptr + j * element_size, ptr + (j + 1) * element_size, element_size);
            }
        }
    }
}

// --- TRI PAR INSERTION (Insertion Sort) ---
// Complexite: O(N^2) - Efficace pour petites donnees ou presque triees
static void insertion_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (N <= 1) return;  // Cas trivial
    char *ptr = (char *)data;
    void *key = malloc(element_size);
    for (size_t i = 1; i < N; i++) {
        memcpy(key, ptr + i * element_size, element_size);
        int j = i - 1;
        while (j >= 0 && compare_func(ptr + j * element_size, key) > 0) {
            memcpy(ptr + (j + 1) * element_size, ptr + j * element_size, element_size);
            j--;
        }
        memcpy(ptr + (j + 1) * element_size, key, element_size);
    }
    free(key);
}

// --- TRI SHELL (Shell Sort) ---
// Complexite: O(N^1.3) - Amelioration du tri par insertion
static void shell_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (N <= 1) return;  // Cas trivial
    char *ptr = (char *)data;
    void *temp = malloc(element_size);
    for (size_t gap = N / 2; gap > 0; gap /= 2) {
        for (size_t i = gap; i < N; i++) {
            memcpy(temp, ptr + i * element_size, element_size);
            size_t j;
            for (j = i; j >= gap && compare_func(ptr + (j - gap) * element_size, temp) > 0; j -= gap) {
                memcpy(ptr + j * element_size, ptr + (j - gap) * element_size, element_size);
            }
            memcpy(ptr + j * element_size, temp, element_size);
        }
    }
    free(temp);
}

// --- TRI RAPIDE (Quick Sort) ---
// Complexite: O(N log N) en moyenne - Un des algorithmes les plus rapides
static void quick_sort_recursive(char *array, int low, int high, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (low < high) {
        void *pivot = malloc(element_size);
        memcpy(pivot, array + high * element_size, element_size);
        int i = low - 1;

        for (int j = low; j <= high - 1; j++) {
            if (compare_func(array + j * element_size, pivot) < 0) {
                i++;
                swap(array + i * element_size, array + j * element_size, element_size);
            }
        }
        swap(array + (i + 1) * element_size, array + high * element_size, element_size);
        free(pivot);
        int pi = i + 1;

        quick_sort_recursive(array, low, pi - 1, element_size, compare_func);
        quick_sort_recursive(array, pi + 1, high, element_size, compare_func);
    }
}

static void quick_sort(void *data, size_t N, size_t element_size, int (*compare_func)(const void *, const void *)) {
    if (N <= 1) return;  // Cas trivial
    quick_sort_recursive((char *)data, 0, (int)N - 1, element_size, compare_func);
}

static void create_curve_window(GtkWidget *parent_window, AppData *app_data);

// =========================================================================
//                             MODULE TABLEAUX (TP1)
// =========================================================================

// --- [TABLEAUX] --- Fonctions de Callback (TP1)

// Helper function to parse manual input data
static void* parse_manual_input(GtkWidget *parent, GtkTextView *input_view, const gchar *type, size_t *count, size_t *element_size) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(input_view);
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(buffer, &start, &end);
    gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);

    if (!text || strlen(text) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(
            GTK_WINDOW(parent),
            GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur: Aucune donnée saisie. Veuillez entrer des valeurs séparées par des espaces.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        g_free(text);
        return NULL;
    }

    // Count tokens
    gchar **tokens = g_strsplit_set(text, " \t\n\r,;", -1);
    size_t token_count = 0;
    for (int i = 0; tokens[i] != NULL; i++) {
        if (strlen(g_strstrip(tokens[i])) > 0) {
            token_count++;
        }
    }

    if (token_count == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(
            GTK_WINDOW(parent),
            GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur: Aucune donnée valide trouvée.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        g_strfreev(tokens);
        g_free(text);
        return NULL;
    }

    void *data = NULL;
    *count = token_count;

    // Parse based on type
    if (g_strcmp0(type, "Entiers (Int)") == 0) {
        *element_size = sizeof(int);
        data = malloc(token_count * sizeof(int));
        int *int_data = (int *)data;
        size_t idx = 0;

        for (int i = 0; tokens[i] != NULL && idx < token_count; i++) {
            gchar *trimmed = g_strstrip(tokens[i]);
            if (strlen(trimmed) > 0) {
                char *endptr;
                long val = strtol(trimmed, &endptr, 10);
                if (*endptr != '\0') {
                    GtkWidget *dialog = gtk_message_dialog_new(
                        GTK_WINDOW(parent),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_OK,
                        "Erreur: '%s' n'est pas un entier valide.", trimmed);
                    gtk_dialog_run(GTK_DIALOG(dialog));
                    gtk_widget_destroy(dialog);
                    free(data);
                    g_strfreev(tokens);
                    g_free(text);
                    return NULL;
                }
                int_data[idx++] = (int)val;
            }
        }
    } else if (g_strcmp0(type, "Reels (Float)") == 0) {
        *element_size = sizeof(float);
        data = malloc(token_count * sizeof(float));
        float *float_data = (float *)data;
        size_t idx = 0;

        for (int i = 0; tokens[i] != NULL && idx < token_count; i++) {
            gchar *trimmed = g_strstrip(tokens[i]);
            if (strlen(trimmed) > 0) {
                char *endptr;
                float val = strtof(trimmed, &endptr);
                if (*endptr != '\0') {
                    GtkWidget *dialog = gtk_message_dialog_new(
                        GTK_WINDOW(parent),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_OK,
                        "Erreur: '%s' n'est pas un nombre réel valide.", trimmed);
                    gtk_dialog_run(GTK_DIALOG(dialog));
                    gtk_widget_destroy(dialog);
                    free(data);
                    g_strfreev(tokens);
                    g_free(text);
                    return NULL;
                }
                float_data[idx++] = val;
            }
        }
    } else if (g_strcmp0(type, "Caracteres (Char)") == 0) {
        *element_size = sizeof(char);
        data = malloc(token_count * sizeof(char));
        char *char_data = (char *)data;
        size_t idx = 0;

        for (int i = 0; tokens[i] != NULL && idx < token_count; i++) {
            gchar *trimmed = g_strstrip(tokens[i]);
            if (strlen(trimmed) > 0) {
                if (strlen(trimmed) > 1) {
                    GtkWidget *dialog = gtk_message_dialog_new(
                        GTK_WINDOW(parent),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_OK,
                        "Erreur: '%s' n'est pas un caractère unique.", trimmed);
                    gtk_dialog_run(GTK_DIALOG(dialog));
                    gtk_widget_destroy(dialog);
                    free(data);
                    g_strfreev(tokens);
                    g_free(text);
                    return NULL;
                }
                char_data[idx++] = trimmed[0];
            }
        }
    } else if (g_strcmp0(type, "Chaines de Caracteres") == 0) {
        *element_size = sizeof(char *);
        data = malloc(token_count * sizeof(char *));
        char **string_data = (char **)data;
        size_t idx = 0;

        for (int i = 0; tokens[i] != NULL && idx < token_count; i++) {
            gchar *trimmed = g_strstrip(tokens[i]);
            if (strlen(trimmed) > 0) {
                string_data[idx] = malloc(strlen(trimmed) + 1);
                strcpy(string_data[idx], trimmed);
                idx++;
            }
        }
    }

    g_strfreev(tokens);
    g_free(text);
    return data;
}

static void on_single_sort_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->size_input || !app_data->type_combo) return;

    app_data->is_single_sort_mode = 1;
    const gchar *method_name = g_object_get_data(G_OBJECT(widget), "method-name");

    // 1. Lire les parametres
    const gchar *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    if (!type) type = "Entiers (Int)";

    // 2. Preparer les donnees (aleatoires ou manuelles)
    if (app_data->initial_data_ptr) free_data(app_data->initial_data_ptr, app_data->current_N, app_data->current_type);
    app_data->current_type = type;

    int (*compare_func)(const void *, const void *);
    void *original_data = NULL;

    // Check input source: manual or random
    if (app_data->input_source == 1) {
        // Manual input mode
        size_t manual_count = 0;
        original_data = parse_manual_input(
            gtk_widget_get_toplevel(widget),
            GTK_TEXT_VIEW(app_data->manual_input_view),
            type,
            &manual_count,
            &app_data->element_size
        );

        if (!original_data) {
            return; // Error already displayed by parse_manual_input
        }

        app_data->current_N = manual_count;

        // Get compare function for the type
        get_type_info(type, &app_data->element_size, &compare_func);
    } else {
        // Random generation mode
        app_data->current_N = gtk_spin_button_get_value_as_int(app_data->size_input);
        original_data = generate_random_data(app_data->current_N, app_data->current_type, &app_data->element_size, &compare_func);
    }

    app_data->initial_data_ptr = original_data;

    // Copie pour le tri (necessaire si l'on veut conserver l'original)
    size_t total_size = app_data->current_N * app_data->element_size;
    void *data_copy = malloc(total_size);
    memcpy(data_copy, original_data, total_size);

    // Validation de l'entree
    if (app_data->current_N <= 0 || app_data->current_N > MAX_N) {
        GtkWidget *dialog = gtk_message_dialog_new(
            GTK_WINDOW(gtk_widget_get_toplevel(widget)),
            GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur: La taille N doit etre entre 1 et %d.", MAX_N);
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    SortFunction sort_func = NULL;
    if (g_strcmp0(method_name, "Tri a Bulles") == 0) sort_func = bubble_sort;
    else if (g_strcmp0(method_name, "Tri par Insertion") == 0) sort_func = insertion_sort;
    else if (g_strcmp0(method_name, "Tri Shell") == 0) sort_func = shell_sort;
    else if (g_strcmp0(method_name, "Tri Rapide") == 0) sort_func = quick_sort;

    // 3. Mesurer le temps (et simuler le tri) - Temps en Secondes
    double time_spent = measure_time(sort_func, data_copy, app_data->current_N, app_data->element_size, compare_func);

    // Conversion en Nanosecondes pour l'affichage precis
    double time_ns = time_spent * 1e9;
    double time_ms = time_spent * 1e3;

    // Apres le tri simule, nous trions reellement la copie pour l'affichage
    qsort(data_copy, app_data->current_N, app_data->element_size, compare_func);


    // 4. Afficher les resultats
    GString *output = g_string_new("");
    g_string_append_printf(output, "--- Resultats du Tri Simple (%s) ---\n\n", method_name);
    g_string_append_printf(output, "Taille N: %lu\n", app_data->current_N);
    g_string_append_printf(output, "Temps d'execution: %.0f ns (%.4f ms)\n\n", time_ns, time_ms);

    // Afficher le tableau non trie (original)
    display_array_in_view(GTK_WIDGET(app_data->unsorted_view), original_data, app_data->current_N, app_data->element_size, app_data->current_type, "Tableau Non Trie");

    // Afficher le tableau trie (copie triee)
    display_array_in_view(GTK_WIDGET(app_data->sorted_view), data_copy, app_data->current_N, app_data->element_size, app_data->current_type, output->str);

    free(data_copy); // Liberer la copie triee
}

static void on_comparison_execute_current_n_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return; // Protection contre null

    app_data->is_single_sort_mode = 0; // Mode Comparaison

    app_data->current_N = gtk_spin_button_get_value_as_int(app_data->size_input);
    const gchar *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    if (!type) type = "Entiers (Int)";

    if (app_data->initial_data_ptr) free_data(app_data->initial_data_ptr, app_data->current_N, app_data->current_type);
    app_data->current_type = type;

    int (*compare_func)(const void *, const void *);

    void *original_data = generate_random_data(app_data->current_N, app_data->current_type, &app_data->element_size, &compare_func);
    app_data->initial_data_ptr = original_data;

    SortFunction sort_funcs[] = {bubble_sort, insertion_sort, shell_sort, quick_sort};
    int num_methods = sizeof(sort_funcs) / sizeof(sort_funcs[0]);

    // Preparer les donnees pour le graphique
    for (int i = 0; i < num_methods; i++) {
        size_t total_size = app_data->current_N * app_data->element_size;
        void *data_copy = malloc(total_size);
        memcpy(data_copy, original_data, total_size);

        double time_spent = measure_time(sort_funcs[i], data_copy, app_data->current_N, app_data->element_size, compare_func);
        app_data->comparison_times[i][0] = time_spent;

        free(data_copy);
    }

    app_data->N_initial = app_data->current_N;
    app_data->is_single_sort_mode = 0;

    // Creer la fenetre qui combine statistiques + graphique
    create_curve_window(app_data->parent_window, app_data);

    // Mettre a jour la vue non triee
    display_array_in_view(GTK_WIDGET(app_data->unsorted_view), (const void *)original_data, app_data->current_N, app_data->element_size, app_data->current_type, "Tableau Non Trie (Aleatoire)");

    // Mettre a jour la vue triee avec un message de confirmation
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->sorted_view);
    gtk_text_buffer_set_text(buffer, "Comparaison terminee. Voir la boite de dialogue pour les temps. Le tableau non trie est affiche a gauche.", -1);
}

static void on_comparison_calculate_for_curve_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;

    app_data->N_initial = gtk_spin_button_get_value_as_int(app_data->size_input);
    int start_N = app_data->N_initial;

    // Pas de limites artificielles - on respecte l'entree utilisateur
    if (start_N < 5) start_N = 5; // Minimum 5 pour avoir au moins 1 par point si possible, sinon ca arrondira

    int N_values[5];
    for (int i = 0; i < 5; i++) {
        // Points a 20%, 40%, 60%, 80%, 100% de la valeur entree
        N_values[i] = (int)((long long)start_N * (i + 1) / 5);
        if (N_values[i] <= 0) N_values[i] = 1;
    }

    SortFunction sort_funcs[] = {bubble_sort, insertion_sort, shell_sort, quick_sort};
    int num_methods = sizeof(sort_funcs) / sizeof(sort_funcs[0]);

    const gchar *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    if (!type) type = "Entiers (Int)";

    size_t element_size;
    int (*compare_func)(const void *, const void *);
    get_type_info(type, &element_size, &compare_func);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->sorted_view);

    for (int j = 0; j < 5; j++) {
        int N = N_values[j];

        // Afficher la progression
        gchar *progress_msg = g_strdup_printf("Calcul Point %d/5 (N=%d)...", j + 1, N);
        gtk_text_buffer_set_text(buffer, progress_msg, -1);
        g_free(progress_msg);

        // Forcer le rafraichissement de l'UI
        while (gtk_events_pending()) gtk_main_iteration_do(FALSE);

        void *original_data = generate_random_data(N, type, &element_size, &compare_func);
        size_t total_size = N * element_size;

        for (int i = 0; i < num_methods; i++) {
            // Limite tres basse pour bubble et insertion (O(n2)) SEULEMENT si tres grand
            int actual_N = N;
            // On garde une protection anti-freeze uniquement pour les nombres enormes
             if ((i == 0 || i == 1) && N > 50000) {
                actual_N = 50000;
            }

            void *data_copy = malloc(actual_N * element_size);
            memcpy(data_copy, original_data, actual_N * element_size);

            double time_spent = measure_time(sort_funcs[i], data_copy, actual_N, element_size, compare_func);

            // Extrapoler si necessaire
            if (actual_N < N) {
                double factor = (double)((double)N * N) / (double)((double)actual_N * actual_N);
                time_spent = time_spent * factor;
            }

            app_data->comparison_times[i][j] = time_spent * 1000.0;

            free(data_copy);

            // Traiter les evenements GTK apres chaque algo
            while (gtk_events_pending()) gtk_main_iteration_do(FALSE);
        }
        free_data(original_data, N, type);
    }

    gtk_text_buffer_set_text(buffer, "Calcul termine! Cliquez sur le bouton pour voir les courbes.", -1);

    app_data->is_single_sort_mode = 0;
    app_data->N_initial = start_N;
}

static void on_show_curve_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->parent_window) return;

    // Calculer d'abord
    on_comparison_calculate_for_curve_clicked(widget, data);

    // Afficher si les donnees sont pretes et parent existe
    if (app_data->comparison_times[0][0] > 0.0 && GTK_IS_WIDGET(app_data->parent_window)) {
        create_curve_window(app_data->parent_window, app_data);
    }
}

static void on_input_source_toggled(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))) {
        const gchar *label = gtk_button_get_label(GTK_BUTTON(widget));

        if (g_strcmp0(label, "Generation Aleatoire") == 0 || g_strcmp0(label, "Aleatoire") == 0) {
            app_data->input_source = 0;
            gtk_widget_show(GTK_WIDGET(app_data->size_input));
            gtk_widget_show(app_data->random_control_box);
            if (app_data->manual_control_box) gtk_widget_hide(app_data->manual_control_box);

        } else if (g_strcmp0(label, "Saisie Manuelle") == 0 || g_strcmp0(label, "Manuelle") == 0) {
            app_data->input_source = 1;
            gtk_widget_hide(GTK_WIDGET(app_data->size_input));
            gtk_widget_hide(app_data->random_control_box);
            if (app_data->manual_control_box) gtk_widget_show(app_data->manual_control_box);
        }
    }
}

// Callback pour reinitialiser l'affichage
static void on_reinitialize_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;

    // Vider les zones de texte
    GtkTextBuffer *unsorted_buffer = gtk_text_view_get_buffer(app_data->unsorted_view);
    GtkTextBuffer *sorted_buffer = gtk_text_view_get_buffer(app_data->sorted_view);

    gtk_text_buffer_set_text(unsorted_buffer, "", -1);
    gtk_text_buffer_set_text(sorted_buffer, "", -1);

    // Reinitialiser les donnees de comparaison
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            app_data->comparison_times[i][j] = 0.0;
        }
    }

    // Reinitialiser la taille
    gtk_spin_button_set_value(app_data->size_input, 1000);
}


// --- [TABLEAUX] --- Fonctions de Dessin (Courbes) ---

static gboolean draw_callback(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppData *app_data = (AppData *)data;
    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);

    double max_time = 0.0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            if (app_data->comparison_times[i][j] > max_time) {
                max_time = app_data->comparison_times[i][j];
            }
        }
    }

    // Fond blanc
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    if (max_time == 0.0) {
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 14);
        cairo_move_to(cr, width / 2 - 150, height / 2);
        cairo_show_text(cr, "Aucune donnee disponible. Lancez une comparaison.");
        return TRUE;
    }

    max_time *= 1.15;

    double padding_left = 80.0;
    double padding_right = 150.0;
    double padding_top = 40.0;
    double padding_bottom = 60.0;
    double graph_width = width - padding_left - padding_right;
    double graph_height = height - padding_top - padding_bottom;

    // Titre du graphique
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 16);
    cairo_move_to(cr, width / 2 - 120, 25);
    cairo_show_text(cr, "Comparaison des Algorithmes de Tri");

    // Axes avec style ameliore
    cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
    cairo_set_line_width(cr, 2.0);

    // Axe Y
    cairo_move_to(cr, padding_left, height - padding_bottom);
    cairo_line_to(cr, padding_left, padding_top);
    cairo_stroke(cr);

    // Axe X
    cairo_move_to(cr, padding_left, height - padding_bottom);
    cairo_line_to(cr, width - padding_right, height - padding_bottom);
    cairo_stroke(cr);

    // Etiquette Y
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11);
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_move_to(cr, 10, padding_top + graph_height / 2);
    cairo_show_text(cr, "Temps (ms)");

    // Graduations Y et grille
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10);
    for (int i = 0; i <= 5; i++) {
        double y = height - padding_bottom - (i * graph_height / 5.0);
        double time_val = max_time * i / 5.0;

        // Tick mark
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, padding_left - 5, y);
        cairo_line_to(cr, padding_left, y);
        cairo_stroke(cr);

        // Valeur
        gchar *label = g_strdup_printf("%.1f", time_val);
        cairo_move_to(cr, padding_left - 50, y + 4);
        cairo_show_text(cr, label);
        g_free(label);

        // Grille horizontale
        if (i > 0) {
            cairo_set_source_rgba(cr, 0.8, 0.8, 0.8, 0.5);
            cairo_set_line_width(cr, 1.0);
            double dashes[] = {4.0, 4.0};
            cairo_set_dash(cr, dashes, 2, 0);
            cairo_move_to(cr, padding_left, y);
            cairo_line_to(cr, width - padding_right, y);
            cairo_stroke(cr);
            cairo_set_dash(cr, NULL, 0, 0);
        }
    }

    // Etiquette X
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11);
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_move_to(cr, width / 2 - 80, height - 10);
    cairo_show_text(cr, "Taille du Tableau (N)");

    // Graduations X
    int N_values_displayed[5];
    for (int i = 0; i < 5; i++) {
         N_values_displayed[i] = (int)((long long)app_data->N_initial * (i + 1) / 5);
         if (N_values_displayed[i] <= 0) N_values_displayed[i] = 1;
    }

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10);
    for (int i = 0; i < 5; i++) {
        double x = padding_left + (i + 1) * graph_width / 5.0;

        // Tick mark
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, x, height - padding_bottom);
        cairo_line_to(cr, x, height - padding_bottom + 5);
        cairo_stroke(cr);

        // Valeur
        gchar *label;
        if (N_values_displayed[i] >= 1000000) {
            label = g_strdup_printf("%.1fM", N_values_displayed[i] / 1000000.0);
        } else if (N_values_displayed[i] >= 1000) {
            label = g_strdup_printf("%dk", N_values_displayed[i] / 1000);
        } else {
            label = g_strdup_printf("%d", N_values_displayed[i]);
        }
        cairo_move_to(cr, x - 15, height - padding_bottom + 20);
        cairo_show_text(cr, label);
        g_free(label);
    }

    // Dessiner les courbes lisses avec Bezier
    for (int i = 0; i < 4; i++) {
        GdkRGBA color = GRAPH_COLORS[i][0];

        // Calculer les points
        double points_x[5], points_y[5];
        for (int j = 0; j < 5; j++) {
            points_x[j] = padding_left + (j + 1) * graph_width / 5.0;
            double time_val = app_data->comparison_times[i][j];
            points_y[j] = height - padding_bottom - (time_val / max_time * graph_height);
        }

        // Dessiner une courbe lisse avec Bezier
        cairo_set_source_rgba(cr, color.red, color.green, color.blue, 0.85);
        cairo_set_line_width(cr, 3.5);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

        // Commencer au premier point
        cairo_move_to(cr, points_x[0], points_y[0]);

        // Dessiner des courbes Bezier entre les points
        for (int j = 0; j < 4; j++) {
            double x0 = points_x[j];
            double y0 = points_y[j];
            double x1 = points_x[j + 1];
            double y1 = points_y[j + 1];

            // Points de contré´le pour courbe lisse
            double tension = 0.3;
            double dx = (x1 - x0) * tension;

            // Point de contré´le 1 (apré¨s le point actuel)
            double cp1x = x0 + dx;
            double cp1y = y0;

            // Point de contré´le 2 (avant le point suivant)
            double cp2x = x1 - dx;
            double cp2y = y1;

            cairo_curve_to(cr, cp1x, cp1y, cp2x, cp2y, x1, y1);
        }
        cairo_stroke(cr);

        // Ombre sous la courbe (effet de profondeur)
        cairo_set_source_rgba(cr, color.red * 0.3, color.green * 0.3, color.blue * 0.3, 0.15);
        cairo_move_to(cr, points_x[0], points_y[0]);
        for (int j = 0; j < 4; j++) {
            double x0 = points_x[j];
            double y0 = points_y[j];
            double x1 = points_x[j + 1];
            double y1 = points_y[j + 1];
            double tension = 0.3;
            double dx = (x1 - x0) * tension;
            cairo_curve_to(cr, x0 + dx, y0, x1 - dx, y1, x1, y1);
        }
        cairo_line_to(cr, points_x[4], height - padding_bottom);
        cairo_line_to(cr, points_x[0], height - padding_bottom);
        cairo_close_path(cr);
        cairo_fill(cr);

        // Dessiner les points avec effet 3D
        for (int j = 0; j < 5; j++) {
            double x = points_x[j];
            double y = points_y[j];
            double time_val = app_data->comparison_times[i][j];

            // Ombre du point
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.2);
            cairo_arc(cr, x + 2, y + 2, 7.0, 0, 2 * M_PI);
            cairo_fill(cr);

            // Cercle exté©rieur coloré©
            cairo_set_source_rgba(cr, color.red, color.green, color.blue, 1.0);
            cairo_arc(cr, x, y, 7.0, 0, 2 * M_PI);
            cairo_fill(cr);

            // Cercle inté©rieur plus clair (effet brillant)
            cairo_set_source_rgba(cr,
                fmin(1.0, color.red + 0.3),
                fmin(1.0, color.green + 0.3),
                fmin(1.0, color.blue + 0.3), 1.0);
            cairo_arc(cr, x - 1, y - 1, 3.5, 0, 2 * M_PI);
            cairo_fill(cr);

            // Valeur au-dessus du point avec fond
            gchar *val_label = g_strdup_printf("%.1f ms", time_val);

            // Fond de l'é©tiquette
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.85);
            cairo_rectangle(cr, x - 20, y - 25, 45, 14);
            cairo_fill(cr);

            // Texte de la valeur
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9);
            cairo_move_to(cr, x - 18, y - 14);
            cairo_show_text(cr, val_label);
            g_free(val_label);
        }
    }

    // Legende amelioree
    double legend_x = width - padding_right + 15;
    double legend_y = padding_top + 20;

    cairo_set_source_rgba(cr, 0.95, 0.95, 0.95, 0.9);
    cairo_rectangle(cr, legend_x - 5, legend_y - 15, 130, 110);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.7, 0.7, 0.7);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, legend_x - 5, legend_y - 15, 130, 110);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 10);
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_move_to(cr, legend_x + 25, legend_y);
    cairo_show_text(cr, "LEGENDE");

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    for (int i = 0; i < 4; i++) {
        GdkRGBA color = GRAPH_COLORS[i][0];
        double y_pos = legend_y + 20 + i * 22;

        // Rectangle de couleur
        cairo_set_source_rgb(cr, color.red, color.green, color.blue);
        cairo_rectangle(cr, legend_x, y_pos, 18, 12);
        cairo_fill(cr);

        // Nom de l'algorithme
        cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
        cairo_set_font_size(cr, 10);
        cairo_move_to(cr, legend_x + 25, y_pos + 10);
        cairo_show_text(cr, METHOD_NAMES[i]);
    }

    return TRUE;
}



// --- [TABLEAUX] --- Nouveaux Callbacks pour Generation et Insertion Manuelle ---

static void on_array_generate_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    int N = gtk_spin_button_get_value_as_int(app_data->size_input);
    const gchar *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    if (!type) type = "Entiers (Int)";

    size_t element_size;
    int (*compare_func)(const void *, const void *);
    
    // Generate data
    void *generated_data = generate_random_data(N, type, &element_size, &compare_func);
    
    // Update basic view (unsorted)
    // Note: In random mode, unsorted view is used to show the data to be sorted
    display_array_in_view(GTK_WIDGET(app_data->unsorted_view), generated_data, N, element_size, type, "Donnees Generees Aleatoirement");
    
    // Store as initial data
    if (app_data->initial_data_ptr) {
        free_data(app_data->initial_data_ptr, app_data->current_N, app_data->current_type);
    }
    app_data->initial_data_ptr = generated_data;
    app_data->current_N = N;
    app_data->current_type = type;
    app_data->element_size = element_size;
}

static void on_array_manual_insert_button_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;
    
    const gchar *type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    if (!type) type = "Entiers (Int)";
    
    char buffer_str[256];
    if (get_value_from_user(gtk_widget_get_toplevel(widget), type, buffer_str)) {
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->manual_input_view));
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buffer, &end);
        
        // Add space if buffer not empty
        if (gtk_text_buffer_get_char_count(buffer) > 0) {
            gtk_text_buffer_insert(buffer, &end, " ", -1);
        }
        
        gtk_text_buffer_insert(buffer, &end, buffer_str, -1);
        
        // Update the display view to show what's being built
        size_t manual_count = 0;
        size_t element_size = 0;
        void *data = parse_manual_input(
            gtk_widget_get_toplevel(widget),
            GTK_TEXT_VIEW(app_data->manual_input_view),
            type,
            &manual_count,
            &element_size
        );
        
        if (data) {
            display_array_in_view(GTK_WIDGET(app_data->unsorted_view), data, manual_count, element_size, type, "Saisie Manuelle en cours...");
            
            // Update initial data ptrs if we were pretending to sort
            if (app_data->initial_data_ptr) free_data(app_data->initial_data_ptr, app_data->current_N, app_data->current_type);
            app_data->initial_data_ptr = data;
            app_data->current_N = manual_count;
            app_data->current_type = type;
            app_data->element_size = element_size;
        }
    }
}

// --- [TABLEAUX] --- Fonctions de Creation de Fenetres (TP1) ---

static void configure_text_view(GtkTextView *view) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(view);
    GtkTextTagTable *tag_table = gtk_text_buffer_get_tag_table(buffer);
    GtkTextTag *center_tag = gtk_text_tag_table_lookup(tag_table, "center");
    if (!center_tag) {
        center_tag = gtk_text_buffer_create_tag(buffer, "center",
                                                         "justification", GTK_JUSTIFY_CENTER,
                                                         NULL);
    }
    gtk_text_view_set_wrap_mode(view, GTK_WRAP_WORD);
    gtk_text_view_set_editable(view, FALSE);
    gtk_widget_set_vexpand(GTK_WIDGET(view), TRUE);

    // Definir une police a chasse fixe (Monospace) pour un alignement "joli"
    PangoFontDescription *font_desc = pango_font_description_from_string("Consolas 10");
    gtk_widget_override_font(GTK_WIDGET(view), font_desc);
    pango_font_description_free(font_desc);
}

static void create_array_window(GtkWidget *parent_window) {
    AppData *app_data = g_new0(AppData, 1);
    app_data->is_single_sort_mode = 1;
    app_data->input_source = 0;
    app_data->parent_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWidget *window = app_data->parent_window;

    // Fenetre principale avec couleur de fond blanche
    gtk_window_set_title(GTK_WINDOW(window), "Analyseur de Tri - Performance & Visualisation");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 800);
    gtk_window_set_transient_for(GTK_WINDOW(window), GTK_WINDOW(parent_window));

    // Couleur de fond blanche
    GdkRGBA white_bg = {0.98, 0.98, 0.98, 1.0};
    gtk_widget_override_background_color(window, GTK_STATE_FLAG_NORMAL, &white_bg);
    gtk_container_set_border_width(GTK_CONTAINER(window), 15);

    GtkWidget *main_paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_container_add(GTK_CONTAINER(window), main_paned);

    // === PANNEAU GAUCHE : Controles avec style moderne ===
    GtkWidget *control_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(control_vbox), 15);
    gtk_widget_set_size_request(control_vbox, 350, -1);

    // Fond du panneau de controle (gris tres clair)
    GdkRGBA control_bg = {0.95, 0.95, 0.96, 1.0};
    gtk_widget_override_background_color(control_vbox, GTK_STATE_FLAG_NORMAL, &control_bg);

    // === TITRE PRINCIPAL ===
    GtkWidget *title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    GdkRGBA title_bg = {0.92, 0.92, 0.94, 1.0};
    gtk_widget_override_background_color(title_box, GTK_STATE_FLAG_NORMAL, &title_bg);
    gtk_container_set_border_width(GTK_CONTAINER(title_box), 15);

    GtkWidget *title_label = gtk_label_new("Parametres de Tri");
    PangoFontDescription *title_font = pango_font_description_from_string("Segoe UI Bold 16");
    gtk_widget_override_font(title_label, title_font);
    pango_font_description_free(title_font);
    GdkRGBA title_color = {0.2, 0.4, 0.6, 1.0}; // Bleu fonce
    gtk_widget_override_color(title_label, GTK_STATE_FLAG_NORMAL, &title_color);
    gtk_box_pack_start(GTK_BOX(title_box), title_label, FALSE, FALSE, 0);

    GtkWidget *subtitle = gtk_label_new("Configuration et execution des algorithmes");
    PangoFontDescription *sub_font = pango_font_description_from_string("Segoe UI 10");
    gtk_widget_override_font(subtitle, sub_font);
    pango_font_description_free(sub_font);
    GdkRGBA sub_color = {0.4, 0.4, 0.45, 1.0};
    gtk_widget_override_color(subtitle, GTK_STATE_FLAG_NORMAL, &sub_color);
    gtk_box_pack_start(GTK_BOX(title_box), subtitle, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(control_vbox), title_box, FALSE, FALSE, 0);

    // === TYPE DE DONNEES ===
    GtkWidget *type_frame = gtk_frame_new(NULL);
    GtkWidget *type_label = gtk_label_new(" Type de Donnees ");
    gtk_frame_set_label_widget(GTK_FRAME(type_frame), type_label);
    GdkRGBA frame_label_color = {0.15, 0.4, 0.6, 1.0}; // Bleu
    gtk_widget_override_color(type_label, GTK_STATE_FLAG_NORMAL, &frame_label_color);
    PangoFontDescription *frame_font = pango_font_description_from_string("Segoe UI Semibold 11");
    gtk_widget_override_font(type_label, frame_font);

    GtkWidget *type_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Entiers (Int)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Reels (Float)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Caracteres (Char)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Chaines de Caracteres");
    gtk_combo_box_set_active(GTK_COMBO_BOX(type_combo), 0);
    gtk_container_set_border_width(GTK_CONTAINER(type_frame), 5);
    gtk_container_add(GTK_CONTAINER(type_frame), type_combo);
    gtk_box_pack_start(GTK_BOX(control_vbox), type_frame, FALSE, FALSE, 0);
    app_data->type_combo = GTK_COMBO_BOX_TEXT(type_combo);

    // === SOURCE DES DONNEES ===
    GtkWidget *source_frame = gtk_frame_new(NULL);
    GtkWidget *source_label = gtk_label_new(" Source des Donnees ");
    gtk_frame_set_label_widget(GTK_FRAME(source_frame), source_label);
    gtk_widget_override_color(source_label, GTK_STATE_FLAG_NORMAL, &frame_label_color);
    gtk_widget_override_font(source_label, frame_font);

    GtkWidget *source_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(source_vbox), 12);
    GdkRGBA source_bg = {0.97, 0.97, 0.98, 1.0};
    gtk_widget_override_background_color(source_vbox, GTK_STATE_FLAG_NORMAL, &source_bg);
    gtk_container_add(GTK_CONTAINER(source_frame), source_vbox);

    GtkWidget *radio_random = gtk_radio_button_new_with_label(NULL, "Generation Aleatoire");
    GtkWidget *radio_manual = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_random), "Saisie Manuelle");
    GdkRGBA radio_color = {0.2, 0.2, 0.25, 1.0};
    gtk_widget_override_color(radio_random, GTK_STATE_FLAG_NORMAL, &radio_color);
    gtk_widget_override_color(radio_manual, GTK_STATE_FLAG_NORMAL, &radio_color);

    g_signal_connect(radio_random, "toggled", G_CALLBACK(on_input_source_toggled), app_data);
    g_signal_connect(radio_manual, "toggled", G_CALLBACK(on_input_source_toggled), app_data);

    gtk_box_pack_start(GTK_BOX(source_vbox), radio_random, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(source_vbox), radio_manual, FALSE, FALSE, 0);

    // Controle de taille N
    GtkWidget *random_control_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(source_vbox), random_control_box, FALSE, FALSE, 5);

    GtkWidget *size_label = gtk_label_new("Taille N:");
    gtk_widget_override_color(size_label, GTK_STATE_FLAG_NORMAL, &radio_color);
    GtkWidget *size_input = gtk_spin_button_new_with_range(10, 50000, 100);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(size_input), 1000);
    gtk_box_pack_start(GTK_BOX(random_control_box), size_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(random_control_box), size_input, TRUE, TRUE, 0);
    
    GtkWidget *btn_gen_val = gtk_button_new_with_label("Generer");
    g_signal_connect(btn_gen_val, "clicked", G_CALLBACK(on_array_generate_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(random_control_box), btn_gen_val, FALSE, FALSE, 0);
    
    app_data->size_input = GTK_SPIN_BUTTON(size_input);
    app_data->random_control_box = random_control_box;

    // Entree Manuelle (Container)
    GtkWidget *manual_control_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(source_vbox), manual_control_box, FALSE, FALSE, 5);
    app_data->manual_control_box = manual_control_box;
    
    GtkWidget *manual_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(manual_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(manual_scrolled, -1, 100);
    GtkWidget *manual_input_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(manual_input_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(manual_scrolled), manual_input_view);
    
    // DO NOT PACK manual_scrolled into the box - keep it hidden but existing
    // gtk_box_pack_start(GTK_BOX(manual_control_box), manual_scrolled, TRUE, TRUE, 0);
    
    GtkWidget *btn_manual_insert = gtk_button_new_with_label("Inserer Valeur");
    gtk_widget_set_tooltip_text(btn_manual_insert, "Ajouter une valeur manuellement via une boite de dialogue");
    g_signal_connect(btn_manual_insert, "clicked", G_CALLBACK(on_array_manual_insert_button_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(manual_control_box), btn_manual_insert, FALSE, FALSE, 0);
    
    app_data->manual_input_view = manual_input_view;
    gtk_widget_hide(manual_control_box);

    gtk_box_pack_start(GTK_BOX(control_vbox), source_frame, FALSE, FALSE, 0);
    pango_font_description_free(frame_font);

    // === BOUTONS D'ALGORITHMES ===
    GtkWidget *algo_frame = gtk_frame_new(NULL);
    GtkWidget *algo_label = gtk_label_new(" Algorithmes de Tri ");
    gtk_frame_set_label_widget(GTK_FRAME(algo_frame), algo_label);
    GdkRGBA algo_label_color = {0.1, 0.5, 0.3, 1.0}; // Vert fonce
    gtk_widget_override_color(algo_label, GTK_STATE_FLAG_NORMAL, &algo_label_color);
    PangoFontDescription *algo_font = pango_font_description_from_string("Segoe UI Semibold 11");
    gtk_widget_override_font(algo_label, algo_font);
    pango_font_description_free(algo_font);

    GtkWidget *algo_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(algo_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(algo_grid), 8);
    gtk_container_set_border_width(GTK_CONTAINER(algo_grid), 12);
    gtk_container_add(GTK_CONTAINER(algo_frame), algo_grid);

    const gchar *methods[] = {"Tri a Bulles", "Tri par Insertion", "Tri Shell", "Tri Rapide"};
    GdkRGBA btn_colors[] = {
        {1.0, 0.5, 0.0, 1.0},   // Orange
        {0.0, 0.7, 0.9, 1.0},   // Cyan
        {1.0, 0.8, 0.0, 1.0},   // Jaune
        {0.2, 0.8, 0.4, 1.0}    // Vert
    };

    for (int i = 0; i < 4; i++) {
        GtkWidget *btn = gtk_button_new_with_label(methods[i]);
        g_object_set_data(G_OBJECT(btn), "method-name", (gpointer)methods[i]);
        g_signal_connect(btn, "clicked", G_CALLBACK(on_single_sort_clicked), app_data);
        gtk_widget_set_hexpand(btn, TRUE);
        gtk_widget_set_size_request(btn, -1, 45);
        gtk_widget_override_background_color(btn, GTK_STATE_FLAG_NORMAL, &btn_colors[i]);

        PangoFontDescription *btn_font = pango_font_description_from_string("Segoe UI Semibold 11");
        gtk_widget_override_font(btn, btn_font);
        pango_font_description_free(btn_font);

        GdkRGBA btn_text = {0.0, 0.0, 0.0, 1.0};
        gtk_widget_override_color(btn, GTK_STATE_FLAG_NORMAL, &btn_text);

        gtk_grid_attach(GTK_GRID(algo_grid), btn, 0, i, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(control_vbox), algo_frame, FALSE, FALSE, 0);

    // === BOUTON DE COMPARAISON ===
    GtkWidget *compare_frame = gtk_frame_new(NULL);
    GtkWidget *compare_label = gtk_label_new(" Analyse Comparative ");
    gtk_frame_set_label_widget(GTK_FRAME(compare_frame), compare_label);
    GdkRGBA compare_color = {0.5, 0.2, 0.5, 1.0}; // Violet fonce
    gtk_widget_override_color(compare_label, GTK_STATE_FLAG_NORMAL, &compare_color);
    PangoFontDescription *compare_font = pango_font_description_from_string("Segoe UI Semibold 11");
    gtk_widget_override_font(compare_label, compare_font);
    pango_font_description_free(compare_font);

    GtkWidget *compare_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(compare_vbox), 12);
    gtk_container_add(GTK_CONTAINER(compare_frame), compare_vbox);

    GtkWidget *btn_show_curve = gtk_button_new_with_label("AFFICHER LES COURBES");
    gtk_widget_set_size_request(btn_show_curve, -1, 55);
    GdkRGBA curve_btn_bg = {0.6, 0.2, 0.8, 1.0}; // Violet
    gtk_widget_override_background_color(btn_show_curve, GTK_STATE_FLAG_NORMAL, &curve_btn_bg);
    GdkRGBA curve_btn_text = {0.0, 0.0, 0.0, 1.0}; // Noir pour meilleure lisibilite
    gtk_widget_override_color(btn_show_curve, GTK_STATE_FLAG_NORMAL, &curve_btn_text);
    PangoFontDescription *curve_font = pango_font_description_from_string("Segoe UI Bold 12");
    gtk_widget_override_font(btn_show_curve, curve_font);
    pango_font_description_free(curve_font);
    g_signal_connect(btn_show_curve, "clicked", G_CALLBACK(on_show_curve_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(compare_vbox), btn_show_curve, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(control_vbox), compare_frame, FALSE, FALSE, 0);

    // === BOUTONS DE NAVIGATION ===
    GtkWidget *nav_frame = gtk_frame_new(NULL);
    GtkWidget *nav_label = gtk_label_new(" Navigation ");
    gtk_frame_set_label_widget(GTK_FRAME(nav_frame), nav_label);
    GdkRGBA nav_label_color = {0.3, 0.3, 0.35, 1.0};
    gtk_widget_override_color(nav_label, GTK_STATE_FLAG_NORMAL, &nav_label_color);
    PangoFontDescription *nav_font = pango_font_description_from_string("Segoe UI Semibold 10");
    gtk_widget_override_font(nav_label, nav_font);
    pango_font_description_free(nav_font);

    GtkWidget *nav_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(nav_hbox), 10);
    gtk_container_add(GTK_CONTAINER(nav_frame), nav_hbox);

    // Bouton Retour
    GtkWidget *btn_retour = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_retour, 110, 35);
    GdkRGBA retour_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_retour, GTK_STATE_FLAG_NORMAL, &retour_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_retour_label = gtk_bin_get_child(GTK_BIN(btn_retour));
    gtk_widget_override_color(btn_retour_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_retour_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_retour_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_retour_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect_swapped(btn_retour, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    gtk_box_pack_start(GTK_BOX(nav_hbox), btn_retour, TRUE, TRUE, 0);

    // Bouton Redemarrer
    GtkWidget *btn_restart = gtk_button_new_with_label("Reinitialiser");
    gtk_widget_set_size_request(btn_restart, 110, 35);
    GdkRGBA restart_bg = {0.9, 0.7, 0.2, 1.0};
    gtk_widget_override_background_color(btn_restart, GTK_STATE_FLAG_NORMAL, &restart_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_restart_label = gtk_bin_get_child(GTK_BIN(btn_restart));
    gtk_widget_override_color(btn_restart_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_restart_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_restart_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_restart_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_restart, "clicked", G_CALLBACK(on_reinitialize_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(nav_hbox), btn_restart, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(control_vbox), nav_frame, FALSE, FALSE, 0);


    gtk_paned_pack1(GTK_PANED(main_paned), control_vbox, FALSE, FALSE);

    // === PANNEAU DROIT : Affichage des Resultats ===
    GtkWidget *display_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(display_vbox), 15);
    GdkRGBA display_bg = {1.0, 1.0, 1.0, 1.0};
    gtk_widget_override_background_color(display_vbox, GTK_STATE_FLAG_NORMAL, &display_bg);
    gtk_paned_pack2(GTK_PANED(main_paned), display_vbox, TRUE, TRUE);

    // Tableau Non Trie
    GtkWidget *unsorted_frame = gtk_frame_new(NULL);
    GtkWidget *unsorted_label = gtk_label_new(" Donnees Non Triees ");
    gtk_frame_set_label_widget(GTK_FRAME(unsorted_frame), unsorted_label);
    GdkRGBA unsorted_color = {0.15, 0.4, 0.6, 1.0};
    gtk_widget_override_color(unsorted_label, GTK_STATE_FLAG_NORMAL, &unsorted_color);
    PangoFontDescription *unsorted_font = pango_font_description_from_string("Segoe UI Semibold 11");
    gtk_widget_override_font(unsorted_label, unsorted_font);
    pango_font_description_free(unsorted_font);

    GtkWidget *unsorted_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(unsorted_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    GtkWidget *unsorted_view = gtk_text_view_new();
    configure_text_view(GTK_TEXT_VIEW(unsorted_view));
    GdkRGBA text_bg = {0.98, 0.98, 0.99, 1.0};
    gtk_widget_override_background_color(unsorted_view, GTK_STATE_FLAG_NORMAL, &text_bg);
    GdkRGBA text_fg = {0.1, 0.1, 0.15, 1.0};
    gtk_widget_override_color(unsorted_view, GTK_STATE_FLAG_NORMAL, &text_fg);
    gtk_container_add(GTK_CONTAINER(unsorted_scrolled), unsorted_view);
    gtk_container_add(GTK_CONTAINER(unsorted_frame), unsorted_scrolled);
    gtk_box_pack_start(GTK_BOX(display_vbox), unsorted_frame, TRUE, TRUE, 0);
    app_data->unsorted_view = GTK_TEXT_VIEW(unsorted_view);

    // Tableau Trie / Comparaison
    GtkWidget *sorted_frame = gtk_frame_new(NULL);
    GtkWidget *sorted_label = gtk_label_new(" Resultats & Performance ");
    gtk_frame_set_label_widget(GTK_FRAME(sorted_frame), sorted_label);
    GdkRGBA sorted_color = {0.1, 0.5, 0.3, 1.0};
    gtk_widget_override_color(sorted_label, GTK_STATE_FLAG_NORMAL, &sorted_color);
    PangoFontDescription *sorted_font = pango_font_description_from_string("Segoe UI Semibold 11");
    gtk_widget_override_font(sorted_label, sorted_font);
    pango_font_description_free(sorted_font);

    GtkWidget *sorted_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sorted_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    GtkWidget *sorted_view = gtk_text_view_new();
    configure_text_view(GTK_TEXT_VIEW(sorted_view));
    gtk_widget_override_background_color(sorted_view, GTK_STATE_FLAG_NORMAL, &text_bg);
    gtk_widget_override_color(sorted_view, GTK_STATE_FLAG_NORMAL, &text_fg);
    gtk_container_add(GTK_CONTAINER(sorted_scrolled), sorted_view);
    gtk_container_add(GTK_CONTAINER(sorted_frame), sorted_scrolled);
    gtk_box_pack_start(GTK_BOX(display_vbox), sorted_frame, TRUE, TRUE, 0);
    app_data->sorted_view = GTK_TEXT_VIEW(sorted_view);

    // Nettoyage securise a la destruction de la fenetre
    // Utiliser g_object_set_data_full pour gestion automatique
    if (app_data->initial_data_ptr) {
        g_object_set_data_full(G_OBJECT(window), "initial-data",
                               app_data->initial_data_ptr,
                               (GDestroyNotify)g_free);
    }
    g_object_set_data_full(G_OBJECT(window), "app-data", app_data, g_free);

    gtk_widget_show_all(window);

    // FIX: gtk_widget_show_all makes everything visible, including the manual box which should be hidden initially.
    // We force the correct state based on app_data->input_source.
    if (app_data->input_source == 0) {
        if (app_data->manual_control_box) gtk_widget_hide(app_data->manual_control_box);
    } else {
        if (app_data->random_control_box) gtk_widget_hide(app_data->random_control_box);
    }
}

void create_curve_window(GtkWidget *parent_window, AppData *app_data) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Analyse Complete : Courbes et Temps");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 750);
    // Fenetre independante - pas de transient_for pour eviter les crashes
    gtk_window_set_modal(GTK_WINDOW(window), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);
    gtk_widget_override_background_color(window, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);

    // Layout Principal Vertical
    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Layout Horizontal : Graphique a gauche, Stats a droite
    GtkWidget *hpaned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), hpaned, TRUE, TRUE, 0);

    // --- Zone Gauche : Graphique ---
    GtkWidget *graph_frame = gtk_frame_new("Courbes de Performance");
    GtkWidget *drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing_area, 750, -1);
    gtk_container_add(GTK_CONTAINER(graph_frame), drawing_area);
    gtk_paned_pack1(GTK_PANED(hpaned), graph_frame, TRUE, TRUE);

    // --- Zone Droite : Tableau des Valeurs (Temps en Nanosecondes) ---
    GtkWidget *stats_frame = gtk_frame_new("Details des Temps (Nanosecondes)");
    gtk_widget_set_size_request(stats_frame, 350, -1);

    GtkWidget *stats_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(stats_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(stats_frame), stats_scrolled);

    GtkTextView *stats_view = GTK_TEXT_VIEW(gtk_text_view_new());
    gtk_text_view_set_editable(stats_view, FALSE);
    configure_text_view(stats_view); // Utilise la police Monospace
    gtk_container_add(GTK_CONTAINER(stats_scrolled), GTK_WIDGET(stats_view));

    gtk_paned_pack2(GTK_PANED(hpaned), stats_frame, FALSE, FALSE);

    // Preparation des donnees pour l'affichage
    AppData *curve_data = g_new(AppData, 1);
    memcpy(curve_data->comparison_times, app_data->comparison_times, sizeof(app_data->comparison_times));
    curve_data->N_initial = app_data->N_initial;

    // Remplissage du texte des stats avec affichage simple
    GString *stats_str = g_string_new("");
    g_string_append(stats_str, "========================================\n");
    g_string_append(stats_str, "     COMPARATIF DETAILLE DES TRIS      \n");
    g_string_append(stats_str, "========================================\n\n");

    // Afficher uniquement le dernier point (le N entré par l'utilisateur)
    for (int j = 4; j < 5; j++) {
        int current_N = (int)((long long)app_data->N_initial * (j + 1) / 5);
        if (current_N <= 0) current_N = 1;

        g_string_append_printf(stats_str, "--- N = %d elements ---\n", current_N);

        for (int i = 0; i < 4; i++) {
            double time_ms = app_data->comparison_times[i][j];
            double time_ns = time_ms * 1e6; // Conversion ms -> ns

            g_string_append_printf(stats_str, "  %-15s:\n", METHOD_NAMES[i]);
            g_string_append_printf(stats_str, "    %12.0f ns\n", time_ns);
            g_string_append_printf(stats_str, "    %12.4f ms\n", time_ms);
        }
        g_string_append(stats_str, "\n");
    }

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(stats_view);
    gtk_text_buffer_set_text(buffer, stats_str->str, -1);
    g_string_free(stats_str, TRUE);

    // --- Barre de Boutons ---
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(button_box, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 5);

    // Bouton Fermer - utilise hide au lieu de destroy pour eviter les crashes
    GtkWidget *btn_retour = gtk_button_new_with_label("Fermer");
    gtk_widget_set_size_request(btn_retour, 150, 40);
    GdkRGBA close_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_retour, GTK_STATE_FLAG_NORMAL, &close_bg);
    gtk_box_pack_start(GTK_BOX(button_box), btn_retour, FALSE, FALSE, 0);

    // Stocker curve_data avec l'objet window pour gestion automatique
    g_object_set_data_full(G_OBJECT(window), "curve-data", curve_data, g_free);

    g_signal_connect(drawing_area, "draw", G_CALLBACK(draw_callback), curve_data);

    // Callback pour fermer proprement
    g_signal_connect_swapped(btn_retour, "clicked", G_CALLBACK(gtk_widget_destroy), window);

    gtk_widget_show_all(window);
}
// CODE A INSERER APRES create_curve_window (ligne 1354)

// Callback pour dessiner les courbes de performance des listes
static gboolean draw_list_curve_callback(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppData *app_data = (AppData *)data;
    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);

    double max_time = 0.0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            if (app_data->list_comparison_times[i][j] > max_time) {
                max_time = app_data->list_comparison_times[i][j];
            }
        }
    }

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    if (max_time == 0.0) {
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 14);
        cairo_move_to(cr, width / 2 - 150, height / 2);
        cairo_show_text(cr, "Aucune donnee disponible. Lancez une comparaison.");
        return TRUE;
    }

    max_time *= 1.15;

    double padding_left = 80.0;
    double padding_right = 150.0;
    double padding_top = 40.0;
    double padding_bottom = 60.0;
    double graph_width = width - padding_left - padding_right;
    double graph_height = height - padding_top - padding_bottom;

    // Titre
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 16);
    cairo_move_to(cr, width / 2 - 150, 25);
    cairo_show_text(cr, "Comparaison des Algorithmes de Tri - Listes");

    // Axes
    cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
    cairo_set_line_width(cr, 2.0);
    cairo_move_to(cr, padding_left, height - padding_bottom);
    cairo_line_to(cr, padding_left, padding_top);
    cairo_stroke(cr);
    cairo_move_to(cr, padding_left, height - padding_bottom);
    cairo_line_to(cr, width - padding_right, height - padding_bottom);
    cairo_stroke(cr);

    // Etiquettes
    cairo_set_font_size(cr, 11);
    cairo_move_to(cr, 10, padding_top + graph_height / 2);
    cairo_show_text(cr, "Temps (ms)");
    cairo_move_to(cr, width / 2 - 80, height - 10);
    cairo_show_text(cr, "Taille de la Liste (N)");

    // Graduations Y
    cairo_set_font_size(cr, 10);
    for (int i = 0; i <= 5; i++) {
        double y = height - padding_bottom - (i * graph_height / 5.0);
        double time_val = max_time * i / 5.0;

        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, padding_left - 5, y);
        cairo_line_to(cr, padding_left, y);
        cairo_stroke(cr);

        gchar *label = g_strdup_printf("%.1f", time_val);
        cairo_move_to(cr, padding_left - 50, y + 4);
        cairo_show_text(cr, label);
        g_free(label);

        if (i > 0) {
            cairo_set_source_rgba(cr, 0.8, 0.8, 0.8, 0.5);
            cairo_set_line_width(cr, 1.0);
            double dashes[] = {4.0, 4.0};
            cairo_set_dash(cr, dashes, 2, 0);
            cairo_move_to(cr, padding_left, y);
            cairo_line_to(cr, width - padding_right, y);
            cairo_stroke(cr);
            cairo_set_dash(cr, NULL, 0, 0);
        }
    }

    // Graduations X
    int N_values[5];
    for (int i = 0; i < 5; i++) N_values[i] = app_data->list_N_initial * (i + 1);

    for (int i = 0; i < 5; i++) {
        double x = padding_left + (i + 1) * graph_width / 5.0;

        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, x, height - padding_bottom);
        cairo_line_to(cr, x, height - padding_bottom + 5);
        cairo_stroke(cr);

        gchar *label = g_strdup_printf("%d", N_values[i]);
        cairo_move_to(cr, x - 15, height - padding_bottom + 20);
        cairo_show_text(cr, label);
        g_free(label);
    }

    // Dessiner les courbes
    for (int i = 0; i < 4; i++) {
        GdkRGBA color = GRAPH_COLORS[i][0];

        double points_x[5], points_y[5];
        for (int j = 0; j < 5; j++) {
            points_x[j] = padding_left + (j + 1) * graph_width / 5.0;
            double time_val = app_data->list_comparison_times[i][j];
            points_y[j] = height - padding_bottom - (time_val / max_time) * graph_height;
        }

        // Ligne
        cairo_set_source_rgb(cr, color.red, color.green, color.blue);
        cairo_set_line_width(cr, 3.0);
        cairo_move_to(cr, points_x[0], points_y[0]);
        for (int j = 1; j < 5; j++) {
            cairo_line_to(cr, points_x[j], points_y[j]);
        }
        cairo_stroke(cr);

        // Points
        for (int j = 0; j < 5; j++) {
            cairo_arc(cr, points_x[j], points_y[j], 5, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    // Legende
    double legend_x = width - padding_right + 10;
    double legend_y = padding_top;

    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_set_font_size(cr, 12);
    cairo_move_to(cr, legend_x, legend_y);
    cairo_show_text(cr, "Algorithmes:");

    for (int i = 0; i < 4; i++) {
        GdkRGBA color = GRAPH_COLORS[i][0];
        double y_pos = legend_y + 20 + i * 22;

        cairo_set_source_rgb(cr, color.red, color.green, color.blue);
        cairo_rectangle(cr, legend_x, y_pos, 18, 12);
        cairo_fill(cr);

        cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
        cairo_set_font_size(cr, 10);
        cairo_move_to(cr, legend_x + 25, y_pos + 10);
        cairo_show_text(cr, LIST_METHOD_NAMES[i]);
    }

    return TRUE;
}

// Fenetre de courbes pour les listes
void create_list_curve_window(GtkWidget *parent_window, AppData *app_data, const gchar *report_text) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Analyse Listes : Courbes de Performance");
    gtk_window_set_default_size(GTK_WINDOW(window), 1300, 750);
    gtk_window_set_modal(GTK_WINDOW(window), FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);
    gtk_widget_override_background_color(window, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Contenu principal (HBox)
    GtkWidget *content_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), content_hbox, TRUE, TRUE, 0);

    // Partie Gauche : Courbes
    GtkWidget *frame_curves = gtk_frame_new(" Courbes de Performance ");
    gtk_box_pack_start(GTK_BOX(content_hbox), frame_curves, TRUE, TRUE, 0);

    GtkWidget *drawing_area = gtk_drawing_area_new();
    gtk_container_add(GTK_CONTAINER(frame_curves), drawing_area);

    // Partie Droite : Details (Separateur + TextView)
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_box_pack_start(GTK_BOX(content_hbox), separator, FALSE, FALSE, 5);

    GtkWidget *frame_details = gtk_frame_new(" Details des Temps (Nanosecondes) ");
    gtk_widget_set_size_request(frame_details, 350, -1);
    gtk_box_pack_start(GTK_BOX(content_hbox), frame_details, FALSE, FALSE, 0);

    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(frame_details), scrolled_window);

    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_view), TRUE);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    if (report_text) {
        gtk_text_buffer_set_text(buffer, report_text, -1);
    }
    gtk_container_add(GTK_CONTAINER(scrolled_window), text_view);

    // Bouton Fermer
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(button_box, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 5);

    GtkWidget *btn_close = gtk_button_new_with_label("Fermer");
    gtk_widget_set_size_request(btn_close, 150, 40);
    GdkRGBA close_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_close, GTK_STATE_FLAG_NORMAL, &close_bg);
    gtk_box_pack_start(GTK_BOX(button_box), btn_close, FALSE, FALSE, 0);

    AppData *curve_data = g_new(AppData, 1);
    memcpy(curve_data->list_comparison_times, app_data->list_comparison_times, sizeof(app_data->list_comparison_times));
    curve_data->list_N_initial = app_data->list_N_initial;

    g_object_set_data_full(G_OBJECT(window), "curve-data", curve_data, g_free);
    g_signal_connect(drawing_area, "draw", G_CALLBACK(draw_list_curve_callback), curve_data);
    g_signal_connect_swapped(btn_close, "clicked", G_CALLBACK(gtk_widget_destroy), window);

    gtk_widget_show_all(window);
}


// =========================================================================
//                             MODULE LISTES CHAéŽNé‰ES (TP2)
// =========================================================================

// --- [LISTES] --- Fonctions de base des Listes

static List *list_new(const gchar *structure_type, const gchar *element_type) {
    List *list = g_new0(List, 1);
    list->head = NULL;
    list->size = 0;
    list->structure_type = structure_type;
    list->element_type = element_type;
    get_type_info(element_type, &list->element_size, &list->compare_func);
    return list;
}

static void free_node_data(Node *node, const gchar *type) {
    if (g_strcmp0(type, "Chaine de Caracteres") == 0) {
        if (node->data) free(*(char **)node->data);
    }
    free(node->data);
    free(node);
}

static void list_free(List *list) {
    if (!list) return;
    Node *current = list->head;
    Node *next;
    while (current != NULL) {
        next = current->next;
        free_node_data(current, list->element_type);
        current = next;
    }
    g_free(list);
}

static List *list_copy(List *src) {
    if (!src) return NULL;
    List *dest = list_new(src->structure_type, src->element_type);
    Node *current = src->head;
    while (current) {
        list_insert(dest, current->data, dest->size);
        current = current->next;
    }
    return dest;
}

// NOTE: L'insertion et la suppression sont implementees pour les entiers
// pour simplifier la demo graphique du TP2.

// Generic list insertion supporting all data types
static void list_insert(List *list, const void *value, int index) {
    if (list->size >= MAX_LIST_SIZE) return;
    if (index < 0 || index > list->size) index = list->size;

    Node *new_node = g_new0(Node, 1);
    new_node->data = malloc(list->element_size);

    // Copy data based on type
    // Copy data based on type
    if (g_strcmp0(list->element_type, "Chaine de Caracteres") == 0) {
        // For strings, duplicate the string
        const char *str = *(const char **)value;
        char **data_ptr = (char **)new_node->data;
        *data_ptr = g_strdup(str ? str : "");
    } else {
        // For primitive types (int, float, char), direct copy
        memcpy(new_node->data, value, list->element_size);
    }

    new_node->next = NULL;
    new_node->prev = NULL;

    if (index == 0) {
        new_node->next = list->head;
        if (list->head && g_strcmp0(list->structure_type, "Liste Double") == 0) {
            list->head->prev = new_node;
        }
        list->head = new_node;
    } else {
        Node *current = list->head;
        for (int i = 0; i < index - 1; i++) {
            if (current == NULL) break;
            current = current->next;
        }

        if (current) {
            new_node->next = current->next;
            if (g_strcmp0(list->structure_type, "Liste Double") == 0) {
                new_node->prev = current;
                if (current->next) {
                    current->next->prev = new_node;
                }
            }
            current->next = new_node;
        } else {
             free_node_data(new_node, list->element_type);
             return;
        }
    }
    list->size++;
}

// Insert at the correct sorted position
static void list_insert_sorted(List *list, const void *value) {
    if (list->size >= MAX_LIST_SIZE) return;

    // Find the correct insertion position
    int index = 0;
    Node *current = list->head;

    while (current != NULL) {
        if (list->compare_func(value, current->data) < 0) {
            break;
        }
        index++;
        current = current->next;
    }

    list_insert(list, value, index);
}

// Modify a node's value at the given index
static gboolean list_modify(List *list, int index, const void *new_value) {
    if (!list->head || index < 0 || index >= list->size) return FALSE;

    Node *current = list->head;
    for (int i = 0; i < index; i++) {
        current = current->next;
        if (current == NULL) return FALSE;
    }

    // Free old data if string
    if (g_strcmp0(list->element_type, "Chaine de Caracteres") == 0) {
        char **old_data = (char **)current->data;
        if (*old_data) free(*old_data);
    }

    // Set new value
    if (g_strcmp0(list->element_type, "Chaine de Caracteres") == 0) {
        const char *str = *(const char **)new_value;
        char **data_ptr = (char **)current->data;
        *data_ptr = g_strdup(str ? str : "");
    } else {
        memcpy(current->data, new_value, list->element_size);
    }

    return TRUE;
}


static void list_delete(List *list, int index) {
    if (!list->head || index < 0 || index >= list->size) return;

    Node *to_delete = NULL;
    if (index == 0) {
        to_delete = list->head;
        list->head = list->head->next;
        if (list->head && g_strcmp0(list->structure_type, "Liste Double") == 0) {
            list->head->prev = NULL;
        }
    } else {
        Node *current = list->head;
        for (int i = 0; i < index - 1; i++) {
            current = current->next;
            if (current == NULL || current->next == NULL) return;
        }
        to_delete = current->next;
        current->next = to_delete->next;

        if (g_strcmp0(list->structure_type, "Liste Double") == 0) {
            if (to_delete->next) {
                to_delete->next->prev = current;
            }
        }
    }

    if (to_delete) {
        free_node_data(to_delete, list->element_type);
        list->size--;
    }
}

// --- [LISTES] --- Fonctions de Tri sur Listes (Permutation de Donné©es)

static void list_bubble_sort(List *list) {
    if (!list || list->size <= 1) return;

    int swapped;
    Node *current, *tail = NULL;

    do {
        swapped = 0;
        current = list->head;

        while (current->next != tail) {
            if (list->compare_func(current->data, current->next->data) > 0) {
                // Permutation des donné©es (plus simple que la permutation de nÅ“uds)
                void *temp_data = current->data;
                current->data = current->next->data;
                current->next->data = temp_data;
                swapped = 1;
            }
            current = current->next;
        }
        tail = current;
    } while (swapped);
}

static void list_insertion_sort(List *list) {
    if (!list || list->size <= 1) return;

    gboolean is_double = g_strcmp0(list->structure_type, "Liste Double") == 0;

    if (is_double) {
        // Pour les listes doublement chaé®né©es : utiliser prev pour remonter
        Node *sorted_end = list->head;

        while (sorted_end->next != NULL) {
            Node *unsorted_node = sorted_end->next;
            Node *current_sorted = list->head;

            if (list->compare_func(unsorted_node->data, current_sorted->data) < 0) {
                // Dé©placer l'é©lé©ment au dé©but par é©change de donné©es
                void *temp_data = unsorted_node->data;
                Node *temp_ptr = unsorted_node;

                while(temp_ptr != list->head) {
                    temp_ptr->data = temp_ptr->prev->data;
                    temp_ptr = temp_ptr->prev;
                }
                list->head->data = temp_data;

            } else if (list->compare_func(unsorted_node->data, sorted_end->data) < 0) {
                // L'é©lé©ment se situe au milieu
                while (current_sorted != sorted_end &&
                       list->compare_func(unsorted_node->data, current_sorted->next->data) > 0) {
                    current_sorted = current_sorted->next;
                }

                void *key_data = unsorted_node->data;
                Node *i = unsorted_node;

                while (i != current_sorted->next) {
                    i->data = i->prev->data;
                    i = i->prev;
                }
                current_sorted->next->data = key_data;
            }

            sorted_end = sorted_end->next;
        }
    } else {
        // Pour les listes simples : utiliser une approche par é©change de donné©es sans prev
        Node *sorted_end = list->head;

        while (sorted_end && sorted_end->next != NULL) {
            Node *unsorted_node = sorted_end->next;
            void *key_data = unsorted_node->data;

            // Trouver la position d'insertion
            Node *current = list->head;
            Node *prev = NULL;

            while (current != unsorted_node &&
                   list->compare_func(key_data, current->data) >= 0) {
                prev = current;
                current = current->next;
            }

            // Si la position n'est pas la position actuelle, effectuer l'insertion
            if (current != unsorted_node) {
                // Dé©caler les donné©es vers la droite
                Node *shift = unsorted_node;
                while (shift != current) {
                    // Trouver le noeud pré©cé©dent de shift
                    Node *prev_shift = list->head;
                    while (prev_shift->next != shift) {
                        prev_shift = prev_shift->next;
                    }
                    shift->data = prev_shift->data;
                    shift = prev_shift;
                }
                current->data = key_data;
            }

            sorted_end = sorted_end->next;
        }
    }
}


// Shell Sort pour listes chaé®né©es (par permutation de donné©es)
static void list_shell_sort(List *list) {
    if (!list || list->size <= 1) return;

    // Cré©er un tableau temporaire pour appliquer Shell Sort
    void **data_array = malloc(list->size * sizeof(void *));

    // Copier les pointeurs de donné©es
    Node *current = list->head;
    for (int i = 0; i < list->size; i++) {
        data_array[i] = current->data;
        current = current->next;
    }

    // Appliquer Shell Sort sur les pointeurs
    for (size_t gap = list->size / 2; gap > 0; gap /= 2) {
        for (size_t i = gap; i < list->size; i++) {
            void *temp = data_array[i];
            size_t j;
            for (j = i; j >= gap && list->compare_func(data_array[j - gap], temp) > 0; j -= gap) {
                data_array[j] = data_array[j - gap];
            }
            data_array[j] = temp;
        }
    }

    // Recopier les pointeurs trié©s dans la liste
    current = list->head;
    for (int i = 0; i < list->size; i++) {
        current->data = data_array[i];
        current = current->next;
    }

    free(data_array);
}

// Quick Sort pour listes chaé®né©es (par permutation de donné©es)
static void list_quick_sort_recursive(void **array, int low, int high, int (*compare_func)(const void *, const void *)) {
    if (low < high) {
        void *pivot = array[high];
        int i = low - 1;

        for (int j = low; j < high; j++) {
            if (compare_func(array[j], pivot) < 0) {
                i++;
                void *temp = array[i];
                array[i] = array[j];
                array[j] = temp;
            }
        }

        void *temp = array[i + 1];
        array[i + 1] = array[high];
        array[high] = temp;

        int pi = i + 1;
        list_quick_sort_recursive(array, low, pi - 1, compare_func);
        list_quick_sort_recursive(array, pi + 1, high, compare_func);
    }
}

static void list_quick_sort(List *list) {
    if (!list || list->size <= 1) return;

    // Cré©er un tableau temporaire
    void **data_array = malloc(list->size * sizeof(void *));

    // Copier les pointeurs de donné©es
    Node *current = list->head;
    for (int i = 0; i < list->size; i++) {
        data_array[i] = current->data;
        current = current->next;
    }

    // Appliquer Quick Sort
    list_quick_sort_recursive(data_array, 0, list->size - 1, list->compare_func);

    // Recopier les pointeurs trié©s
    current = list->head;
    for (int i = 0; i < list->size; i++) {
        current->data = data_array[i];
        current = current->next;
    }

    free(data_array);
}





// Generate random data for a list with NO DUPLICATES
static void list_generate_random_data(List *list, int count) {
    if (!list) return;

    if (g_strcmp0(list->element_type, "Entiers (Int)") == 0) {
        int *values = malloc(sizeof(int) * 100);
        for(int i=0; i<100; i++) values[i] = i;
        // Shuffle
        for (int i = 0; i < 100; i++) {
            int j = i + rand() / (RAND_MAX / (100 - i) + 1);
            int t = values[j]; values[j] = values[i]; values[i] = t;
        }
        for(int i=0; i<count && i<100; i++) {
             list_insert(list, &values[i], list->size);
        }
        free(values);
    } 
    else if (g_strcmp0(list->element_type, "Reels (Float)") == 0) {
        // For floats, duplicates are rare, but we can ensure uniqueness by adding small increments
        float start = (float)(rand() % 50);
        for(int i=0; i<count; i++) {
             float val = start + i * 1.5f + ((float)rand()/RAND_MAX);
             list_insert(list, &val, list->size);
        }
    }
    else if (g_strcmp0(list->element_type, "Caracteres (Char)") == 0) {
        char *values = malloc(sizeof(char) * 26);
        for(int i=0; i<26; i++) values[i] = 'A' + i;
        // Shuffle
        for (int i = 0; i < 26; i++) {
            int j = i + rand() / (RAND_MAX / (26 - i) + 1);
            char t = values[j]; values[j] = values[i]; values[i] = t;
        }
        for(int i=0; i<count && i<26; i++) {
             list_insert(list, &values[i], list->size);
        }
        free(values);
    }
    else if (g_strcmp0(list->element_type, "Chaine de Caracteres") == 0) {
         // Strings are reasonably unique random
        for (int i = 0; i < count; i++) {
            char *str = generate_random_string(5 + rand() % 6);
            list_insert(list, &str, list->size);
            free(str); 
        }
    }
}



// --- [LISTES] --- Fonctions de Dessin (Listes) ---

static void draw_node(cairo_t *cr, double x, double y, const char *text, gboolean is_double, const gchar *element_type) {
    // Color based on data type
    GdkRGBA node_color;
    if (g_strcmp0(element_type, "Entiers (Int)") == 0) {
        node_color = (GdkRGBA){0.89, 0.95, 0.99, 1.0}; // Light blue #E3F2FD
    } else if (g_strcmp0(element_type, "Reels (Float)") == 0) {
        node_color = (GdkRGBA){0.91, 0.96, 0.91, 1.0}; // Light green #E8F5E9
    } else if (g_strcmp0(element_type, "Caracteres (Char)") == 0) {
        node_color = (GdkRGBA){1.0, 0.98, 0.77, 1.0}; // Light yellow #FFF9C4
    } else { // String
        node_color = (GdkRGBA){0.99, 0.89, 0.93, 1.0}; // Light pink #FCE4EC
    }

    // Draw shadow for depth effect
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.1);
    cairo_rectangle(cr, x + 2, y + 2, NODE_WIDTH, NODE_HEIGHT);
    cairo_fill(cr);

    // Draw main box with rounded corners
    double radius = 5.0;
    cairo_set_source_rgb(cr, node_color.red, node_color.green, node_color.blue);
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + radius, y + radius, radius, M_PI, 3 * M_PI / 2);
    cairo_arc(cr, x + NODE_WIDTH - radius, y + radius, radius, 3 * M_PI / 2, 0);
    cairo_arc(cr, x + NODE_WIDTH - radius, y + NODE_HEIGHT - radius, radius, 0, M_PI / 2);
    cairo_arc(cr, x + radius, y + NODE_HEIGHT - radius, radius, M_PI / 2, M_PI);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);

    // Border
    cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
    cairo_set_line_width(cr, 2.0);
    cairo_stroke(cr);

    // Separators for pointers
    cairo_set_line_width(cr, 1.5);
    if (is_double) {
        // Prev separator
        cairo_move_to(cr, x + NODE_WIDTH * 0.2, y);
        cairo_line_to(cr, x + NODE_WIDTH * 0.2, y + NODE_HEIGHT);
        cairo_stroke(cr);

        // Next separator
        cairo_move_to(cr, x + NODE_WIDTH * 0.8, y);
        cairo_line_to(cr, x + NODE_WIDTH * 0.8, y + NODE_HEIGHT);
        cairo_stroke(cr);
    } else {
        // Next separator only
        cairo_move_to(cr, x + NODE_WIDTH * 0.75, y);
        cairo_line_to(cr, x + NODE_WIDTH * 0.75, y + NODE_HEIGHT);
        cairo_stroke(cr);
    }

    // Draw data text
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12);
    cairo_text_extents_t extents;
    cairo_text_extents(cr, text, &extents);

    double text_center_x = is_double ? x + NODE_WIDTH / 2.0 : x + NODE_WIDTH * 0.375;
    double text_center_y = y + NODE_HEIGHT / 2.0;

    cairo_set_source_rgb(cr, 0.1, 0.1, 0.1);
    cairo_move_to(cr, text_center_x - extents.width / 2.0, text_center_y + extents.height / 2.0);
    cairo_show_text(cr, text);

    // Draw pointer labels
    cairo_set_font_size(cr, 8);
    cairo_set_source_rgb(cr, 0.4, 0.4, 0.4);

    if (is_double) {
        cairo_move_to(cr, x + NODE_WIDTH * 0.05, y + NODE_HEIGHT - 5);
        cairo_show_text(cr, "P");

        cairo_move_to(cr, x + NODE_WIDTH * 0.85, y + NODE_HEIGHT - 5);
        cairo_show_text(cr, "N");
    } else {
        cairo_move_to(cr, x + NODE_WIDTH * 0.80, y + NODE_HEIGHT - 5);
        cairo_show_text(cr, "N");
    }
}



static void draw_arrow(cairo_t *cr, double x1, double y1, double x2, double y2, gboolean is_backward) {
    // Different colors for forward (next) and backward (prev) arrows
    if (is_backward) {
        cairo_set_source_rgb(cr, 0.6, 0.1, 0.1); // Dark red for prev
    } else {
        cairo_set_source_rgb(cr, 0.1, 0.1, 0.6); // Dark blue for next
    }

    cairo_set_line_width(cr, 2.0);
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    cairo_stroke(cr);

    // Arrowhead
    double angle = atan2(y2 - y1, x2 - x1);
    double head_len = 16;

    cairo_move_to(cr, x2, y2);
    cairo_line_to(cr,
                     x2 - head_len * cos(angle - M_PI / 6),
                     y2 - head_len * sin(angle - M_PI / 6));
    cairo_move_to(cr, x2, y2);
    cairo_line_to(cr,
                     x2 - head_len * cos(angle + M_PI / 6),
                     y2 - head_len * sin(angle + M_PI / 6));
    cairo_stroke(cr);
}


static gboolean draw_list_callback(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppData *app_data = (AppData *)data;
    List *list = app_data->current_list;
    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);

    // Background
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    if (!list || !list->head) {
        cairo_set_source_rgb(cr, 0.4, 0.4, 0.4);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_ITALIC, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 14);
        cairo_move_to(cr, width / 2 - 80, height / 2);
        cairo_show_text(cr, "Liste Vide - Creez une liste");
        return TRUE;
    }

    gboolean is_double = g_strcmp0(list->structure_type, "Liste Double") == 0;
    Node *current = list->head;
    int i = 0;
    
    // Calculate nodes per row based on available width
    int node_total_width = NODE_WIDTH + SPACING + 30;  // Node + spacing + arrow space
    int nodes_per_row = (width - 40) / node_total_width;
    if (nodes_per_row < 1) nodes_per_row = 1;
    
    // Row height includes node + space for arrows + margin
    double row_height = NODE_HEIGHT + 80;

    while (current != NULL && i < MAX_LIST_SIZE) {
        // Calculate row and column position
        int row = i / nodes_per_row;
        int col = i % nodes_per_row;
        
        double x = 20 + col * node_total_width;
        double y = 40 + row * row_height;

        // Format node text based on data type
        gchar node_text[128];
        if (g_strcmp0(list->element_type, "Entiers (Int)") == 0) {
            g_snprintf(node_text, 128, "%d", *(int *)current->data);
        } else if (g_strcmp0(list->element_type, "Reels (Float)") == 0) {
            g_snprintf(node_text, 128, "%.2f", *(float *)current->data);
        } else if (g_strcmp0(list->element_type, "Caracteres (Char)") == 0) {
            g_snprintf(node_text, 128, "'%c'", *(char *)current->data);
        } else if (g_strcmp0(list->element_type, "Chaine de Caracteres") == 0) {
            const char *str = *(const char **)current->data;
            g_snprintf(node_text, 128, "%.8s", str ? str : "NULL");
        } else {
            g_snprintf(node_text, 128, "Data");
        }

        // Draw the node
        draw_node(cr, x, y, node_text, is_double, list->element_type);

        // Draw index number above node
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 10);
        gchar index_text[16];
        g_snprintf(index_text, 16, "[%d]", i);
        cairo_move_to(cr, x + NODE_WIDTH / 2.0 - 10, y - 8);
        cairo_show_text(cr, index_text);

        // Draw arrows to next node
        if (current->next != NULL) {
            int next_row = (i + 1) / nodes_per_row;
            int next_col = (i + 1) % nodes_per_row;
            
            if (next_row == row) {
                // Same row: horizontal arrow
                double arrow_start_x = x + NODE_WIDTH + 2;
                double arrow_end_x = x + node_total_width - 2;
                double arrow_y = y + NODE_HEIGHT / 2.0;
                draw_arrow(cr, arrow_start_x, arrow_y, arrow_end_x, arrow_y, FALSE);
            } else {
                // Next row: curved arrow going down then to start of next row
                double start_x = x + NODE_WIDTH / 2.0;
                double start_y = y + NODE_HEIGHT;
                double end_x = 20 + NODE_WIDTH / 2.0;  // Start of next row
                double end_y = y + row_height;
                
                // Draw curved connector
                cairo_set_source_rgb(cr, 0.1, 0.1, 0.6);
                cairo_set_line_width(cr, 2.0);
                cairo_move_to(cr, start_x, start_y);
                
                // Curve down and to the left
                double mid_y = start_y + (row_height - NODE_HEIGHT) / 2.0;
                cairo_curve_to(cr, 
                    start_x, mid_y,           // Control point 1
                    end_x, mid_y,             // Control point 2
                    end_x, end_y - 5);        // End point
                cairo_stroke(cr);
                
                // Draw arrowhead at end
                cairo_move_to(cr, end_x, end_y - 5);
                cairo_line_to(cr, end_x - 6, end_y - 15);
                cairo_move_to(cr, end_x, end_y - 5);
                cairo_line_to(cr, end_x + 6, end_y - 15);
                cairo_stroke(cr);
            }
        } else {
            // Draw NULL indicator
            cairo_set_source_rgb(cr, 0.6, 0.1, 0.1);
            cairo_set_font_size(cr, 11);
            cairo_move_to(cr, x + NODE_WIDTH + 8, y + NODE_HEIGHT / 2.0 + 4);
            cairo_show_text(cr, "NULL");
        }

        // Draw backward arrow (Prev) for doubly linked lists - same row only
        if (is_double && current->prev != NULL) {
            int prev_row = (i - 1) / nodes_per_row;
            if (prev_row == row) {
                double arrow_start_x = x + 5;
                double arrow_end_x = x - node_total_width + NODE_WIDTH + 5;
                double arrow_y = y + NODE_HEIGHT * 0.75;
                draw_arrow(cr, arrow_start_x, arrow_y, arrow_end_x, arrow_y, TRUE);
            }
        }

        current = current->next;
        i++;
    }

    return TRUE;
}

// Forward declarations for menu callbacks
static void on_list_insert_before_clicked(GtkWidget *widget, gpointer data);
static void on_list_insert_after_clicked(GtkWidget *widget, gpointer data);
static void on_list_delete_clicked(GtkWidget *widget, gpointer data);

// Click callback for selecting nodes in list
static gboolean on_list_click(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_list || !app_data->current_list->head) return FALSE;

    guint width = gtk_widget_get_allocated_width(widget);
    int node_total_width = NODE_WIDTH + SPACING + 30;
    int nodes_per_row = (width - 40) / node_total_width;
    if (nodes_per_row < 1) nodes_per_row = 1;
    double row_height = NODE_HEIGHT + 80;

    // Calculate which node was clicked
    double click_x = event->x;
    double click_y = event->y;

    int col = (int)((click_x - 20) / node_total_width);
    int row = (int)((click_y - 40) / row_height);
    if (col < 0) col = 0;
    if (row < 0) row = 0;

    int clicked_index = row * nodes_per_row + col;

    // Check if click is within node bounds
    double node_x = 20 + col * node_total_width;
    double node_y = 40 + row * row_height;

    if (click_x >= node_x && click_x <= node_x + NODE_WIDTH &&
        click_y >= node_y && click_y <= node_y + NODE_HEIGHT &&
        clicked_index < (int)app_data->current_list->size) {

        app_data->list_selected_index = clicked_index;

        // Create popup menu
        GtkWidget *menu = gtk_menu_new();

        GtkWidget *item_insert_before = gtk_menu_item_new_with_label("Inserer avant ce noeud");
        GtkWidget *item_insert_after = gtk_menu_item_new_with_label("Inserer apres ce noeud");
        GtkWidget *item_delete = gtk_menu_item_new_with_label("Supprimer ce noeud");

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_insert_before);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_insert_after);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_delete);

        g_signal_connect(item_insert_before, "activate", G_CALLBACK(on_list_insert_before_clicked), app_data);
        g_signal_connect(item_insert_after, "activate", G_CALLBACK(on_list_insert_after_clicked), app_data);
        g_signal_connect(item_delete, "activate", G_CALLBACK(on_list_delete_clicked), app_data);

        gtk_widget_show_all(menu);
        gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)event);

        return TRUE;
    }

    return FALSE;
}


// --- [LISTES] --- Fonctions de Callback (TP2) ---

// Forward declaration
static gboolean get_value_from_user(GtkWidget *parent, const gchar *element_type, void *value_out);

// Insert before selected node callback
static void on_list_insert_before_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_list || app_data->list_selected_index < 0) return;

    // Use dialog to get value
    char buffer_str[256];
    if (get_value_from_user(widget, app_data->current_list->element_type, buffer_str)) {
         void *value = malloc(app_data->current_list->element_size);
         if (!value) return;

        if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
            *(int *)value = atoi(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
            *(float *)value = (float)atof(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
            *(char *)value = buffer_str[0];
        } else {
            *(char **)value = g_strdup(buffer_str);
        }

        list_insert(app_data->current_list, value, app_data->list_selected_index);
        free(value);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
        gchar *info = g_strdup_printf("Valeur inseree avant la position %d\nTaille: %lu", 
            app_data->list_selected_index, app_data->current_list->size);
        gtk_text_buffer_set_text(buffer, info, -1);
        g_free(info);

        gtk_widget_queue_draw(app_data->list_drawing_area);
    }
}

// Insert after selected node callback
static void on_list_insert_after_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_list || app_data->list_selected_index < 0) return;

    // Use dialog to get value
    char buffer_str[256];
    if (get_value_from_user(widget, app_data->current_list->element_type, buffer_str)) {
         void *value = malloc(app_data->current_list->element_size);
         if (!value) return;

        if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
            *(int *)value = atoi(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
            *(float *)value = (float)atof(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
            *(char *)value = buffer_str[0];
        } else {
            *(char **)value = g_strdup(buffer_str);
        }

        list_insert(app_data->current_list, value, app_data->list_selected_index + 1);
        free(value);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
        gchar *info = g_strdup_printf("Valeur inseree apres la position %d\nTaille: %lu", 
            app_data->list_selected_index, app_data->current_list->size);
        gtk_text_buffer_set_text(buffer, info, -1);
        g_free(info);

        gtk_widget_queue_draw(app_data->list_drawing_area);
    }
}

// Delete selected node callback
static void on_list_delete_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_list || app_data->list_selected_index < 0) return;

    list_delete(app_data->current_list, app_data->list_selected_index);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gchar *info = g_strdup_printf("Noeud supprime a la position %d\nTaille: %lu", 
        app_data->list_selected_index, app_data->current_list->size);
    gtk_text_buffer_set_text(buffer, info, -1);
    g_free(info);

    app_data->list_selected_index = -1;
    gtk_widget_queue_draw(app_data->list_drawing_area);
}

// Callback for creating a new list with random data
static void on_list_create_random_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    const gchar *structure_type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->list_type_combo));
    const gchar *element_type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
    int list_size = gtk_spin_button_get_value_as_int(app_data->size_input);

    if (list_size > MAX_LIST_SIZE) list_size = MAX_LIST_SIZE;
    if (list_size < 1) list_size = 1;

    if (app_data->current_list) list_free(app_data->current_list);
    app_data->current_list = list_new(structure_type, element_type);

    // Generate random data
    list_generate_random_data(app_data->current_list, list_size);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gchar *info = g_strdup_printf(
        "[OK] Liste creee avec succes\n\n"
        "Configuration:\n"
        "  Structure: %s\n"
        "  Type de donnees: %s\n"
        "  Taille: %d elements\n\n"
        "Vous pouvez maintenant:\n"
        "  - Inserer/Modifier/Supprimer des elements\n"
        "  - Trier la liste avec un algorithme",
        structure_type, element_type, app_data->current_list->size);
    gtk_text_buffer_set_text(buffer, info, -1);
    g_free(info);

    gtk_widget_queue_draw(app_data->list_drawing_area);
}

// Dialog to get value from user
// Dialog to get value from user
static gboolean get_value_from_user(GtkWidget *parent, const gchar *element_type, void *value_out) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Entrer une valeur",
        GTK_WINDOW(gtk_widget_get_toplevel(parent)),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "OK", GTK_RESPONSE_OK,
        "Annuler", GTK_RESPONSE_CANCEL,
        NULL);

    GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *entry = gtk_entry_new();
    gtk_container_add(GTK_CONTAINER(content_area), entry);
    gtk_widget_show_all(dialog);

    gint result = gtk_dialog_run(GTK_DIALOG(dialog));
    gboolean success = FALSE;

    if (result == GTK_RESPONSE_OK) {
        const gchar *text = gtk_entry_get_text(GTK_ENTRY(entry));
        
        // Always return the string representation
        if (text && strlen(text) > 0) {
            strncpy((char*)value_out, text, 255);
            ((char*)value_out)[255] = '\0';
            success = TRUE;
        }
    }

    gtk_widget_destroy(dialog);
    return success;
}

// Insert at beginning
static void on_list_insert_begin_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_list) return;
    if (app_data->current_list->size >= MAX_LIST_SIZE) return;

    char buffer_str[256];
    if (get_value_from_user(widget, app_data->current_list->element_type, buffer_str)) {
        void *value = malloc(app_data->current_list->element_size);
        if (!value) return;

        if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
            *(int *)value = atoi(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
            *(float *)value = (float)atof(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
            *(char *)value = buffer_str[0];
        } else {
            *(char **)value = g_strdup(buffer_str);
        }

        list_insert(app_data->current_list, value, 0);
        free(value);

        GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
        gtk_text_buffer_set_text(text_buffer, "[OK] element insere au debut", -1);
        gtk_widget_queue_draw(app_data->list_drawing_area);
    }
}

// Insert at end
static void on_list_insert_end_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_list) return;
    if (app_data->current_list->size >= MAX_LIST_SIZE) return;

    char buffer_str[256];
    if (get_value_from_user(widget, app_data->current_list->element_type, buffer_str)) {
        void *value = malloc(app_data->current_list->element_size);
        if (!value) return;

        if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
            *(int *)value = atoi(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
            *(float *)value = (float)atof(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
            *(char *)value = buffer_str[0];
        } else {
            *(char **)value = g_strdup(buffer_str);
        }

        list_insert(app_data->current_list, value, app_data->current_list->size);
        free(value);

        GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
        gtk_text_buffer_set_text(text_buffer, "[OK] element insere a la fin", -1);
        gtk_widget_queue_draw(app_data->list_drawing_area);
    }
}

// Insert at sorted position
static void on_list_insert_sorted_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_list) return;
    if (app_data->current_list->size >= MAX_LIST_SIZE) return;

    char buffer_str[256];
    if (get_value_from_user(widget, app_data->current_list->element_type, buffer_str)) {
        void *value = malloc(app_data->current_list->element_size);
        if (!value) return;

        if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
            *(int *)value = atoi(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
            *(float *)value = (float)atof(buffer_str);
        } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
            *(char *)value = buffer_str[0];
        } else {
            *(char **)value = g_strdup(buffer_str);
        }

        list_insert_sorted(app_data->current_list, value);
        free(value);

        GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
        gtk_text_buffer_set_text(text_buffer, "[OK] element insere a la position triee", -1);
        gtk_widget_queue_draw(app_data->list_drawing_area);
    }
}

// Modify a node
static void on_list_modify_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_list || app_data->current_list->size == 0) return;

    // Dialog to get index
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "Modifier un element",
        GTK_WINDOW(gtk_widget_get_toplevel(widget)),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "OK", GTK_RESPONSE_OK,
        "Annuler", GTK_RESPONSE_CANCEL,
        NULL);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Index de l'element a modifier:");
    GtkWidget *spin = gtk_spin_button_new_with_range(0, app_data->current_list->size - 1, 1);
    gtk_container_add(GTK_CONTAINER(content), label);
    gtk_container_add(GTK_CONTAINER(content), spin);
    gtk_widget_show_all(dialog);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
        int index = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin));
        gtk_widget_destroy(dialog);

        char buffer[256];
        if (get_value_from_user(widget, app_data->current_list->element_type, buffer)) {
            // Parse value
            void *value = malloc(app_data->current_list->element_size);
            if (!value) return;

            if (g_strcmp0(app_data->current_list->element_type, "Entiers (Int)") == 0) {
                *(int *)value = atoi(buffer);
            } else if (g_strcmp0(app_data->current_list->element_type, "Reels (Float)") == 0) {
                *(float *)value = (float)atof(buffer);
            } else if (g_strcmp0(app_data->current_list->element_type, "Caracteres (Char)") == 0) {
                *(char *)value = buffer[0];
            } else {
                *(char **)value = g_strdup(buffer);
            }

            if (list_modify(app_data->current_list, index, value)) {
                GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
                gchar *msg = g_strdup_printf("[OK] Element [%d] modifie", index);
                gtk_text_buffer_set_text(text_buffer, msg, -1);
                g_free(msg);
                gtk_widget_queue_draw(app_data->list_drawing_area);
            }
            free(value);
        }
    } else {
        gtk_widget_destroy(dialog);
    }
}

// Callback pour comparer les quatre algorithmes de tri sur les listes (Courbes)
static void on_list_compare_algorithms_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;

    // Configurer le N initial
    int N_base = 100;
    if (app_data->current_list && app_data->current_list->size > 100) {
        N_base = app_data->current_list->size;
    }
    // Limit base size to prevent extremely long execution
    if (N_base > 2000) N_base = 2000;

    app_data->list_N_initial = N_base;

    // Type de structure et donnees (on garde le meme type que la liste actuelle ou par defaut)
    const char *struct_type = app_data->current_list ? app_data->current_list->structure_type : "Liste Simple";
    const char *elem_type = app_data->current_list ? app_data->current_list->element_type : "Entiers (Int)";

    // Buffer pour le rapport detaille
    GString *report = g_string_new("");
    g_string_append_printf(report, "========================================\n"
                                   "      COMPARATIF DETAILLE DES TRIS      \n"
                                   "========================================\n\n");

    // Boucle sur 5 tailles (1*N ... 5*N)
    for (int k = 0; k < 5; k++) {
        int N = N_base * (k + 1);

        // Generer une liste maitre aleatoire
        List *master = list_new(struct_type, elem_type);
        list_generate_random_data(master, N);

        g_string_append_printf(report, "--- N = %d elements ---\n", N);

        // Benchmark pour les 4 algorithmes
        for (int i = 0; i < 4; i++) {
            // Copier la liste maitre
            List *work_list = list_copy(master);

            clock_t start = clock();
            if (i == 0) list_bubble_sort(work_list);
            else if (i == 1) list_insertion_sort(work_list);
            else if (i == 2) list_shell_sort(work_list);
            else if (i == 3) list_quick_sort(work_list);
            clock_t end = clock();

            double ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;
            app_data->list_comparison_times[i][k] = ms;

            g_string_append_printf(report, "%s :\n", LIST_METHOD_NAMES[i]);
            g_string_append_printf(report, "    %.0f ns\n", ms * 1e6);
            g_string_append_printf(report, "    %.4f ms\n", ms);

            list_free(work_list);
        }
        g_string_append(report, "\n");
        list_free(master);
    }

    // Ouvrir la fenetre de courbes avec le rapport
    create_list_curve_window(gtk_widget_get_toplevel(widget), app_data, report->str);
    g_string_free(report, TRUE);
}


static void on_list_sort_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_list) return;

    const gchar *method_name = g_object_get_data(G_OBJECT(widget), "list-method-name");

    // Mesurer le temps d'execution
    clock_t start = clock();

    if (g_strcmp0(method_name, "Tri a Bulles") == 0) {
        list_bubble_sort(app_data->current_list);
    } else if (g_strcmp0(method_name, "Tri par Insertion") == 0) {
        list_insertion_sort(app_data->current_list);
    } else if (g_strcmp0(method_name, "Tri Shell") == 0) {
        list_shell_sort(app_data->current_list);
    } else if (g_strcmp0(method_name, "Tri Rapide") == 0) {
        list_quick_sort(app_data->current_list);
    }

    clock_t end = clock();
    double time_ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;
    double time_ns = time_ms * 1e6;

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gchar *info = g_strdup_printf(
        "[OK] Tri effectue avec succes\n\n"
        "Algorithme: %s\n"
        "Structure: %s\n"
        "Type: %s\n"
        "Taille: %d elements\n\n"
        "------------------------------\n"
        "Temps d'execution:\n"
        "  %.0f nanosecondes\n"
        "  %.4f millisecondes",
        method_name,
        app_data->current_list->structure_type,
        app_data->current_list->element_type,
        app_data->current_list->size,
        time_ns,
        time_ms
    );
    gtk_text_buffer_set_text(buffer, info, -1);
    g_free(info);

    gtk_widget_queue_draw(app_data->list_drawing_area);
}


// --- [LISTES] --- Fenéªtre Listes (TP2) ---

// Callbacks pour la Navigation
static void on_list_back_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *window = gtk_widget_get_toplevel(widget);
    gtk_widget_destroy(window);
}

static void on_list_reset_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (app_data->current_list) {
        list_free(app_data->current_list);
        app_data->current_list = NULL;
    }
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gtk_text_buffer_set_text(buffer, "Liste reinitialisee.", -1);
    gtk_widget_queue_draw(app_data->list_drawing_area);
}

// Toggle between random and manual input modes for lists
static void on_list_input_mode_toggled(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))) return;

    const gchar *label = gtk_button_get_label(GTK_BUTTON(widget));

    if (g_strcmp0(label, "Aleatoire") == 0) {
        app_data->list_input_mode = 0;
        if (app_data->list_random_controls) gtk_widget_show_all(app_data->list_random_controls);
        if (app_data->list_manual_controls) gtk_widget_hide(app_data->list_manual_controls);
    } else if (g_strcmp0(label, "Manuel") == 0) {
        app_data->list_input_mode = 1;
        if (app_data->list_random_controls) gtk_widget_hide(app_data->list_random_controls);
        if (app_data->list_manual_controls) gtk_widget_show_all(app_data->list_manual_controls);
    }
}



// Manual insert at specific position helper
static void manual_insert_helper(AppData *app_data, int position) {
    if (!app_data->list_manual_entry) return;
    
    const gchar *value_text = gtk_entry_get_text(GTK_ENTRY(app_data->list_manual_entry));
    if (!value_text || g_utf8_strlen(value_text, -1) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL,
            GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
            "Veuillez saisir une valeur avant d'ajouter.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    // Check if list exists, create if not
    if (!app_data->current_list) {
        const gchar *structure_type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->list_type_combo));
        const gchar *element_type = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app_data->type_combo));
        if (!structure_type) structure_type = "Liste Simple";
        if (!element_type) element_type = "Entiers (Int)";
        
        app_data->current_list = list_new(structure_type, element_type);
        
        // Free the gchars returned by get_active_text
        // (Assuming gtk_combo_box_text_get_active_text returns a copy that needs g_free)
    }
    
    // Parse value
    void *value = malloc(app_data->current_list->element_size);
    const char *element_type = app_data->current_list->element_type;
    
    if (g_strcmp0(element_type, "Entiers (Int)") == 0) {
        *(int *)value = atoi(value_text);
    } else if (g_strcmp0(element_type, "Reels (Float)") == 0) {
        *(float *)value = (float)atof(value_text);
    } else if (g_strcmp0(element_type, "Caracteres (Char)") == 0) {
        *(char *)value = value_text[0];
    } else {
        *(char **)value = g_strdup(value_text);
    }
    
    // Adjust position if out of bounds (append)
    if (position < 0 || position > app_data->current_list->size) {
        position = app_data->current_list->size;
    }
    
    list_insert(app_data->current_list, value, position);
    free(value);
    
    // Update info
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gchar *info = g_strdup_printf(
        "[OK] Valeur ajoutee a la position %d\n"
        "Valeur: %s\n"
        "Taille actuelle: %lu elements",
        position, value_text, app_data->current_list->size);
    gtk_text_buffer_set_text(buffer, info, -1);
    g_free(info);
    
    gtk_entry_set_text(GTK_ENTRY(app_data->list_manual_entry), "");
    gtk_widget_queue_draw(app_data->list_drawing_area);
}

static void on_list_manual_insert_head_clicked(GtkWidget *widget, gpointer data) {
    manual_insert_helper((AppData*)data, 0);
}

static void on_list_manual_insert_tail_clicked(GtkWidget *widget, gpointer data) {
    manual_insert_helper((AppData*)data, -1); // -1 triggers append logic
}

static void on_list_manual_insert_clicked(GtkWidget *widget, gpointer data) {
     manual_insert_helper((AppData*)data, -1);
}

static void create_list_window(GtkWidget *parent_window) {
    AppData *app_data = g_new0(AppData, 1);
    app_data->current_list = NULL;

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Module Listes Chainees - Analyse Complete");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 700);
    gtk_window_set_transient_for(GTK_WINDOW(window), GTK_WINDOW(parent_window));
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);

    GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_container_add(GTK_CONTAINER(window), main_hbox);

    // --- LEFT PANEL: Controls ---
    GtkWidget *control_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(control_vbox, 250, -1);
    GdkRGBA control_bg = {0.95, 0.95, 0.97, 1.0};
    gtk_widget_override_background_color(control_vbox, GTK_STATE_FLAG_NORMAL, &control_bg);
    gtk_box_pack_start(GTK_BOX(main_hbox), control_vbox, FALSE, FALSE, 0);

    // Header
    GtkWidget *header_label = gtk_label_new("Configuration");
    PangoFontDescription *header_font = pango_font_description_from_string("Sans Bold 13");
    gtk_widget_override_font(header_label, header_font);
    pango_font_description_free(header_font);
    GdkRGBA header_color = {0.2, 0.3, 0.6, 1.0};
    gtk_widget_override_color(header_label, GTK_STATE_FLAG_NORMAL, &header_color);
    gtk_box_pack_start(GTK_BOX(control_vbox), header_label, FALSE, FALSE, 5);

    GtkWidget *sep1 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep1, FALSE, FALSE, 5);

    // Structure Type
    GtkWidget *frame_structure = gtk_frame_new(" Structure de Liste ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_structure, FALSE, FALSE, 0);
    GtkWidget *structure_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_structure), structure_vbox);

    GtkWidget *list_type_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(list_type_combo), "Liste Simple");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(list_type_combo), "Liste Double");
    gtk_combo_box_set_active(GTK_COMBO_BOX(list_type_combo), 0);
    gtk_box_pack_start(GTK_BOX(structure_vbox), list_type_combo, FALSE, FALSE, 0);
    app_data->list_type_combo = GTK_COMBO_BOX_TEXT(list_type_combo);

    // Data Type
    GtkWidget *frame_datatype = gtk_frame_new(" Type de Donnees ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_datatype, FALSE, FALSE, 0);
    GtkWidget *datatype_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_datatype), datatype_vbox);

    GtkWidget *type_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Entiers (Int)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Reels (Float)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Caracteres (Char)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(type_combo), "Chaine de Caracteres");
    gtk_combo_box_set_active(GTK_COMBO_BOX(type_combo), 0);
    gtk_box_pack_start(GTK_BOX(datatype_vbox), type_combo, FALSE, FALSE, 0);
    app_data->type_combo = GTK_COMBO_BOX_TEXT(type_combo);

    GtkWidget *sep_after_type = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep_after_type, FALSE, FALSE, 5);

    // --- Mode Selection ---
    GtkWidget *label_mode = gtk_label_new("Mode de creation:");
    gtk_widget_set_halign(label_mode, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(control_vbox), label_mode, FALSE, FALSE, 0);

    GtkWidget *mode_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *radio_random = gtk_radio_button_new_with_label(NULL, "Aleatoire");
    GtkWidget *radio_manual = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_random), "Manuel");
    gtk_box_pack_start(GTK_BOX(mode_hbox), radio_random, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(mode_hbox), radio_manual, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(control_vbox), mode_hbox, FALSE, FALSE, 0);

    app_data->list_input_mode = 0;
    app_data->list_selected_index = -1;

    // === RANDOM CONTROLS CONTAINER ===
    app_data->list_random_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(control_vbox), app_data->list_random_controls, FALSE, FALSE, 5);

    // Dimension (N)
    GtkWidget *frame_dimension = gtk_frame_new(" Dimension (N) ");
    gtk_box_pack_start(GTK_BOX(app_data->list_random_controls), frame_dimension, FALSE, FALSE, 0);
    GtkWidget *dimension_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_dimension), dimension_vbox);

    GtkWidget *size_spin = gtk_spin_button_new_with_range(1, MAX_LIST_SIZE, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(size_spin), 8);
    gtk_box_pack_start(GTK_BOX(dimension_vbox), size_spin, FALSE, FALSE, 0);
    app_data->size_input = GTK_SPIN_BUTTON(size_spin);

    // Create Random Button
    GtkWidget *btn_create = gtk_button_new_with_label("Creer Liste Aleatoire");
    gtk_widget_set_size_request(btn_create, -1, 35);
    GdkRGBA create_bg = {0.2, 0.6, 0.4, 1.0};
    gtk_widget_override_background_color(btn_create, GTK_STATE_FLAG_NORMAL, &create_bg);
    GtkWidget *btn_create_label = gtk_bin_get_child(GTK_BIN(btn_create));
    gtk_widget_override_color(btn_create_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_create_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    g_signal_connect(btn_create, "clicked", G_CALLBACK(on_list_create_random_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(app_data->list_random_controls), btn_create, FALSE, FALSE, 5);

    // === MANUAL CONTROLS CONTAINER ===
    app_data->list_manual_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(control_vbox), app_data->list_manual_controls, FALSE, FALSE, 5);

    GtkWidget *frame_manual = gtk_frame_new(" Insertion Manuelle ");
    gtk_box_pack_start(GTK_BOX(app_data->list_manual_controls), frame_manual, FALSE, FALSE, 0);
    GtkWidget *manual_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_manual), manual_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(manual_vbox), 5);

    GtkWidget *label_val = gtk_label_new("Valeur a ajouter:");
    gtk_widget_set_halign(label_val, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(manual_vbox), label_val, FALSE, FALSE, 0);

    app_data->list_manual_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app_data->list_manual_entry), "Ex: 42");
    gtk_box_pack_start(GTK_BOX(manual_vbox), app_data->list_manual_entry, FALSE, FALSE, 0);

    // Button Row
    GtkWidget *manual_btn_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(manual_vbox), manual_btn_hbox, FALSE, FALSE, 5);

    // Insert Head Button
    GtkWidget *btn_manual_head = gtk_button_new_with_label("Debut");
    gtk_widget_set_tooltip_text(btn_manual_head, "Inserer au debut");
    g_signal_connect(btn_manual_head, "clicked", G_CALLBACK(on_list_manual_insert_head_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(manual_btn_hbox), btn_manual_head, TRUE, TRUE, 0);

    // Insert Tail Button
    GtkWidget *btn_manual_tail = gtk_button_new_with_label("Fin");
    gtk_widget_set_tooltip_text(btn_manual_tail, "Inserer a la fin");
    g_signal_connect(btn_manual_tail, "clicked", G_CALLBACK(on_list_manual_insert_tail_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(manual_btn_hbox), btn_manual_tail, TRUE, TRUE, 0);

    // Default Insert (End) - "Ajouter"
    GtkWidget *btn_manual_add = gtk_button_new_with_label("Ajouter");
    gtk_widget_set_tooltip_text(btn_manual_add, "Ajouter a la liste");
    GdkRGBA manual_btn_color = {0.3, 0.5, 0.8, 1.0};
    gtk_widget_override_background_color(btn_manual_add, GTK_STATE_FLAG_NORMAL, &manual_btn_color);
    
    // Ensure the label color is visible
    GtkWidget *btn_manual_label = gtk_bin_get_child(GTK_BIN(btn_manual_add));
    if (btn_manual_label) {
        gtk_widget_override_color(btn_manual_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
        gtk_widget_override_color(btn_manual_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    }
    
    g_signal_connect(btn_manual_add, "clicked", G_CALLBACK(on_list_manual_insert_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(manual_btn_hbox), btn_manual_add, TRUE, TRUE, 0);



    // Connect mode toggle signals
    g_signal_connect(radio_random, "toggled", G_CALLBACK(on_list_input_mode_toggled), app_data);
    g_signal_connect(radio_manual, "toggled", G_CALLBACK(on_list_input_mode_toggled), app_data);

    GtkWidget *sep3 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep3, FALSE, FALSE, 5);

    // Insert Operations
    GtkWidget *frame_insert = gtk_frame_new(" Operations d'Insertion ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_insert, FALSE, FALSE, 0);
    GtkWidget *insert_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_insert), insert_vbox);

    GtkWidget *btn_insert_begin = gtk_button_new_with_label("Inserer au Debut");
    g_signal_connect(btn_insert_begin, "clicked", G_CALLBACK(on_list_insert_begin_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(insert_vbox), btn_insert_begin, FALSE, FALSE, 0);

    GtkWidget *btn_insert_end = gtk_button_new_with_label("Inserer a la Fin");
    g_signal_connect(btn_insert_end, "clicked", G_CALLBACK(on_list_insert_end_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(insert_vbox), btn_insert_end, FALSE, FALSE, 0);

    GtkWidget *btn_insert_sorted = gtk_button_new_with_label("Inserer Trie");
    g_signal_connect(btn_insert_sorted, "clicked", G_CALLBACK(on_list_insert_sorted_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(insert_vbox), btn_insert_sorted, FALSE, FALSE, 0);

    // Modify/Delete Operations
    GtkWidget *frame_edit = gtk_frame_new(" Modifier / Supprimer ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_edit, FALSE, FALSE, 0);
    GtkWidget *edit_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_edit), edit_vbox);

    GtkWidget *btn_modify = gtk_button_new_with_label("Modifier Element");
    g_signal_connect(btn_modify, "clicked", G_CALLBACK(on_list_modify_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(edit_vbox), btn_modify, FALSE, FALSE, 0);

    GtkWidget *btn_delete = gtk_button_new_with_label("Supprimer Element");
    g_signal_connect(btn_delete, "clicked", G_CALLBACK(on_list_delete_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(edit_vbox), btn_delete, FALSE, FALSE, 0);

    GtkWidget *sep4 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep4, FALSE, FALSE, 5);

    // Sorting Operations
    GtkWidget *frame_sort = gtk_frame_new(" Algorithmes de Tri ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_sort, FALSE, FALSE, 0);
    GtkWidget *sort_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_sort), sort_vbox);

    for (int i = 0; i < 4; i++) {
        GtkWidget *btn = gtk_button_new_with_label(LIST_METHOD_NAMES[i]);
        g_object_set_data(G_OBJECT(btn), "list-method-name", (gpointer)LIST_METHOD_NAMES[i]);
        g_signal_connect(btn, "clicked", G_CALLBACK(on_list_sort_clicked), app_data);
        gtk_box_pack_start(GTK_BOX(sort_vbox), btn, FALSE, FALSE, 0);
    }

    // Separator before comparison button
    GtkWidget *sep_compare = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(sort_vbox), sep_compare, FALSE, FALSE, 5);

    // Comparison button
    GtkWidget *btn_compare = gtk_button_new_with_label("Comparer les Algorithmes");
    gtk_widget_set_size_request(btn_compare, -1, 35);
    GdkRGBA compare_bg = {0.8, 0.3, 0.9, 1.0}; // Purple
    gtk_widget_override_background_color(btn_compare, GTK_STATE_FLAG_NORMAL, &compare_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_compare_label = gtk_bin_get_child(GTK_BIN(btn_compare));
    gtk_widget_override_color(btn_compare_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_compare_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_compare_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_compare_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_compare, "clicked", G_CALLBACK(on_list_compare_algorithms_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(sort_vbox), btn_compare, FALSE, FALSE, 0);

    // --- Navigation ---
    GtkWidget *sep_nav = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep_nav, FALSE, FALSE, 10);

    GtkWidget *frame_nav = gtk_frame_new(" Navigation ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_nav, FALSE, FALSE, 0);
    GtkWidget *nav_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_nav), nav_hbox);
    gtk_container_set_border_width(GTK_CONTAINER(nav_hbox), 5);

    GtkWidget *btn_back = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_back, -1, 30);
    GdkRGBA back_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_back, GTK_STATE_FLAG_NORMAL, &back_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_back_label = gtk_bin_get_child(GTK_BIN(btn_back));
    gtk_widget_override_color(btn_back_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_back_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_back_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_back_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_back, "clicked", G_CALLBACK(on_list_back_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(nav_hbox), btn_back, TRUE, TRUE, 0);

    GtkWidget *btn_reset = gtk_button_new_with_label("Reinitialiser");
    gtk_widget_set_size_request(btn_reset, -1, 30);
    GdkRGBA reset_bg = {0.9, 0.7, 0.2, 1.0};
    gtk_widget_override_background_color(btn_reset, GTK_STATE_FLAG_NORMAL, &reset_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_rst_label = gtk_bin_get_child(GTK_BIN(btn_reset));
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_reset, "clicked", G_CALLBACK(on_list_reset_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(nav_hbox), btn_reset, TRUE, TRUE, 0);

    // --- RIGHT PANEL: Display ---
    GtkWidget *display_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_pack_start(GTK_BOX(main_hbox), display_vbox, TRUE, TRUE, 0);

    // Drawing Area Frame
    GtkWidget *frame_visual = gtk_frame_new(" Visualisation Graphique ");
    GtkWidget *visual_label = gtk_frame_get_label_widget(GTK_FRAME(frame_visual));
    PangoFontDescription *visual_font = pango_font_description_from_string("Sans Bold 11");
    gtk_widget_override_font(visual_label, visual_font);
    pango_font_description_free(visual_font);
    GdkRGBA visual_color = {0.1, 0.5, 0.3, 1.0};
    gtk_widget_override_color(visual_label, GTK_STATE_FLAG_NORMAL, &visual_color);

    GtkWidget *drawing_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(drawing_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    GtkWidget *drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing_area, 900, 500);
    gtk_widget_override_background_color(drawing_area, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);
    gtk_container_add(GTK_CONTAINER(drawing_scrolled), drawing_area);
    gtk_container_add(GTK_CONTAINER(frame_visual), drawing_scrolled);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_visual, TRUE, TRUE, 0);
    app_data->list_drawing_area = drawing_area;
    g_signal_connect(drawing_area, "draw", G_CALLBACK(draw_list_callback), app_data);
    
    // Enable click events on drawing area for node selection
    gtk_widget_add_events(drawing_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(drawing_area, "button-press-event", G_CALLBACK(on_list_click), app_data);

    // Info/Status Area
    GtkWidget *frame_info = gtk_frame_new(" Informations & Etat ");
    GtkWidget *info_label = gtk_frame_get_label_widget(GTK_FRAME(frame_info));
    PangoFontDescription *info_font = pango_font_description_from_string("Sans Bold 11");
    gtk_widget_override_font(info_label, info_font);
    pango_font_description_free(info_font);
    GdkRGBA info_color = {0.5, 0.3, 0.1, 1.0};
    gtk_widget_override_color(info_label, GTK_STATE_FLAG_NORMAL, &info_color);

    GtkWidget *list_info_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(list_info_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(list_info_scrolled, -1, 120);

    GtkWidget *list_info_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(list_info_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(list_info_view), GTK_WRAP_WORD);
    PangoFontDescription *info_text_font = pango_font_description_from_string("Monospace 10");
    gtk_widget_override_font(list_info_view, info_text_font);
    pango_font_description_free(info_text_font);
    GdkRGBA info_bg = {0.98, 0.98, 0.99, 1.0};
    gtk_widget_override_background_color(list_info_view, GTK_STATE_FLAG_NORMAL, &info_bg);

    gtk_container_add(GTK_CONTAINER(list_info_scrolled), list_info_view);
    gtk_container_add(GTK_CONTAINER(frame_info), list_info_scrolled);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_info, FALSE, FALSE, 0);
    app_data->list_info_view = GTK_TEXT_VIEW(list_info_view);

    // Initial message
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app_data->list_info_view));
    gtk_text_buffer_set_text(buffer, "Bienvenue ! Configurez les parametres et cliquez sur 'Creer Liste Aleatoire' pour commencer.\n\nFonctionnalites:\n* Support de 4 types de donnees\n* Listes simples et doublement chainees\n* Insertion, modification, suppression\n* Tri avec mesure de performance", -1);

    // Memory management
    if (app_data->current_list) {
        g_object_set_data_full(G_OBJECT(window), "current-list",
                               app_data->current_list,
                               (GDestroyNotify)list_free);
    }
    g_object_set_data_full(G_OBJECT(window), "app-data", app_data, g_free);

    gtk_widget_show_all(window);
    
    // Initialize visibility AFTER showing window to ensure proper state
    if (app_data->list_manual_controls) {
        gtk_widget_hide(app_data->list_manual_controls);
    }
    if (app_data->list_random_controls) {
        gtk_widget_show_all(app_data->list_random_controls);
    }
}


// =========================================================================
//                          MODULE ARBRES - FONCTIONS
// =========================================================================

// --- Helper function to copy data ---
static void* copy_tree_data(const void *value, size_t element_size, const gchar *type) {
    void *data = malloc(element_size);
    if (!data) return NULL;

    if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaîne de Caractères") == 0) {
        const char *str = *(const char **)value;
        *(char **)data = g_strdup(str);
    } else {
        memcpy(data, value, element_size);
    }
    return data;
}

// --- Helper function to free tree data ---
static void free_tree_data(void *data, const gchar *type) {
    if (!data) return;

    if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaîne de Caractères") == 0) {
        char *str = *(char **)data;
        if (str) g_free(str);
    }
    free(data);
}

// --- Format tree value for display ---
static void format_tree_value(const void *data, const gchar *type, char *buffer, size_t buffer_size) {
    if (!data) {
        snprintf(buffer, buffer_size, "NULL");
        return;
    }

    if (g_strcmp0(type, "Entiers (Int)") == 0) {
        snprintf(buffer, buffer_size, "%d", *(int *)data);
    } else if (g_strcmp0(type, "Reels (Float)") == 0 || g_strcmp0(type, "Réels (Float)") == 0) {
        snprintf(buffer, buffer_size, "%.1f", *(float *)data);
    } else if (g_strcmp0(type, "Caracteres (Char)") == 0 || g_strcmp0(type, "Caractères (Char)") == 0) {
        snprintf(buffer, buffer_size, "%c", *(char *)data);
    } else if (g_strcmp0(type, "Chaines de Caracteres") == 0 || g_strcmp0(type, "Chaîne de Caractères") == 0) {
        const char *str = *(const char **)data;
        snprintf(buffer, buffer_size, "%s", str ? str : "");
    } else {
        snprintf(buffer, buffer_size, "?");
    }
}

// =========================================================================
//                    BINARY TREE OPERATIONS
// =========================================================================

// Create a new binary tree
static BinaryTree* binary_tree_create(const gchar *type) {
    BinaryTree *tree = (BinaryTree *)malloc(sizeof(BinaryTree));
    if (!tree) return NULL;

    tree->root = NULL;
    tree->size = 0;
    tree->element_type = type;
    get_type_info(type, &tree->element_size, &tree->compare_func);

    return tree;
}

// Create a binary tree node
static BinaryTreeNode* binary_tree_node_create(const void *value, size_t element_size, const gchar *type) {
    BinaryTreeNode *node = (BinaryTreeNode *)malloc(sizeof(BinaryTreeNode));
    if (!node) return NULL;

    node->data = copy_tree_data(value, element_size, type);
    node->left = NULL;
    node->right = NULL;

    return node;
}

// Insert into binary tree (level order for balanced insertion)
static void binary_tree_insert(BinaryTree *tree, const void *value) {
    if (!tree) return;

    BinaryTreeNode *new_node = binary_tree_node_create(value, tree->element_size, tree->element_type);
    if (!new_node) return;

    if (!tree->root) {
        tree->root = new_node;
        tree->size = 1;
        return;
    }

    // Level order insertion for balanced tree
    // Allocate enough space for BFS queue (worst case size/2 + overhead)
    size_t queue_size = tree->size + 100;
    BinaryTreeNode **queue = (BinaryTreeNode **)malloc(sizeof(BinaryTreeNode *) * queue_size);
    if (!queue) return; // Allocation failed

    int front = 0, rear = 0;

    queue[rear++] = tree->root;

    while (front < rear) {
        BinaryTreeNode *current = queue[front++];

        // Safety check to prevent buffer overflow (should not happen with correct size)
        if (rear >= queue_size - 2) {
            queue_size *= 2;
            BinaryTreeNode **new_queue = realloc(queue, sizeof(BinaryTreeNode *) * queue_size);
            if (!new_queue) {
                free(queue);
                return;
            }
            queue = new_queue;
        }

        if (!current->left) {
            current->left = new_node;
            tree->size++;
            free(queue);
            return;
        } else {
            queue[rear++] = current->left;
        }

        if (!current->right) {
            current->right = new_node;
            tree->size++;
            free(queue);
            return;
        } else {
            queue[rear++] = current->right;
        }
    }

    free(queue);
}

// Calculate depth of binary tree
static size_t binary_tree_depth_recursive(BinaryTreeNode *node) {
    if (!node) return 0;

    size_t left_depth = binary_tree_depth_recursive(node->left);
    size_t right_depth = binary_tree_depth_recursive(node->right);

    return 1 + (left_depth > right_depth ? left_depth : right_depth);
}

static size_t binary_tree_depth(BinaryTree *tree) {
    if (!tree) return 0;
    return binary_tree_depth_recursive(tree->root);
}

// Traverse binary tree - Preorder
static void binary_tree_traverse_preorder(BinaryTreeNode *node, GString *output, const gchar *type) {
    if (!node) return;

    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    g_string_append_printf(output, "%s ", buffer);

    binary_tree_traverse_preorder(node->left, output, type);
    binary_tree_traverse_preorder(node->right, output, type);
}

// Traverse binary tree - Inorder
static void binary_tree_traverse_inorder(BinaryTreeNode *node, GString *output, const gchar *type) {
    if (!node) return;

    binary_tree_traverse_inorder(node->left, output, type);

    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    g_string_append_printf(output, "%s ", buffer);

    binary_tree_traverse_inorder(node->right, output, type);
}

// Traverse binary tree - Postorder
static void binary_tree_traverse_postorder(BinaryTreeNode *node, GString *output, const gchar *type) {
    if (!node) return;

    binary_tree_traverse_postorder(node->left, output, type);
    binary_tree_traverse_postorder(node->right, output, type);

    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    g_string_append_printf(output, "%s ", buffer);
}

// Traverse binary tree - Level order (BFS)
static void binary_tree_traverse_levelorder(BinaryTree *tree, GString *output) {
    if (!tree || !tree->root) return;

    BinaryTreeNode **queue = (BinaryTreeNode **)malloc(sizeof(BinaryTreeNode *) * 1000);
    int front = 0, rear = 0;

    queue[rear++] = tree->root;

    while (front < rear) {
        BinaryTreeNode *current = queue[front++];

        char buffer[100];
        format_tree_value(current->data, tree->element_type, buffer, sizeof(buffer));
        g_string_append_printf(output, "%s ", buffer);

        if (current->left) queue[rear++] = current->left;
        if (current->right) queue[rear++] = current->right;
    }

    free(queue);
}

// Free binary tree
static void binary_tree_free_recursive(BinaryTreeNode *node, const gchar *type) {
    if (!node) return;

    binary_tree_free_recursive(node->left, type);
    binary_tree_free_recursive(node->right, type);
    free_tree_data(node->data, type);
    free(node);
}

static void binary_tree_free(BinaryTree *tree) {
    if (!tree) return;
    binary_tree_free_recursive(tree->root, tree->element_type);
    free(tree);
}

// =========================================================================
//                    N-ARY TREE OPERATIONS
// =========================================================================

// Create a new N-ary tree
static NaryTree* nary_tree_create(const gchar *type, int max_children) {
    NaryTree *tree = (NaryTree *)malloc(sizeof(NaryTree));
    if (!tree) return NULL;

    tree->root = NULL;
    tree->size = 0;
    tree->max_children = max_children;
    tree->element_type = type;
    get_type_info(type, &tree->element_size, &tree->compare_func);

    return tree;
}

// Create an N-ary tree node
static NaryTreeNode* nary_tree_node_create(const void *value, size_t element_size, const gchar *type, int capacity) {
    NaryTreeNode *node = (NaryTreeNode *)malloc(sizeof(NaryTreeNode));
    if (!node) return NULL;

    node->data = copy_tree_data(value, element_size, type);
    node->children = (NaryTreeNode **)malloc(sizeof(NaryTreeNode *) * capacity);
    node->num_children = 0;
    node->capacity = capacity;

    return node;
}

// Insert into N-ary tree (level order, respecting max_children)
static void nary_tree_insert(NaryTree *tree, const void *value) {
    if (!tree) return;

    NaryTreeNode *new_node = nary_tree_node_create(value, tree->element_size, tree->element_type, tree->max_children);
    if (!new_node) return;

    if (!tree->root) {
        tree->root = new_node;
        tree->size = 1;
        return;
    }

    // Level order insertion
    size_t queue_size = tree->size + 100;
    NaryTreeNode **queue = (NaryTreeNode **)malloc(sizeof(NaryTreeNode *) * queue_size);
    if (!queue) return;

    int front = 0, rear = 0;

    queue[rear++] = tree->root;

    while (front < rear) {
        NaryTreeNode *current = queue[front++];

        // Safety check
        if (rear + tree->max_children >= queue_size) {
            queue_size *= 2;
            NaryTreeNode **new_queue = realloc(queue, sizeof(NaryTreeNode *) * queue_size);
            if (!new_queue) {
                free(queue);
                return;
            }
            queue = new_queue;
        }

        if (current->num_children < tree->max_children) {
            current->children[current->num_children++] = new_node;
            tree->size++;
            free(queue);
            return;
        }

        for (int i = 0; i < current->num_children; i++) {
            queue[rear++] = current->children[i];
        }
    }

    free(queue);
}

// Calculate depth of N-ary tree
static size_t nary_tree_depth_recursive(NaryTreeNode *node) {
    if (!node) return 0;

    size_t max_depth = 0;
    for (int i = 0; i < node->num_children; i++) {
        size_t child_depth = nary_tree_depth_recursive(node->children[i]);
        if (child_depth > max_depth) max_depth = child_depth;
    }

    return 1 + max_depth;
}

static size_t nary_tree_depth(NaryTree *tree) {
    if (!tree) return 0;
    return nary_tree_depth_recursive(tree->root);
}

// Traverse N-ary tree - Preorder
static void nary_tree_traverse_preorder(NaryTreeNode *node, GString *output, const gchar *type) {
    if (!node) return;

    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    g_string_append_printf(output, "%s ", buffer);

    for (int i = 0; i < node->num_children; i++) {
        nary_tree_traverse_preorder(node->children[i], output, type);
    }
}

// Traverse N-ary tree - Postorder
static void nary_tree_traverse_postorder(NaryTreeNode *node, GString *output, const gchar *type) {
    if (!node) return;

    for (int i = 0; i < node->num_children; i++) {
        nary_tree_traverse_postorder(node->children[i], output, type);
    }

    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    g_string_append_printf(output, "%s ", buffer);
}

// Traverse N-ary tree - Level order (BFS)
static void nary_tree_traverse_levelorder(NaryTree *tree, GString *output) {
    if (!tree || !tree->root) return;

    NaryTreeNode **queue = (NaryTreeNode **)malloc(sizeof(NaryTreeNode *) * 1000);
    int front = 0, rear = 0;

    queue[rear++] = tree->root;

    while (front < rear) {
        NaryTreeNode *current = queue[front++];

        char buffer[100];
        format_tree_value(current->data, tree->element_type, buffer, sizeof(buffer));
        g_string_append_printf(output, "%s ", buffer);

        for (int i = 0; i < current->num_children; i++) {
            queue[rear++] = current->children[i];
        }
    }

    free(queue);
}

// Transform N-ary tree to Binary tree (First Child - Next Sibling)
static BinaryTreeNode* nary_to_binary_recursive(NaryTreeNode *nary_node, const gchar *type, size_t element_size) {
    if (!nary_node) return NULL;

    BinaryTreeNode *binary_node = binary_tree_node_create(nary_node->data, element_size, type);
    if (!binary_node) return NULL;

    // Left child = first child of N-ary node
    if (nary_node->num_children > 0) {
        binary_node->left = nary_to_binary_recursive(nary_node->children[0], type, element_size);

        // Right child = siblings (next children of N-ary node)
        BinaryTreeNode *current = binary_node->left;
        for (int i = 1; i < nary_node->num_children; i++) {
            current->right = nary_to_binary_recursive(nary_node->children[i], type, element_size);
            current = current->right;
        }
    }

    return binary_node;
}

static BinaryTree* nary_to_binary_tree(NaryTree *nary_tree) {
    if (!nary_tree) return NULL;

    BinaryTree *binary_tree = binary_tree_create(nary_tree->element_type);
    if (!binary_tree) return NULL;

    binary_tree->root = nary_to_binary_recursive(nary_tree->root, nary_tree->element_type, nary_tree->element_size);
    binary_tree->size = nary_tree->size;

    return binary_tree;
}

// Free N-ary tree
static void nary_tree_free_recursive(NaryTreeNode *node, const gchar *type) {
    if (!node) return;

    for (int i = 0; i < node->num_children; i++) {
        nary_tree_free_recursive(node->children[i], type);
    }

    free(node->children);
    free_tree_data(node->data, type);
    free(node);
}

static void nary_tree_free(NaryTree *tree) {
    if (!tree) return;
    nary_tree_free_recursive(tree->root, tree->element_type);
    free(tree);
}

// ****************************************************************************
//                    GRAPH DATA STRUCTURE FUNCTIONS
// ****************************************************************************

// Create new graph
Graph* graph_create(int initial_capacity, gboolean is_directed) {
    Graph *graph = g_new0(Graph, 1);
    graph->capacity = initial_capacity > 0 ? initial_capacity : 10;
    graph->num_vertices = 0;
    graph->is_directed = is_directed;
    graph->vertices = g_new0(Vertex, graph->capacity);

    // Initialize vertices
    for (int i = 0; i < graph->capacity; i++) {
        graph->vertices[i].id = -1;
        graph->vertices[i].adj_list = NULL;
    }

    return graph;
}

// Free edge list
static void free_edge_list(Edge *edge) {
    while (edge) {
        Edge *next = edge->next;
        g_free(edge);
        edge = next;
    }
}

void graph_free(Graph *graph) {
    if (!graph) return;

    for (int i = 0; i < graph->num_vertices; i++) {
        free_edge_list(graph->vertices[i].adj_list);
        if (graph->vertices[i].data) {
             if (g_strcmp0(graph->element_type, "Chaines de Caracteres") == 0) {
                 // For strings, data is char**, so dereference to get char* and free it
                 char **str_ptr = (char **)graph->vertices[i].data;
                 if (*str_ptr) g_free(*str_ptr);
                 g_free(graph->vertices[i].data);
             } else {
                 g_free(graph->vertices[i].data);
             }
        }
    }

    g_free(graph->vertices);
    g_free(graph);
}


// Add vertex to graph
int graph_add_vertex(Graph *graph, const char *label, double x, double y) {
    if (!graph) return -1;

    // Resize if needed
    if (graph->num_vertices >= graph->capacity) {
        graph->capacity *= 2;
        graph->vertices = g_renew(Vertex, graph->vertices, graph->capacity);

        // Initialize new vertices
        for (int i = graph->num_vertices; i < graph->capacity; i++) {
            graph->vertices[i].id = -1;
            graph->vertices[i].adj_list = NULL;
            graph->vertices[i].data = NULL;
        }
    }

    int index = graph->num_vertices;
    graph->vertices[index].id = index;
    g_strlcpy(graph->vertices[index].label, label, sizeof(graph->vertices[index].label));
    graph->vertices[index].x = x;
    graph->vertices[index].y = y;
    graph->vertices[index].y = y;
    graph->vertices[index].adj_list = NULL;
    graph->vertices[index].data = NULL;
    graph->num_vertices++;

    return index;
}

// Add edge to graph
void graph_add_edge(Graph *graph, int src, int dest, double weight) {
    if (!graph || src < 0 || src >= graph->num_vertices ||
        dest < 0 || dest >= graph->num_vertices) return;

    // Check if edge already exists (avoid duplicates)
    Edge *current = graph->vertices[src].adj_list;
    while (current) {
        if (current->destination == dest) {
            current->weight = weight;  // Update weight
            return;
        }
        current = current->next;
    }

    // Add new edge
    Edge *new_edge = g_new(Edge, 1);
    new_edge->destination = dest;
    new_edge->weight = weight;
    new_edge->next = graph->vertices[src].adj_list;
    graph->vertices[src].adj_list = new_edge;

    // If undirected, add reverse edge
    if (!graph->is_directed) {
        Edge *reverse = g_new(Edge, 1);
        reverse->destination = src;
        reverse->weight = weight;
        reverse->next = graph->vertices[dest].adj_list;
        graph->vertices[dest].adj_list = reverse;
    }
}

// Remove edge
void graph_remove_edge(Graph *graph, int src, int dest) {
    if (!graph || src < 0 || src >= graph->num_vertices ||
        dest < 0 || dest >= graph->num_vertices) return;

    Edge *current = graph->vertices[src].adj_list;
    Edge *prev = NULL;

    while (current) {
        if (current->destination == dest) {
            if (prev) {
                prev->next = current->next;
            } else {
                graph->vertices[src].adj_list = current->next;
            }
            g_free(current);
            break;
        }
        prev = current;
        current = current->next;
    }

    // If undirected, remove reverse edge
    if (!graph->is_directed) {
        current = graph->vertices[dest].adj_list;
        prev = NULL;

        while (current) {
            if (current->destination == src) {
                if (prev) {
                    prev->next = current->next;
                } else {
                    graph->vertices[dest].adj_list = current->next;
                }
                g_free(current);
                break;
            }
            prev = current;
            current = current->next;
        }
    }
}

// Clear all edges
void graph_clear_edges(Graph *graph) {
    if (!graph) return;

    for (int i = 0; i < graph->num_vertices; i++) {
        free_edge_list(graph->vertices[i].adj_list);
        graph->vertices[i].adj_list = NULL;
    }
}

// Generate random graph
void graph_generate_random(Graph *graph, int num_vertices, int num_edges) {
    if (!graph) return;

    // Clear existing graph
    for (int i = 0; i < graph->num_vertices; i++) {
        free_edge_list(graph->vertices[i].adj_list);
    }
    graph->num_vertices = 0;

    // Add vertices in a circle layout
    double center_x = 400.0;
    double center_y = 300.0;
    double radius = 200.0;

    for (int i = 0; i < num_vertices; i++) {
        double angle = 2.0 * M_PI * i / num_vertices;
        double x = center_x + radius * cos(angle);
        double y = center_y + radius * sin(angle);

        char label[32];
        if (i < 26) {
            g_snprintf(label, sizeof(label), "%c", 'A' + i);
        } else {
            g_snprintf(label, sizeof(label), "V%d", i);
        }

        graph_add_vertex(graph, label, x, y);

        // Generate Data
        if (graph->element_size > 0) {
            graph->vertices[i].data = malloc(graph->element_size);
            if (g_strcmp0(graph->element_type, "Entiers (Int)") == 0) {
                *(int *)graph->vertices[i].data = rand() % 100;
            } else if (g_strcmp0(graph->element_type, "Reels (Float)") == 0) {
                *(float *)graph->vertices[i].data = (float)(rand() % 1000) / 10.0f;
            } else if (g_strcmp0(graph->element_type, "Caracteres (Char)") == 0) {
                *(char *)graph->vertices[i].data = 'A' + (rand() % 26);
            } else if (g_strcmp0(graph->element_type, "Chaines de Caracteres") == 0) {
                char **str_ptr = (char **)graph->vertices[i].data;
                *str_ptr = g_strdup_printf("S%d", rand() % 100);
            }
        }
    }

    // Add random edges
    int max_edges = graph->is_directed ?
                    num_vertices * (num_vertices - 1) :
                    num_vertices * (num_vertices - 1) / 2;

    if (num_edges > max_edges) num_edges = max_edges;

    int edges_added = 0;
    int attempts = 0;
    int max_attempts = num_edges * 10;

    while (edges_added < num_edges && attempts < max_attempts) {
        int src = rand() % num_vertices;
        int dest = rand() % num_vertices;

        if (src == dest) {
            attempts++;
            continue;
        }

        // Check if edge already exists
        gboolean exists = FALSE;
        Edge *current = graph->vertices[src].adj_list;
        while (current) {
            if (current->destination == dest) {
                exists = TRUE;
                break;
            }
            current = current->next;
        }

        if (!exists) {
            double weight = (double)(rand() % 20 + 1);  // Weight between 1 and 20

            Edge *new_edge = g_new(Edge, 1);
            new_edge->destination = dest;
            new_edge->weight = weight;
            new_edge->next = graph->vertices[src].adj_list;
            graph->vertices[src].adj_list = new_edge;

            if (!graph->is_directed) {
                Edge *reverse = g_new(Edge, 1);
                reverse->destination = src;
                reverse->weight = weight;
                reverse->next = graph->vertices[dest].adj_list;
                graph->vertices[dest].adj_list = reverse;
            }

            edges_added++;
        }

        attempts++;
    }
}

// ****************************************************************************
//                    GRAPH MANUAL INPUT PARSING
// ****************************************************************************

// Create graph from manual text input
// Format: "source destination weight" per line
// Example:
//   Paris Lyon 400
//   Lyon Marseille 300
Graph* graph_create_from_text(const char *text, gboolean is_directed, const char *element_type) {
    if (!text || strlen(text) == 0) return NULL;

    // Parse lines and collect unique labels using GHashTable
    GHashTable *label_to_id = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    char **id_to_label = g_new0(char*, 1000); // Max 1000 vertices
    int next_id = 0;

    // Linked list to store parsed edges temporarily
    ParsedEdge *edges_head = NULL;
    ParsedEdge *edges_tail = NULL;
    int edge_count = 0;

    // Split text into lines
    gchar **lines = g_strsplit(text, "\n", -1);

    // Pass 1: Parse lines and collect unique labels
    for (int i = 0; lines[i] != NULL; i++) {
        gchar *trimmed = g_strstrip(g_strdup(lines[i]));
        
        // Skip empty lines and comments
        if (strlen(trimmed) == 0 || trimmed[0] == '#') {
            g_free(trimmed);
            continue;
        }

        // Split by whitespace or tabs
        gchar **tokens = g_strsplit_set(trimmed, " \t", -1);
        int token_count = 0;
        gchar *valid_tokens[10];
        
        // Filter out empty tokens
        for (int j = 0; tokens[j] != NULL && token_count < 10; j++) {
            if (strlen(g_strstrip(tokens[j])) > 0) {
                valid_tokens[token_count++] = tokens[j];
            }
        }

        if (token_count >= 2) {
            char *src = g_strdup(g_strstrip(valid_tokens[0]));
            char *dst = g_strdup(g_strstrip(valid_tokens[1]));
            double w = (token_count >= 3) ? atof(valid_tokens[2]) : 1.0;

            // Assign IDs to labels if new
            if (!g_hash_table_contains(label_to_id, src)) {
                if (next_id < 1000) {
                    id_to_label[next_id] = g_strdup(src);
                    g_hash_table_insert(label_to_id, g_strdup(src), GINT_TO_POINTER(next_id));
                    next_id++;
                }
            }
            if (!g_hash_table_contains(label_to_id, dst)) {
                if (next_id < 1000) {
                    id_to_label[next_id] = g_strdup(dst);
                    g_hash_table_insert(label_to_id, g_strdup(dst), GINT_TO_POINTER(next_id));
                    next_id++;
                }
            }

            // Store edge
            ParsedEdge *new_edge = g_new0(ParsedEdge, 1);
            new_edge->src_label = src; // Takes ownership
            new_edge->dst_label = dst; // Takes ownership
            new_edge->weight = w;
            new_edge->next = NULL;

            if (!edges_head) {
                edges_head = new_edge;
                edges_tail = new_edge;
            } else {
                edges_tail->next = new_edge;
                edges_tail = new_edge;
            }
            edge_count++;
        }
        
        g_strfreev(tokens);
        g_free(trimmed);
    }
    g_strfreev(lines);

    if (next_id == 0) {
        // No valid edges found - cleanup
        g_hash_table_destroy(label_to_id);
        for (int k = 0; k < next_id; k++) {
            if (id_to_label[k]) g_free(id_to_label[k]);
        }
        g_free(id_to_label);
        return NULL;
    }

    // Create Graph Structure
    Graph *graph = graph_create(next_id, is_directed);
    graph->element_type = element_type;
    get_type_info(element_type, &graph->element_size, &graph->compare_func);

    // Layout Parameters - Circle layout
    double center_x = 400.0;
    double center_y = 300.0;
    double radius = (next_id > 10) ? 220.0 : 180.0;

    // Step 2: Add Vertices with Coordinates & Data
    for (int i = 0; i < next_id; i++) {
        // Calculate Layout (Circle)
        double angle = 2.0 * M_PI * i / next_id;
        double x = center_x + radius * cos(angle);
        double y = center_y + radius * sin(angle);

        char *lbl = id_to_label[i] ? id_to_label[i] : "?";
        graph_add_vertex(graph, lbl, x, y);

        // Set Data for Vertex (parse from label if possible)
        if (graph->element_size > 0) {
            graph->vertices[i].data = malloc(graph->element_size);

            // Try to parse label into data based on type
            if (g_strcmp0(element_type, "Entiers (Int)") == 0) {
                // Try to parse as integer, fallback to index
                int val = atoi(lbl);
                if (val == 0 && lbl[0] != '0') val = i; // Not a number
                *(int *)graph->vertices[i].data = val;
            } else if (g_strcmp0(element_type, "Reels (Float)") == 0) {
                float val = (float)atof(lbl);
                if (val == 0.0f && lbl[0] != '0') val = (float)i;
                *(float *)graph->vertices[i].data = val;
            } else if (g_strcmp0(element_type, "Caracteres (Char)") == 0) {
                *(char *)graph->vertices[i].data = lbl[0];
            } else {
                // String (default)
                char **str_ptr = (char **)graph->vertices[i].data;
                *str_ptr = g_strdup(lbl);
            }
        }
    }

    // Step 3: Add Edges
    ParsedEdge *curr = edges_head;
    while (curr) {
        int u = GPOINTER_TO_INT(g_hash_table_lookup(label_to_id, curr->src_label));
        int v = GPOINTER_TO_INT(g_hash_table_lookup(label_to_id, curr->dst_label));

        graph_add_edge(graph, u, v, curr->weight);

        ParsedEdge *next = curr->next;
        g_free(curr->src_label);
        g_free(curr->dst_label);
        g_free(curr);
        curr = next;
    }

    // Cleanup
    g_hash_table_destroy(label_to_id);
    for (int k = 0; k < next_id; k++) {
        if (id_to_label[k]) g_free(id_to_label[k]);
    }
    g_free(id_to_label);

    return graph;
}


// ****************************************************************************
//                    SHORTEST PATH ALGORITHMS
// ****************************************************************************

#define INFINITY_DIST 1e9

// Free shortest path result
void free_shortest_path_result(ShortestPathResult *result) {
    if (!result) return;
    g_free(result->distances);
    g_free(result->predecessors);
    g_free(result->visited);
    g_free(result);
}

// Free all pairs result
void free_all_pairs_result(AllPairsResult *result) {
    if (!result) return;

    for (int i = 0; i < result->num_vertices; i++) {
        g_free(result->distances[i]);
        g_free(result->next[i]);
    }
    g_free(result->distances);
    g_free(result->next);
    g_free(result);
}

// Algorithme de Dijkstra - O(V²) avec recherche linéaire
ShortestPathResult* dijkstra(Graph *graph, int source) {
    if (!graph || source < 0 || source >= graph->num_vertices) return NULL;

    ShortestPathResult *result = g_new0(ShortestPathResult, 1);
    result->num_vertices = graph->num_vertices;
    result->source = source;
    result->distances = g_new(double, graph->num_vertices);
    result->predecessors = g_new(int, graph->num_vertices);
    result->visited = g_new(gboolean, graph->num_vertices);

    // Initialize
    for (int i = 0; i < graph->num_vertices; i++) {
        result->distances[i] = INFINITY_DIST;
        result->predecessors[i] = -1;
        result->visited[i] = FALSE;
    }
    result->distances[source] = 0.0;

    // Main loop
    for (int count = 0; count < graph->num_vertices; count++) {
        // Find minimum distance vertex
        double min_dist = INFINITY_DIST;
        int min_index = -1;

        for (int v = 0; v < graph->num_vertices; v++) {
            if (!result->visited[v] && result->distances[v] < min_dist) {
                min_dist = result->distances[v];
                min_index = v;
            }
        }

        if (min_index == -1) break;  // No more reachable vertices

        result->visited[min_index] = TRUE;

        // Update distances of adjacent vertices
        Edge *edge = graph->vertices[min_index].adj_list;
        while (edge) {
            int v = edge->destination;
            double new_dist = result->distances[min_index] + edge->weight;

            if (!result->visited[v] && new_dist < result->distances[v]) {
                result->distances[v] = new_dist;
                result->predecessors[v] = min_index;
            }
            edge = edge->next;
        }
    }

    return result;
}

// Algorithme de Bellman-Ford - O(V * E)
ShortestPathResult* bellman_ford(Graph *graph, int source, gboolean *has_negative_cycle) {
    if (!graph || source < 0 || source >= graph->num_vertices) return NULL;

    *has_negative_cycle = FALSE;

    ShortestPathResult *result = g_new0(ShortestPathResult, 1);
    result->num_vertices = graph->num_vertices;
    result->source = source;
    result->distances = g_new(double, graph->num_vertices);
    result->predecessors = g_new(int, graph->num_vertices);
    result->visited = g_new(gboolean, graph->num_vertices);

    // Initialize
    for (int i = 0; i < graph->num_vertices; i++) {
        result->distances[i] = INFINITY_DIST;
        result->predecessors[i] = -1;
        result->visited[i] = TRUE;  // Mark all as visited for display
    }
    result->distances[source] = 0.0;

    // Relax edges V-1 times
    for (int i = 0; i < graph->num_vertices - 1; i++) {
        for (int u = 0; u < graph->num_vertices; u++) {
            Edge *edge = graph->vertices[u].adj_list;
            while (edge) {
                int v = edge->destination;
                double new_dist = result->distances[u] + edge->weight;

                if (result->distances[u] != INFINITY_DIST && new_dist < result->distances[v]) {
                    result->distances[v] = new_dist;
                    result->predecessors[v] = u;
                }
                edge = edge->next;
            }
        }
    }

    // Check for negative cycles
    for (int u = 0; u < graph->num_vertices; u++) {
        Edge *edge = graph->vertices[u].adj_list;
        while (edge) {
            int v = edge->destination;
            double new_dist = result->distances[u] + edge->weight;

            if (result->distances[u] != INFINITY_DIST && new_dist < result->distances[v]) {
                *has_negative_cycle = TRUE;
                free_shortest_path_result(result);
                return NULL;
            }
            edge = edge->next;
        }
    }

    return result;
}

// Algorithme de Floyd-Warshall - O(V³)
AllPairsResult* floyd_warshall(Graph *graph) {
    if (!graph) return NULL;

    int n = graph->num_vertices;
    AllPairsResult *result = g_new0(AllPairsResult, 1);
    result->num_vertices = n;

    // Allocate matrices
    result->distances = g_new(double*, n);
    result->next = g_new(int*, n);
    for (int i = 0; i < n; i++) {
        result->distances[i] = g_new(double, n);
        result->next[i] = g_new(int, n);
    }

    // Initialize
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) {
                result->distances[i][j] = 0.0;
                result->next[i][j] = j;
            } else {
                result->distances[i][j] = INFINITY_DIST;
                result->next[i][j] = -1;
            }
        }
    }

    // Fill with edge weights
    for (int u = 0; u < n; u++) {
        Edge *edge = graph->vertices[u].adj_list;
        while (edge) {
            int v = edge->destination;
            result->distances[u][v] = edge->weight;
            result->next[u][v] = v;
            edge = edge->next;
        }
    }

    // Floyd-Warshall algorithm
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if (result->distances[i][k] != INFINITY_DIST &&
                    result->distances[k][j] != INFINITY_DIST) {
                    double new_dist = result->distances[i][k] + result->distances[k][j];
                    if (new_dist < result->distances[i][j]) {
                        result->distances[i][j] = new_dist;
                        result->next[i][j] = result->next[i][k];
                    }
                }
            }
        }
    }

    return result;
}

// Algorithme de Prim pour l'Arbre Couvrant Minimum (MST)
ShortestPathResult* graph_mst_prim(Graph *graph) {
    if (!graph || graph->num_vertices == 0) return NULL;

    ShortestPathResult *result = g_new0(ShortestPathResult, 1);
    result->num_vertices = graph->num_vertices;
    result->distances = g_new(double, graph->num_vertices); // Distances au MST
    result->predecessors = g_new(int, graph->num_vertices);
    result->visited = g_new(gboolean, graph->num_vertices);

    for (int i = 0; i < graph->num_vertices; i++) {
        result->distances[i] = INFINITY_DIST;
        result->predecessors[i] = -1;
        result->visited[i] = FALSE;
    }

    result->distances[0] = 0; // On commence par le premier sommet
    
    for (int count = 0; count < graph->num_vertices; count++) {
        int u = -1;
        double min = INFINITY_DIST;

        for (int i = 0; i < graph->num_vertices; i++) {
            if (!result->visited[i] && result->distances[i] < min) {
                min = result->distances[i];
                u = i;
            }
        }

        if (u == -1) break;
        result->visited[u] = TRUE;

        Edge *edge = graph->vertices[u].adj_list;
        while (edge) {
            int v = edge->destination;
            if (!result->visited[v] && edge->weight < result->distances[v]) {
                result->distances[v] = edge->weight;
                result->predecessors[v] = u;
            }
            edge = edge->next;
        }
    }

    return result;
}

// Layout de Force (Spring Embedder) - Une seule itération
void graph_apply_force_layout(Graph *graph, double width, double height) {
    if (!graph || graph->num_vertices < 2) return;

    double k = sqrt((width * height) / graph->num_vertices); // Distance idéale
    double *dx = g_new0(double, graph->num_vertices);
    double *dy = g_new0(double, graph->num_vertices);

    // Forces de Répulsion (entre tous les sommets)
    for (int i = 0; i < graph->num_vertices; i++) {
        for (int j = 0; j < graph->num_vertices; j++) {
            if (i == j) continue;
            double diff_x = graph->vertices[i].x - graph->vertices[j].x;
            double diff_y = graph->vertices[i].y - graph->vertices[j].y;
            double dist = sqrt(diff_x * diff_x + diff_y * diff_y);
            if (dist < 0.1) dist = 0.1; // Eviter division par zero

            double force = (k * k) / dist;
            dx[i] += (diff_x / dist) * force;
            dy[i] += (diff_y / dist) * force;
        }
    }

    // Forces d'Attraction (le long des arêtes)
    for (int i = 0; i < graph->num_vertices; i++) {
        Edge *edge = graph->vertices[i].adj_list;
        while (edge) {
            int j = edge->destination;
            double diff_x = graph->vertices[i].x - graph->vertices[j].x;
            double diff_y = graph->vertices[i].y - graph->vertices[j].y;
            double dist = sqrt(diff_x * diff_x + diff_y * diff_y);
            if (dist < 0.1) dist = 0.1;

            double force = (dist * dist) / k;
            dx[i] -= (diff_x / dist) * force;
            dy[i] -= (diff_y / dist) * force;
            dx[j] += (diff_x / dist) * force;
            dy[j] += (diff_y / dist) * force;
            
            edge = edge->next;
        }
    }

    // Application des déplacements avec amortissement
    double damping = 0.1;
    for (int i = 0; i < graph->num_vertices; i++) {
        graph->vertices[i].x += dx[i] * damping;
        graph->vertices[i].y += dy[i] * damping;

        // Rester dans les limites
        if (graph->vertices[i].x < 50) graph->vertices[i].x = 50;
        if (graph->vertices[i].x > width - 50) graph->vertices[i].x = width - 50;
        if (graph->vertices[i].y < 50) graph->vertices[i].y = 50;
        if (graph->vertices[i].y > height - 50) graph->vertices[i].y = height - 50;
    }

    g_free(dx);
    g_free(dy);
}

// Reconstruct path from Dijkstra/Bellman-Ford result
GString* reconstruct_path(ShortestPathResult *result, int target) {
    GString *path = g_string_new("");

    if (!result || target < 0 || target >= result->num_vertices) {
        g_string_append(path, "Chemin invalide");
        return path;
    }

    if (result->distances[target] >= INFINITY_DIST) {
        g_string_append(path, "Aucun chemin");
        return path;
    }

    // Build path backwards
    int *path_array = g_new(int, result->num_vertices);
    int path_length = 0;
    int current = target;

    while (current != -1) {
        path_array[path_length++] = current;
        if (current == result->source) break;
        current = result->predecessors[current];
    }

    // Print path
    if (path_length > 0) {
        for (int i = path_length - 1; i >= 0; i--) {
            g_string_append_printf(path, "%d", path_array[i]);
            if (i > 0) g_string_append(path, " → ");
        }
    }

    g_free(path_array);
    return path;
}

// Reconstruct path from Floyd-Warshall result
GString* reconstruct_path_floyd(AllPairsResult *result, int source, int target) {
    GString *path = g_string_new("");

    if (!result || source < 0 || source >= result->num_vertices ||
        target < 0 || target >= result->num_vertices) {
        g_string_append(path, "Chemin invalide");
        return path;
    }

    if (result->distances[source][target] >= INFINITY_DIST) {
        g_string_append(path, "Aucun chemin");
        return path;
    }

    // Build path
    int current = source;
    g_string_append_printf(path, "%d", current);

    while (current != target) {
        current = result->next[current][target];
        if (current == -1) {
            g_string_assign(path, "Chemin invalide");
            return path;
        }
        g_string_append_printf(path, " → %d", current);
    }

    return path;
}


// =========================================================================
//                    TREE VISUALIZATION WITH CAIRO
// =========================================================================

// Draw binary tree connections (lines) recursively - FIRST PASS
// Draw binary tree (lines connecting nodes)
static void draw_binary_tree_lines(cairo_t *cr, BinaryTreeNode *node, double x, double y, double h_spacing, double v_spacing, double scale) {
    if (!node) return;

    cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
    cairo_set_line_width(cr, 1.5 * scale);

    if (node->left) {
        double child_x = x - h_spacing;
        double child_y = y + v_spacing;
        cairo_move_to(cr, x, y);
        cairo_line_to(cr, child_x, child_y);
        cairo_stroke(cr);
        draw_binary_tree_lines(cr, node->left, child_x, child_y, h_spacing / 2, v_spacing, scale);
    }

    if (node->right) {
        double child_x = x + h_spacing;
        double child_y = y + v_spacing;
        cairo_move_to(cr, x, y);
        cairo_line_to(cr, child_x, child_y);
        cairo_stroke(cr);
        draw_binary_tree_lines(cr, node->right, child_x, child_y, h_spacing / 2, v_spacing, scale);
    }
}

static void draw_binary_tree_nodes(cairo_t *cr, BinaryTreeNode *node, double x, double y, double h_spacing, double v_spacing, const gchar *type, double scale) {
    if (!node) return;

    // Draw value text first to measure size
    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    
    // ENHANCED Adaptive node radius with SCALE factor
    size_t text_len = strlen(buffer);
    double base_radius = 25.0 * scale;  // Scale base radius
    
    // Progressive scaling for longer values
    double node_radius = base_radius;
    if (text_len > 5) {
        node_radius += (text_len - 5) * 2.5 * scale;
    }
    if (text_len > 15) {
        node_radius += (text_len - 15) * 1.5 * scale;
    }
    double max_radius = 80.0 * scale;
    if (node_radius > max_radius) node_radius = max_radius;
    
    // ENHANCED Adaptive font size with SCALE
    double font_size = 14.0 * scale;
    if (text_len > 8) font_size = 12.0 * scale;
    if (text_len > 12) font_size = 10.0 * scale;
    if (text_len > 18) font_size = 9.0 * scale;
    if (text_len > 25) font_size = 8.0 * scale;
    if (text_len > 35) font_size = 7.0 * scale;
    
    // Minimum font size for readability
    if (font_size < 6.0) font_size = 6.0;

    cairo_new_path(cr);

    // Draw node circle with gradient
    cairo_pattern_t *pat = cairo_pattern_create_radial(x - 5 * scale, y - 5 * scale, 5 * scale, x, y, node_radius);
    cairo_pattern_add_color_stop_rgb(pat, 0, 0.4, 0.7, 1.0);
    cairo_pattern_add_color_stop_rgb(pat, 1, 0.2, 0.5, 0.9);

    cairo_arc(cr, x, y, node_radius, 0, 2 * M_PI);
    cairo_set_source(cr, pat);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // Node border (thicker for larger nodes)
    cairo_set_source_rgb(cr, 0.1, 0.3, 0.6);
    cairo_set_line_width(cr, (node_radius > 40 * scale ? 2.5 : 2.0) * scale);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, font_size);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);

    cairo_text_extents_t extents;
    cairo_text_extents(cr, buffer, &extents);
    
    // Multi-line text for extremely long values (only if scale allows)
    if (scale > 0.5 && text_len > 30 && extents.width > node_radius * 1.8) {
        char line1[50], line2[50];
        size_t mid = text_len / 2;
        strncpy(line1, buffer, mid);
        line1[mid] = '\0';
        strcpy(line2, buffer + mid);
        
        cairo_text_extents(cr, line1, &extents);
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y - 5 * scale);
        cairo_show_text(cr, line1);
        
        cairo_text_extents(cr, line2, &extents);
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y + 8 * scale);
        cairo_show_text(cr, line2);
    } else {
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y - extents.height / 2 - extents.y_bearing);
        cairo_show_text(cr, buffer);
    }

    // Recursively draw left and right subtrees
    if (node->left) {
        draw_binary_tree_nodes(cr, node->left, x - h_spacing, y + v_spacing, h_spacing / 2, v_spacing, type, scale);
    }

    if (node->right) {
        draw_binary_tree_nodes(cr, node->right, x + h_spacing, y + v_spacing, h_spacing / 2, v_spacing, type, scale);
    }
}

// Main function to draw a binary tree with AUTO-ZOOM
static void draw_binary_tree(cairo_t *cr, BinaryTreeNode *root, double x, double y, double width, double height, const gchar *type) {
    if (!root) return;

    // Use existing binary_tree_depth function
    BinaryTree temp_tree;
    temp_tree.root = root;
    size_t depth = binary_tree_depth(&temp_tree);
    if (depth == 0) depth = 1;
    
    // Calculate required dimensions at scale 1.0
    double leaves = pow(2.0, (double)(depth - 1));
    double node_width = 50.0;  // Base node diameter
    double required_width = leaves * node_width * 1.5;  // With spacing between nodes
    double required_height = depth * 80.0 + 50.0;  // Vertical spacing per level
    
    // Calculate scale to fit both width and height
    double scale_w = (width - 40) / required_width;   // Leave margin
    double scale_h = (height - 60) / required_height; // Leave margin for top
    double scale = (scale_w < scale_h) ? scale_w : scale_h;
    
    // Clamp scale between reasonable bounds
    if (scale > 1.0) scale = 1.0;  // Don't zoom in beyond 100%
    if (scale < 0.05) scale = 0.05; // Minimum 5%
    
    // Calculate actual dimensions with scale
    double actual_width = required_width * scale;
    double actual_height = required_height * scale;
    
    // Center the tree in the drawing area
    double start_x = width / 2.0;
    double start_y = 40.0 * scale + 30.0;  // Top margin
    
    // Initial horizontal spacing = half of total tree width at root level
    double h_spacing = actual_width / 4.0;
    double v_spacing = 70.0 * scale;

    // First pass: draw all lines (connections)
    draw_binary_tree_lines(cr, root, start_x, start_y, h_spacing, v_spacing, scale);

    // Second pass: draw all nodes (circles + text)
    draw_binary_tree_nodes(cr, root, start_x, start_y, h_spacing, v_spacing, type, scale);
}

// Draw N-ary tree connections (lines) recursively - FIRST PASS
static void draw_nary_tree_lines(cairo_t *cr, NaryTreeNode *node, double x, double y, double h_spacing, double v_spacing, int max_children) {
    if (!node) return;

    const double node_radius = 25.0;

    // Draw connections to children
    if (node->num_children > 0) {
        double total_width = h_spacing * (node->num_children - 1);
        double start_x = x - total_width / 2;

        for (int i = 0; i < node->num_children; i++) {
            double child_x = start_x + i * h_spacing;
            double child_y = y + v_spacing;

            cairo_new_path(cr);  // Start fresh path
            cairo_set_source_rgb(cr, 0.4, 0.4, 0.4);
            cairo_set_line_width(cr, 2.0);
            cairo_move_to(cr, x, y + node_radius);
            cairo_line_to(cr, child_x, child_y - node_radius);
            cairo_stroke(cr);

            // Recursively draw lines for this subtree
            draw_nary_tree_lines(cr, node->children[i], child_x, child_y, h_spacing / max_children, v_spacing, max_children);
        }
    }
}

// Draw N-ary tree nodes recursively - SECOND PASS
static void draw_nary_tree_nodes(cairo_t *cr, NaryTreeNode *node, double x, double y, double h_spacing, double v_spacing, const gchar *type, int max_children) {
    if (!node) return;

    // Draw value text first to measure size
    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    
    // ENHANCED Adaptive node radius based on text length
    size_t text_len = strlen(buffer);
    double base_radius = 25.0;
    
    // Progressive scaling for longer values
    double node_radius = base_radius;
    if (text_len > 5) {
        node_radius += (text_len - 5) * 2.5;
    }
    if (text_len > 15) {
        node_radius += (text_len - 15) * 1.5;
    }
    if (node_radius > 80.0) node_radius = 80.0;
    
    // ENHANCED Adaptive font size
    double font_size = 14.0;
    if (text_len > 8) font_size = 12.0;
    if (text_len > 12) font_size = 10.0;
    if (text_len > 18) font_size = 9.0;
    if (text_len > 25) font_size = 8.0;
    if (text_len > 35) font_size = 7.0;

    cairo_new_path(cr);

    // Draw node circle with gradient (orange tones for N-ary)
    cairo_pattern_t *pat = cairo_pattern_create_radial(x - 5, y - 5, 5, x, y, node_radius);
    cairo_pattern_add_color_stop_rgb(pat, 0, 0.9, 0.6, 0.2);
    cairo_pattern_add_color_stop_rgb(pat, 1, 0.8, 0.4, 0.1);

    cairo_arc(cr, x, y, node_radius, 0, 2 * M_PI);
    cairo_set_source(cr, pat);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // Node border
    cairo_set_source_rgb(cr, 0.6, 0.3, 0.05);
    cairo_set_line_width(cr, node_radius > 40 ? 2.5 : 2.0);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, font_size);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);

    cairo_text_extents_t extents;
    cairo_text_extents(cr, buffer, &extents);
    
    // Multi-line text for extremely long values
    if (text_len > 30 && extents.width > node_radius * 1.8) {
        char line1[50], line2[50];
        size_t mid = text_len / 2;
        strncpy(line1, buffer, mid);
        line1[mid] = '\0';
        strcpy(line2, buffer + mid);
        
        cairo_text_extents(cr, line1, &extents);
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y - 5);
        cairo_show_text(cr, line1);
        
        cairo_text_extents(cr, line2, &extents);
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y + 8);
        cairo_show_text(cr, line2);
    } else {
        cairo_move_to(cr, x - extents.width / 2 - extents.x_bearing, y - extents.height / 2 - extents.y_bearing);
        cairo_show_text(cr, buffer);
    }

    // Recursively draw children nodes
    if (node->num_children > 0) {
        double total_width = h_spacing * (node->num_children - 1);
        double start_x = x - total_width / 2;

        for (int i = 0; i < node->num_children; i++) {
            double child_x = start_x + i * h_spacing;
            double child_y = y + v_spacing;
            draw_nary_tree_nodes(cr, node->children[i], child_x, child_y, h_spacing / max_children, v_spacing, type, max_children);
        }
    }
}

// Main function to draw N-ary tree - calls both passes
static void draw_nary_tree_node(cairo_t *cr, NaryTreeNode *node, double x, double y, double h_spacing, double v_spacing, const gchar *type, int max_children) {
    if (!node) return;

    // FIRST PASS: Draw all lines (they will appear behind)
    draw_nary_tree_lines(cr, node, x, y, h_spacing, v_spacing, max_children);

    // SECOND PASS: Draw all nodes (they will appear on top)
    draw_nary_tree_nodes(cr, node, x, y, h_spacing, v_spacing, type, max_children);
}

// Cairo draw callback for trees
static gboolean draw_tree_callback(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppData *app_data = (AppData *)data;
    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);

    // Background
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    // Get tree type
    const gchar *tree_type = app_data->tree_type_combo ?
        gtk_combo_box_text_get_active_text(app_data->tree_type_combo) : "Binaire";

    if (!tree_type) tree_type = "Binaire";

    if (g_strcmp0(tree_type, "Binaire") == 0 || g_strcmp0(tree_type, "Arbre Binaire") == 0) {
        if (app_data->current_binary_tree && app_data->current_binary_tree->root) {
            draw_binary_tree(cr, app_data->current_binary_tree->root,
                           width / 2, 50, width, height,
                           app_data->current_binary_tree->element_type);
        } else {
            // No tree message
            cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_ITALIC, CAIRO_FONT_WEIGHT_NORMAL);
            cairo_set_font_size(cr, 14);
            cairo_move_to(cr, width / 2 - 100, height / 2);
            cairo_show_text(cr, "Aucun arbre genere");
        }
    } else {
        // N-aire
        if (app_data->current_nary_tree && app_data->current_nary_tree->root) {
            draw_nary_tree_node(cr, app_data->current_nary_tree->root,
                               width / 2, 50, width / 3, 80,
                               app_data->current_nary_tree->element_type,
                               app_data->current_nary_tree->max_children);
        } else {
            cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_ITALIC, CAIRO_FONT_WEIGHT_NORMAL);
            cairo_set_font_size(cr, 14);
            cairo_move_to(cr, width / 2 - 100, height / 2);
            cairo_show_text(cr, "Aucun arbre genere");
        }
    }

    return TRUE;
}

// ****************************************************************************
//                    GRAPH VISUALIZATION WITH CAIRO
// ****************************************************************************

// Helper functions for coloring

// Helper to get color from ID (Golden Angle approximation)
static void get_node_color(int id, double *r, double *g, double *b) {
    double hue = (id * 137.508); // angle in degrees
    while (hue >= 360.0) hue -= 360.0;

    // HSV to RGB (S=0.6, V=0.9 for nice pastel/vibrant look)
    double s = 0.65;
    double v = 0.95;

    double c = v * s;
    double x = c * (1 - fabs(fmod(hue / 60.0, 2) - 1));
    double m = v - c;

    if (hue >= 0 && hue < 60) { *r = c; *g = x; *b = 0; }
    else if (hue >= 60 && hue < 120) { *r = x; *g = c; *b = 0; }
    else if (hue >= 120 && hue < 180) { *r = 0; *g = c; *b = x; }
    else if (hue >= 180 && hue < 240) { *r = 0; *g = x; *b = c; }
    else if (hue >= 240 && hue < 300) { *r = x; *g = 0; *b = c; }
    else { *r = c; *g = 0; *b = x; }

    *r += m; *g += m; *b += m;
}

// Draw dynamic Vertex
static void draw_vertex(cairo_t *cr, Vertex *vertex, gboolean is_highlighted, gboolean is_source, gboolean is_target) {
    double radius = 22.0;
    cairo_pattern_t *pat;

    if (is_source) {
        pat = cairo_pattern_create_radial(vertex->x - 5, vertex->y - 5, 5, vertex->x, vertex->y, radius);
        cairo_pattern_add_color_stop_rgb(pat, 0, 0.2, 0.9, 0.3); // Greenish
        cairo_pattern_add_color_stop_rgb(pat, 1, 0.1, 0.7, 0.1);
    } else if (is_target) {
        pat = cairo_pattern_create_radial(vertex->x - 5, vertex->y - 5, 5, vertex->x, vertex->y, radius);
        cairo_pattern_add_color_stop_rgb(pat, 0, 0.9, 0.3, 0.3); // Reddish
        cairo_pattern_add_color_stop_rgb(pat, 1, 0.7, 0.1, 0.1);
    } else if (is_highlighted) {
        pat = cairo_pattern_create_radial(vertex->x - 5, vertex->y - 5, 5, vertex->x, vertex->y, radius);
        cairo_pattern_add_color_stop_rgb(pat, 0, 1.0, 0.8, 0.2); // Orange/Gold
        cairo_pattern_add_color_stop_rgb(pat, 1, 0.9, 0.6, 0.1);
    } else {
        // Dynamic Color based on ID
        double r, g, b;
        get_node_color(vertex->id, &r, &g, &b);
        pat = cairo_pattern_create_radial(vertex->x - 8, vertex->y - 8, 2, vertex->x, vertex->y, radius);
        cairo_pattern_add_color_stop_rgb(pat, 0, r + 0.1, g + 0.1, b + 0.1); // Highlight
        cairo_pattern_add_color_stop_rgb(pat, 1, r, g, b); // Base
    }

    // Glow effect for special states
    if (is_highlighted || is_source || is_target) {
        cairo_save(cr);
        if (is_source) cairo_set_source_rgba(cr, 0.2, 0.9, 0.3, 0.3);
        else if (is_target) cairo_set_source_rgba(cr, 0.9, 0.3, 0.3, 0.3);
        else cairo_set_source_rgba(cr, 1.0, 0.8, 0.1, 0.4);
        
        cairo_arc(cr, vertex->x, vertex->y, radius + 6, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    // Shadow
    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.15);
    cairo_arc(cr, vertex->x + 4, vertex->y + 4, radius, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // Main Circle with better gradient
    cairo_arc(cr, vertex->x, vertex->y, radius, 0, 2 * M_PI);
    cairo_set_source(cr, pat);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // High-tech ring
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.7);
    cairo_set_line_width(cr, 2.5);
    cairo_stroke_preserve(cr);

    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.4);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // Label with better shadow
    cairo_select_font_face(cr, "Inter", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13);

    cairo_text_extents_t extents;
    cairo_text_extents(cr, vertex->label, &extents);

    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.6);
    cairo_move_to(cr, vertex->x - extents.width / 2 - extents.x_bearing + 1,
                      vertex->y - extents.height / 2 - extents.y_bearing + 1);
    cairo_show_text(cr, vertex->label);
    cairo_restore(cr);

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_move_to(cr, vertex->x - extents.width / 2 - extents.x_bearing,
                      vertex->y - extents.height / 2 - extents.y_bearing);
    cairo_show_text(cr, vertex->label);
}

// Helper to check if reverse edge exists
static gboolean has_reverse_edge(Graph *graph, int src, int dest) {
    if (!graph || src < 0 || dest < 0) return FALSE;
    Edge *e = graph->vertices[dest].adj_list;
    while (e) {
        if (e->destination == src) return TRUE;
        e = e->next;
    }
    return FALSE;
}

// Draw edge with improvements (Curved, Better Arrows, Stopped at Node Boundary)
static void draw_edge(cairo_t *cr, double start_x, double start_y, double end_x, double end_y,
                     double weight, gboolean is_directed, gboolean is_highlighted, gboolean is_curved) {

    double node_radius = 20.0; // Standard radius
    double dx = end_x - start_x;
    double dy = end_y - start_y;
    double dist = sqrt(dx * dx + dy * dy);

    if (dist < node_radius * 2) return; // Too close to draw

    // Adjust start/end points to stop at node boundaries
    double cos_a = dx / dist;
    double sin_a = dy / dist;

    // Default: Straight line endpoints
    double x1 = start_x; // + node_radius * cos_a; // We can start from center usually, covered by node
    double y1 = start_y; // + node_radius * sin_a;
    double x2 = end_x - node_radius * cos_a; // End at boundary for arrow
    double y2 = end_y - node_radius * sin_a;

    // Arrow settings
    double arrow_len = 12.0;
    double arrow_angle = M_PI / 6; // 30 degrees

    if (is_highlighted) {
        // Double glow for "Incroyable" effect
        cairo_save(cr);
        cairo_set_source_rgba(cr, 1.0, 0.6, 0.1, 0.2);
        cairo_set_line_width(cr, 8.0);
        cairo_new_path(cr);
        cairo_move_to(cr, x1, y1);
        cairo_line_to(cr, x2, y2);
        cairo_stroke(cr);
        
        cairo_set_source_rgba(cr, 1.0, 0.4, 0.0, 0.4);
        cairo_set_line_width(cr, 5.0);
        cairo_new_path(cr);
        cairo_move_to(cr, x1, y1);
        cairo_line_to(cr, x2, y2);
        cairo_stroke(cr);
        cairo_restore(cr);

        cairo_set_source_rgb(cr, 1.0, 0.4, 0.0); // Vivid orange
        cairo_set_line_width(cr, 2.5);
    } else {
        cairo_set_source_rgb(cr, 0.6, 0.6, 0.6); // Modern gray
        cairo_set_line_width(cr, 1.2);
    }

    if (is_curved) {
        // Curve Logic for bidirectional edges (Offset to the right)
        // Control point calculation
        double mid_x = (start_x + end_x) / 2;
        double mid_y = (start_y + end_y) / 2;

        // Perpendicular vector (Rotation 90 deg: -y, x)
        double perp_x = -dy;
        double perp_y = dx;

        // Offset amount (Curve depth)
        double offset = 40.0;
        double cp_x = mid_x + (perp_x / dist) * offset;
        double cp_y = mid_y + (perp_y / dist) * offset;

        // Quadratic to Cubic Bezier conversion for Cairo
        double c1x = start_x + (2.0/3.0)*(cp_x - start_x);
        double c1y = start_y + (2.0/3.0)*(cp_y - start_y);
        double c2x = end_x + (2.0/3.0)*(cp_x - end_x);
        double c2y = end_y + (2.0/3.0)*(cp_y - end_y);

        // Draw Curve
        cairo_new_path(cr);
        cairo_move_to(cr, start_x, start_y);
        cairo_curve_to(cr, c1x, c1y, c2x, c2y, end_x, end_y);
        cairo_stroke(cr);

        // Arrow calculation at the end of the curve
        if (is_directed) {
            // Tangent at end (vector from Control Point to End)
            // Actually CP is virtual for quadratic, let's use c2->end approx or derivative
            // Derivative at t=1 for cubic is 3*(P3 - P2) = 3*(End - C2)
            double tan_x = end_x - c2x;
            double tan_y = end_y - c2y;
            double tan_angle = atan2(tan_y, tan_x);

            // Re-calculate tip position strictly on boundary based on approach angle
            // Note: end_x/y passed to function are Center, but we want to fail at radius.
            // But the curve goes to Center. We need to back off along the curve.
            // Simplifying: Draw arrow at 'end' but oriented by tangent

            // Adjust arrow tip to be at boundary
            double tip_x = end_x - node_radius * cos(tan_angle);
            double tip_y = end_y - node_radius * sin(tan_angle);

            // Draw Filled Arrow
            cairo_new_path(cr);
            cairo_move_to(cr, tip_x, tip_y);
            cairo_line_to(cr, tip_x - arrow_len * cos(tan_angle - arrow_angle),
                              tip_y - arrow_len * sin(tan_angle - arrow_angle));
            cairo_line_to(cr, tip_x - arrow_len * cos(tan_angle + arrow_angle),
                              tip_y - arrow_len * sin(tan_angle + arrow_angle));
            cairo_close_path(cr);
            cairo_fill(cr);

            // Label pos (Midpoint of curve is roughly CP/2 + Mid/2... actually T=0.5)
            // Bezier(0.5) = 0.25*P0 + 0.5*P1 + 0.25*P2 (Quadratic)
            // P1 is cp_x, cp_y
            // Label at peak of curve
            double lbl_x = 0.25*start_x + 0.5*cp_x + 0.25*end_x;
            double lbl_y = 0.25*start_y + 0.5*cp_y + 0.25*end_y;

            // Draw Weight
            char weight_text[32];
            g_snprintf(weight_text, sizeof(weight_text), "%.0f", weight);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 11);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.8);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, weight_text, &ext);
            cairo_rectangle(cr, lbl_x - ext.width/2 -2, lbl_y - ext.height/2 -2, ext.width+4, ext.height+4);
            cairo_fill(cr);

            cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
            cairo_move_to(cr, lbl_x - ext.width/2, lbl_y + ext.height/2);
            cairo_show_text(cr, weight_text);
        }

    } else {
        // Straight Line
        cairo_new_path(cr);
        cairo_move_to(cr, start_x, start_y);
        cairo_line_to(cr, end_x, end_y); // Draw all the way to center (covered by node) or boundary?
        // Let's draw to center so it's clean, but arrow at boundary.
        cairo_stroke(cr);

        if (is_directed) {
            double angle = atan2(dy, dx);

            // Arrow Tip at boundary
            double tip_x = end_x - node_radius * cos(angle);
            double tip_y = end_y - node_radius * sin(angle);

            cairo_new_path(cr);
            cairo_move_to(cr, tip_x, tip_y);
            cairo_line_to(cr, tip_x - arrow_len * cos(angle - arrow_angle),
                              tip_y - arrow_len * sin(angle - arrow_angle));
            cairo_line_to(cr, tip_x - arrow_len * cos(angle + arrow_angle),
                              tip_y - arrow_len * sin(angle + arrow_angle));

            cairo_close_path(cr);
            cairo_fill(cr);
        }

        // Draw weight label (Midpoint)
        double mid_x = (start_x + end_x) / 2;
        double mid_y = (start_y + end_y) / 2;

        // Slight offset for visibility
        double perp_x = -dy / dist * 12;
        double perp_y = dx / dist * 12;

        char weight_text[32];
        g_snprintf(weight_text, sizeof(weight_text), "%.0f", weight);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11);

        // Background
        cairo_text_extents_t ext;
        cairo_text_extents(cr, weight_text, &ext);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.8);
        cairo_rectangle(cr, mid_x + perp_x - ext.width/2 -2, mid_y + perp_y - ext.height/2 -2, ext.width+4, ext.height+4);
        cairo_fill(cr);

        // Text
        cairo_set_source_rgb(cr, 0.1, 0.1, 0.1);
        cairo_move_to(cr, mid_x + perp_x - ext.width/2, mid_y + perp_y + ext.height/2);
        cairo_show_text(cr, weight_text);
    } // end else (straight line)
} // end draw_edge

// Check if edge is on highlighted path
static gboolean is_edge_highlighted(ShortestPathResult *result, int from, int to, int target) {
    if (!result) return FALSE;

    // MST Mode: target is -1, predecessors contains edges
    if (target < 0) {
        if (result->predecessors[to] == from || result->predecessors[from] == to) return TRUE;
        return FALSE;
    }

    // Path Mode: trace back from target
    int current = target;
    while (current != -1 && current != result->source) {
        int pred = result->predecessors[current];
        if (pred == from && current == to) return TRUE;
        current = pred;
    }
    return FALSE;
}

// Draw complete graph with Responsive (Zoom-to-Fit) Logic
static void draw_graph(cairo_t *cr, Graph *graph, ShortestPathResult *path_result,
                      int highlight_target, guint width, guint height) {
    if (!graph || graph->num_vertices == 0) {
        cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_ITALIC, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 16);
        cairo_move_to(cr, width / 2 - 100, height / 2);
        cairo_show_text(cr, "Aucun graphe genere");
        return;
    }

    cairo_save(cr); // Save state before transform

    // --- RESPONSIVE LOGIC ---
    // Calculate Bounding Box
    double min_x = 100000, max_x = -100000;
    double min_y = 100000, max_y = -100000;

    for (int i = 0; i < graph->num_vertices; i++) {
        double vx = graph->vertices[i].x;
        double vy = graph->vertices[i].y;
        if (vx < min_x) min_x = vx;
        if (vx > max_x) max_x = vx;
        if (vy < min_y) min_y = vy;
        if (vy > max_y) max_y = vy;
    }

    // If only one node or weird coords, fallback
    if (min_x > max_x) { min_x = 0; max_x = width; min_y = 0; max_y = height; }

    double graph_w = max_x - min_x;
    double graph_h = max_y - min_y;
    double graph_cx = (min_x + max_x) / 2.0;
    double graph_cy = (min_y + max_y) / 2.0; // Center of mass

    // Target Fit (keep margin)
    double margin = 80.0;
    double target_w = width - 2 * margin;
    double target_h = height - 2 * margin;

    // Determine Scale Factor (fit within)
    double scale = 1.0;
    if (graph_w > 1.0 && graph_h > 1.0) { // Avoid div by zero
        double scale_x = target_w / graph_w;
        double scale_y = target_h / graph_h;
        scale = fmin(scale_x, scale_y);
    }

    // Cap scale to avoid HUGE nodes for single items (max 2x zoom)
    if (graph->num_vertices < 5) {
         if (scale > 1.5) scale = 1.5;
    } else {
         if (scale > 2.0) scale = 2.0;
    }
    // Don't shrink too much if not necessary
    if (scale < 0.1) scale = 0.1;

    // Translate to center, Scale, Translate back center of mass
    // We want Grpah Center (graph_cx, graph_cy) to be at Screen Center (width/2, height/2)

    cairo_translate(cr, width/2.0, height/2.0);
    cairo_scale(cr, scale, scale);
    cairo_translate(cr, -graph_cx, -graph_cy);

    // ------------------------

    // Draw all edges first
    for (int i = 0; i < graph->num_vertices; i++) {
        Edge *edge = graph->vertices[i].adj_list;
        while (edge) {
            int dest = edge->destination;

            // For undirected graphs, only draw each edge once (i < dest)
            if (!graph->is_directed && i > dest) {
                edge = edge->next;
                continue;
            }

            gboolean is_highlighted = is_edge_highlighted(path_result, i, dest, highlight_target);

            // Check for bidirectional connection (A->B and B->A)
            gboolean is_bidirectional = FALSE;
            if (graph->is_directed && has_reverse_edge(graph, i, dest)) {
                is_bidirectional = TRUE;
            }

            if (is_bidirectional) {
                // If bidirectional loop logic:
                // Only process these pairs once (e.g. when i < dest)
                if (i > dest) {
                     edge = edge->next;
                     continue;
                }

                // Draw as single "Merged" line:
                // Treat as undirected (no arrow) + Straight (no curve)
                // Note: We use the weight of A->B.
                draw_edge(cr, graph->vertices[i].x, graph->vertices[i].y,
                             graph->vertices[dest].x, graph->vertices[dest].y,
                             edge->weight, FALSE, is_highlighted, FALSE);

            } else {
                // One-way edge: Directed Arrow + Straight
                draw_edge(cr, graph->vertices[i].x, graph->vertices[i].y,
                             graph->vertices[dest].x, graph->vertices[dest].y,
                             edge->weight, graph->is_directed, is_highlighted, FALSE);
            }


            edge = edge->next;
        }
    }

    // Draw all vertices
    for (int i = 0; i < graph->num_vertices; i++) {
        gboolean is_highlighted = FALSE;
        gboolean is_source = FALSE;
        gboolean is_target = FALSE;

        if (path_result) {
            is_source = (i == path_result->source);
            is_target = (i == highlight_target);

            // Check if on path
            int current = highlight_target;
            while (current != -1 && current != path_result->source) {
                if (current == i) {
                    is_highlighted = TRUE;
                    break;
                }
                current = path_result->predecessors[current];
            }
            if (current == i) is_highlighted = TRUE;
        }

        draw_vertex(cr, &graph->vertices[i], is_highlighted, is_source, is_target);
    }

    cairo_restore(cr); // Restore separate from transform
}

// Cairo draw callback for graphs
static gboolean draw_graph_callback(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppData *app_data = (AppData *)data;
    double width = (double)gtk_widget_get_allocated_width(widget);
    double height = (double)gtk_widget_get_allocated_height(widget);

    // Modern background color
    cairo_set_source_rgba(cr, 248.0/255.0, 248.0/255.0, 248.0/255.0, 1.0);
    cairo_paint(cr);

    // Subtle Grid for "Incroyable" aesthetic
    cairo_set_source_rgba(cr, 0.9, 0.9, 0.9, 0.5);
    cairo_set_line_width(cr, 0.5);
    for (double i = 0; i < width; i += 40.0) {
        cairo_move_to(cr, i, 0);
        cairo_line_to(cr, i, height);
    }
    for (double i = 0; i < height; i += 40.0) {
        cairo_move_to(cr, 0, i);
        cairo_line_to(cr, width, i);
    }
    cairo_stroke(cr);

    if (app_data && app_data->current_graph) {
        draw_graph(cr, app_data->current_graph, app_data->current_path_result,
                   app_data->highlight_target, (guint)width, (guint)height);
    }

    return TRUE;
}


// =========================================================================
//                    TREE UI CALLBACKS
// =========================================================================

// Helper to find maximum value length in binary tree
static size_t get_max_value_length_binary(BinaryTreeNode *node, const gchar *type) {
    if (!node) return 0;
    
    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    size_t len = strlen(buffer);
    
    size_t left_max = get_max_value_length_binary(node->left, type);
    size_t right_max = get_max_value_length_binary(node->right, type);
    
    if (left_max > len) len = left_max;
    if (right_max > len) len = right_max;
    
    return len;
}

// Helper to find maximum value length in N-ary tree
static size_t get_max_value_length_nary(NaryTreeNode *node, const gchar *type) {
    if (!node) return 0;
    
    char buffer[100];
    format_tree_value(node->data, type, buffer, sizeof(buffer));
    size_t len = strlen(buffer);
    
    for (int i = 0; i < node->num_children; i++) {
        size_t child_max = get_max_value_length_nary(node->children[i], type);
        if (child_max > len) len = child_max;
    }
    
    return len;
}

// Helper to resize drawing area based on tree size
static void update_drawing_area_size(AppData *app_data) {
    if (!app_data || !app_data->tree_drawing_area) return;

    // Use a fixed standard size for the drawing area
    // This allows the draw function's auto-zoom logic to fit the tree within this area
    // instead of expanding the area and creating scrollbars.
    guint req_width = 1100;
    guint req_height = 700;

    // Set size request triggers update in ScrolledWindow
    gtk_widget_set_size_request(app_data->tree_drawing_area, req_width, req_height);
    gtk_widget_queue_draw(app_data->tree_drawing_area);
}

// Toggle between random and manual input modes for trees
static void on_tree_input_mode_toggled(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))) return;

    const gchar *label = gtk_button_get_label(GTK_BUTTON(widget));

    if (g_strcmp0(label, "Aléatoire") == 0) {
        app_data->tree_input_mode = 0;
        gtk_widget_show(app_data->tree_random_controls);
        gtk_widget_hide(app_data->tree_manual_controls);
    } else if (g_strcmp0(label, "Manuel") == 0) {
        app_data->tree_input_mode = 1;
        gtk_widget_hide(app_data->tree_random_controls);
        gtk_widget_show(app_data->tree_manual_controls);
    }
}

// Manual insertion callback
static void on_tree_manual_insert_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    const gchar *value_text = gtk_entry_get_text(GTK_ENTRY(app_data->tree_manual_value_entry));
    if (!value_text || strlen(value_text) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
            "Veuillez saisir une valeur.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    const gchar *data_type = gtk_combo_box_text_get_active_text(app_data->tree_data_type_combo);
    const gchar *tree_type = gtk_combo_box_text_get_active_text(app_data->tree_type_combo);
    if (!data_type) data_type = "Entiers (Int)";
    if (!tree_type) tree_type = "Binaire";

    size_t element_size;
    int (*compare_func)(const void *, const void *);
    get_type_info(data_type, &element_size, &compare_func);

    void *value = malloc(element_size);
    if (!value) return;

    // Parse value based on type
    if (g_strcmp0(data_type, "Entiers (Int)") == 0) {
        *(int *)value = atoi(value_text);
    } else if (g_strcmp0(data_type, "Reels (Float)") == 0 || g_strcmp0(data_type, "Réels (Float)") == 0) {
        *(float *)value = (float)atof(value_text);
    } else if (g_strcmp0(data_type, "Caracteres (Char)") == 0 || g_strcmp0(data_type, "Caractères (Char)") == 0) {
        *(char *)value = value_text[0];
    } else if (g_strcmp0(data_type, "Chaines de Caracteres") == 0 || g_strcmp0(data_type, "Chaîne de Caractères") == 0) {
        *(char **)value = g_strdup(value_text);
    }

    // Create tree if doesn't exist
    if (g_strcmp0(tree_type, "Binaire") == 0 || g_strcmp0(tree_type, "Arbre Binaire") == 0) {
        if (!app_data->current_binary_tree) {
            app_data->current_binary_tree = binary_tree_create(data_type);
        }
        binary_tree_insert(app_data->current_binary_tree, value);
        
        // Update info
        GString *info = g_string_new("=== Valeur Ajoutée Manuellement ===\n\n");
        char buffer[100];
        format_tree_value(value, data_type, buffer, sizeof(buffer));
        g_string_append_printf(info, "Valeur: %s\n", buffer);
        g_string_append_printf(info, "Taille: %lu nœuds\n", app_data->current_binary_tree->size);
        g_string_append_printf(info, "Profondeur: %lu\n\n", binary_tree_depth(app_data->current_binary_tree));
        g_string_append(info, "La valeur a été insérée selon l'ordre de niveau.\n");
        
        GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
        gtk_text_buffer_set_text(text_buffer, info->str, -1);
        g_string_free(info, TRUE);
    } else {
        int degree = gtk_spin_button_get_value_as_int(app_data->tree_degree_input);
        if (!app_data->current_nary_tree) {
            app_data->current_nary_tree = nary_tree_create(data_type, degree);
        }
        nary_tree_insert(app_data->current_nary_tree, value);
        
        // Update info
        GString *info = g_string_new("=== Valeur Ajoutée Manuellement ===\n\n");
        char buffer[100];
        format_tree_value(value, data_type, buffer, sizeof(buffer));
        g_string_append_printf(info, "Valeur: %s\n", buffer);
        g_string_append_printf(info, "Degré: %d\n", app_data->current_nary_tree->max_children);
        g_string_append_printf(info, "Taille: %lu nœuds\n", app_data->current_nary_tree->size);
        g_string_append_printf(info, "Profondeur: %lu\n\n", nary_tree_depth(app_data->current_nary_tree));
        g_string_append(info, "La valeur a été insérée selon l'ordre de niveau.\n");
        
        GtkTextBuffer *text_buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
        gtk_text_buffer_set_text(text_buffer, info->str, -1);
        g_string_free(info, TRUE);
    }

    free(value);
    
    // Clear entry
    gtk_entry_set_text(GTK_ENTRY(app_data->tree_manual_value_entry), "");
    
    // Update display
    update_drawing_area_size(app_data);
}

// Generate random tree
static void on_tree_generate_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    const gchar *tree_type = gtk_combo_box_text_get_active_text(app_data->tree_type_combo);
    const gchar *data_type = gtk_combo_box_text_get_active_text(app_data->tree_data_type_combo);
    int size = gtk_spin_button_get_value_as_int(app_data->tree_size_input);

    if (!tree_type) tree_type = "Binaire";
    if (!data_type) data_type = "Entiers (Int)";

    size_t element_size;
    int (*compare_func)(const void *, const void *);
    get_type_info(data_type, &element_size, &compare_func);

    // Free existing trees
    if (app_data->current_binary_tree) {
        binary_tree_free(app_data->current_binary_tree);
        app_data->current_binary_tree = NULL;
    }
    if (app_data->current_nary_tree) {
        nary_tree_free(app_data->current_nary_tree);
        app_data->current_nary_tree = NULL;
    }

    if (g_strcmp0(tree_type, "Binaire") == 0 || g_strcmp0(tree_type, "Arbre Binaire") == 0) {
        // Create binary tree
        app_data->current_binary_tree = binary_tree_create(data_type);

        for (int i = 0; i < size; i++) {
            void *value = malloc(element_size);

            if (g_strcmp0(data_type, "Entiers (Int)") == 0) {
                *(int *)value = rand() % 100;
            } else if (g_strcmp0(data_type, "Reels (Float)") == 0 || g_strcmp0(data_type, "Réels (Float)") == 0) {
                *(float *)value = (float)(rand() % 1000) / 10.0f;
            } else if (g_strcmp0(data_type, "Caracteres (Char)") == 0 || g_strcmp0(data_type, "Caractères (Char)") == 0) {
                *(char *)value = 'A' + (rand() % 26);
            } else if (g_strcmp0(data_type, "Chaines de Caracteres") == 0 || g_strcmp0(data_type, "Chaîne de Caractères") == 0) {
                *(char **)value = g_strdup_printf("S%d", rand() % 100);
            }

            binary_tree_insert(app_data->current_binary_tree, value);
            free(value);
        }

        // Update info
        GString *info = g_string_new("=== Arbre Binaire Generé ===\n\n");
        g_string_append_printf(info, "Taille: %lu nœuds\n", app_data->current_binary_tree->size);
        g_string_append_printf(info, "Profondeur: %lu\n", binary_tree_depth(app_data->current_binary_tree));
        g_string_append_printf(info, "Type de données: %s\n\n", data_type);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
        gtk_text_buffer_set_text(buffer, info->str, -1);
        g_string_free(info, TRUE);

    } else {
        // Create N-ary tree
        int degree = gtk_spin_button_get_value_as_int(app_data->tree_degree_input);
        app_data->current_nary_tree = nary_tree_create(data_type, degree);

        for (int i = 0; i < size; i++) {
            void *value = malloc(element_size);

            if (g_strcmp0(data_type, "Entiers (Int)") == 0) {
                *(int *)value = rand() % 100;
            } else if (g_strcmp0(data_type, "Reels (Float)") == 0 || g_strcmp0(data_type, "Réels (Float)") == 0) {
                *(float *)value = (float)(rand() % 1000) / 10.0f;
            } else if (g_strcmp0(data_type, "Caracteres (Char)") == 0 || g_strcmp0(data_type, "Caractères (Char)") == 0) {
                *(char *)value = 'A' + (rand() % 26);
            } else if (g_strcmp0(data_type, "Chaines de Caracteres") == 0 || g_strcmp0(data_type, "Chaîne de Caractères") == 0) {
                *(char **)value = g_strdup_printf("S%d", rand() % 100);
            }

            nary_tree_insert(app_data->current_nary_tree, value);
            free(value);
        }

        // Update info
        GString *info = g_string_new("=== Arbre N-aire Generé ===\n\n");
        g_string_append_printf(info, "Degré: %d\n", degree);
        g_string_append_printf(info, "Taille: %lu nœuds\n", app_data->current_nary_tree->size);
        g_string_append_printf(info, "Profondeur: %lu\n", nary_tree_depth(app_data->current_nary_tree));
        g_string_append_printf(info, "Type de données: %s\n\n", data_type);

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
        gtk_text_buffer_set_text(buffer, info->str, -1);
        g_string_free(info, TRUE);
    }

    // Resize for scrolling and Redraw
    update_drawing_area_size(app_data);
}

// Create traversal window for detailed visualization
static void create_traversal_window(AppData *app_data, const gchar *traversal_type, const gchar *tree_type, GString *traversal_output) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gchar *title = g_strdup_printf("Parcours %s - %s", traversal_type, tree_type);
    gtk_window_set_title(GTK_WINDOW(window), title);
    g_free(title);
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 500);
    gtk_container_set_border_width(GTK_CONTAINER(window), 15);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Header with gradient background
    GtkWidget *header_label = gtk_label_new(NULL);
    gchar *markup = g_strdup_printf(
        "<span size='x-large' weight='bold' foreground='#2E3440'>Développement du Parcours</span>\n"
        "<span size='medium' foreground='#5E81AC'>%s - %s</span>",
        traversal_type, tree_type
    );
    gtk_label_set_markup(GTK_LABEL(header_label), markup);
    g_free(markup);
    gtk_widget_set_valign(header_label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(main_vbox), header_label, FALSE, FALSE, 5);

    gtk_box_pack_start(GTK_BOX(main_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);

    // Scrolled window for traversal output
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(main_vbox), scrolled, TRUE, TRUE, 0);

    // Text view with monospace font
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_view), 15);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(text_view), 15);
    
    PangoFontDescription *font_desc = pango_font_description_from_string("Monospace 11");
    gtk_widget_override_font(text_view, font_desc);
    pango_font_description_free(font_desc);

    GdkRGBA text_bg = {0.98, 0.98, 0.99, 1.0};
    gtk_widget_override_background_color(text_view, GTK_STATE_FLAG_NORMAL, &text_bg);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, traversal_output->str, -1);

    gtk_container_add(GTK_CONTAINER(scrolled), text_view);

    // Close button
    GtkWidget *btn_close = gtk_button_new_with_label("Fermer");
    gtk_widget_set_size_request(btn_close, 150, 35);
    GdkRGBA close_bg = {0.3, 0.6, 0.9, 1.0};
    gtk_widget_override_background_color(btn_close, GTK_STATE_FLAG_NORMAL, &close_bg);
    GtkWidget *btn_close_label = gtk_bin_get_child(GTK_BIN(btn_close));
    gtk_widget_override_color(btn_close_label, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);
    gtk_widget_override_color(btn_close_label, GTK_STATE_FLAG_PRELIGHT, &WHITE_COLOR);
    g_signal_connect_swapped(btn_close, "clicked", G_CALLBACK(gtk_widget_destroy), window);
    
    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(btn_box), btn_close, FALSE, FALSE, 0);
    gtk_widget_set_halign(btn_box, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(main_vbox), btn_box, FALSE, FALSE, 5);

    gtk_widget_show_all(window);
}

// Show traversal
static void on_tree_show_traversal_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    const gchar *traversal_type = gtk_combo_box_text_get_active_text(app_data->tree_traversal_combo);
    const gchar *tree_type = gtk_combo_box_text_get_active_text(app_data->tree_type_combo);

    if (!traversal_type) traversal_type = "Pré-ordre";
    if (!tree_type) tree_type = "Binaire";

    GString *output = g_string_new("");

    if (g_strcmp0(tree_type, "Binaire") == 0 || g_strcmp0(tree_type, "Arbre Binaire") == 0) {
        if (!app_data->current_binary_tree || !app_data->current_binary_tree->root) {
            g_string_append(output, "Aucun arbre binaire genere.\n");
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
            gtk_text_buffer_set_text(buffer, output->str, -1);
            g_string_free(output, TRUE);
            return;
        } else {
            g_string_append_printf(output, "=== Parcours %s (Binaire) ===\n\n", traversal_type);
            g_string_append(output, "Séquence des nœuds visités:\n\n  ");

            if (g_strcmp0(traversal_type, "Profondeur: Pré-ordre") == 0 || g_strcmp0(traversal_type, "Pré-ordre") == 0) {
                binary_tree_traverse_preorder(app_data->current_binary_tree->root, output, app_data->current_binary_tree->element_type);
            } else if (g_strcmp0(traversal_type, "Profondeur: Ordre") == 0 || g_strcmp0(traversal_type, "Ordre") == 0) {
                binary_tree_traverse_inorder(app_data->current_binary_tree->root, output, app_data->current_binary_tree->element_type);
            } else if (g_strcmp0(traversal_type, "Profondeur: Post-ordre") == 0 || g_strcmp0(traversal_type, "Post-ordre") == 0) {
                binary_tree_traverse_postorder(app_data->current_binary_tree->root, output, app_data->current_binary_tree->element_type);
            } else if (g_strcmp0(traversal_type, "Largeur (BFS)") == 0) {
                binary_tree_traverse_levelorder(app_data->current_binary_tree, output);
            }

            g_string_append(output, "\n\n");
            g_string_append(output, "─────────────────────────────\n");
            g_string_append_printf(output, "Statistiques:\n");
            g_string_append_printf(output, "  • Taille: %lu nœuds\n", app_data->current_binary_tree->size);
            g_string_append_printf(output, "  • Profondeur: %lu\n", binary_tree_depth(app_data->current_binary_tree));
            g_string_append_printf(output, "  • Type: %s\n", app_data->current_binary_tree->element_type);
        }
    } else {
        if (!app_data->current_nary_tree || !app_data->current_nary_tree->root) {
            g_string_append(output, "Aucun arbre N-aire genere.\n");
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
            gtk_text_buffer_set_text(buffer, output->str, -1);
            g_string_free(output, TRUE);
            return;
        } else {
            g_string_append_printf(output, "=== Parcours %s (N-aire) ===\n\n", traversal_type);
            g_string_append(output, "Séquence des nœuds visités:\n\n  ");

            if (g_strcmp0(traversal_type, "Profondeur: Pré-ordre") == 0 || g_strcmp0(traversal_type, "Pré-ordre") == 0) {
                nary_tree_traverse_preorder(app_data->current_nary_tree->root, output, app_data->current_nary_tree->element_type);
            } else if (g_strcmp0(traversal_type, "Profondeur: Post-ordre") == 0 || g_strcmp0(traversal_type, "Post-ordre") == 0) {
                nary_tree_traverse_postorder(app_data->current_nary_tree->root, output, app_data->current_nary_tree->element_type);
            } else if (g_strcmp0(traversal_type, "Largeur (BFS)") == 0) {
                nary_tree_traverse_levelorder(app_data->current_nary_tree, output);
            }

            g_string_append(output, "\n\n");
            g_string_append(output, "─────────────────────────────\n");
            g_string_append_printf(output, "Statistiques:\n");
            g_string_append_printf(output, "  • Degré: %d\n", app_data->current_nary_tree->max_children);
            g_string_append_printf(output, "  • Taille: %lu nœuds\n", app_data->current_nary_tree->size);
            g_string_append_printf(output, "  • Profondeur: %lu\n", nary_tree_depth(app_data->current_nary_tree));
            g_string_append_printf(output, "  • Type: %s\n", app_data->current_nary_tree->element_type);
        }
    }

    // Open new window for traversal visualization
    create_traversal_window(app_data, traversal_type, tree_type, output);
    g_string_free(output, TRUE);
}

// Transform N-ary to Binary
static void on_tree_transform_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_nary_tree) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
            "Veuillez d'abord créer un arbre N-aire.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    // Transform
    BinaryTree *transformed = nary_to_binary_tree(app_data->current_nary_tree);

    if (transformed) {
        // Free old binary tree
        if (app_data->current_binary_tree) {
            binary_tree_free(app_data->current_binary_tree);
        }

        app_data->current_binary_tree = transformed;

        // Switch to binary
        gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_type_combo), 0);

        // Update info
        GString *info = g_string_new("=== Transformation N-aire → Binaire ===\n\n");
        g_string_append(info, "Transformation réussie (First Child - Next Sibling)\n\n");
        g_string_append_printf(info, "Taille: %lu nœuds\n", transformed->size);
        g_string_append_printf(info, "Profondeur: %lu\n", binary_tree_depth(transformed));

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
        gtk_text_buffer_set_text(buffer, info->str, -1);
        g_string_free(info, TRUE);

        update_drawing_area_size(app_data);
    }
}

// Reset UI and Data
static void on_tree_reset_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    // Free trees
    if (app_data->current_binary_tree) {
        binary_tree_free(app_data->current_binary_tree);
        app_data->current_binary_tree = NULL;
    }
    if (app_data->current_nary_tree) {
        nary_tree_free(app_data->current_nary_tree);
        app_data->current_nary_tree = NULL;
    }

    // Reset inputs
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_type_combo), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_data_type_combo), 0);
    gtk_spin_button_set_value(app_data->tree_size_input, 15);
    gtk_spin_button_set_value(app_data->tree_degree_input, 3);

    // Clear display
    update_drawing_area_size(app_data);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
    gtk_text_buffer_set_text(buffer, "Interface réinitialisée.", -1);
}

// Return to main menu (close window)
static void on_tree_return_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *window = (GtkWidget *)data;
    gtk_widget_destroy(window);
}

// Create tree window
static void create_tree_window(GtkWidget *parent) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Gestion d'Arbres");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 700);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);

    AppData *app_data = g_new0(AppData, 1);
    app_data->current_binary_tree = NULL;
    app_data->current_nary_tree = NULL;
    app_data->current_traversal = TRAVERSAL_PREORDER;

    // Main layout
    GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(window), main_hbox);

    // LEFT PANEL: Controls
    GtkWidget *control_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_size_request(control_vbox, 280, -1);
    gtk_box_pack_start(GTK_BOX(main_hbox), control_vbox, FALSE, FALSE, 0);

    // Configuration Frame
    GtkWidget *frame_config = gtk_frame_new(" Configuration ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_config, FALSE, FALSE, 0);
    GtkWidget *config_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_config), config_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(config_vbox), 5);

    // Tree type
    GtkWidget *label_type = gtk_label_new("Type d'arbre:");
    gtk_widget_set_halign(label_type, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_type, FALSE, FALSE, 0);

    app_data->tree_type_combo = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(app_data->tree_type_combo, "Binaire");
    gtk_combo_box_text_append_text(app_data->tree_type_combo, "N-Aire");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_type_combo), 0);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->tree_type_combo), FALSE, FALSE, 0);

    // Data type
    GtkWidget *label_data_type = gtk_label_new("Type de données:");
    gtk_widget_set_halign(label_data_type, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_data_type, FALSE, FALSE, 0);

    app_data->tree_data_type_combo = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(app_data->tree_data_type_combo, "Entiers (Int)");
    gtk_combo_box_text_append_text(app_data->tree_data_type_combo, "Reels (Float)");
    gtk_combo_box_text_append_text(app_data->tree_data_type_combo, "Caracteres (Char)");
    gtk_combo_box_text_append_text(app_data->tree_data_type_combo, "Chaines de Caracteres");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_data_type_combo), 0);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->tree_data_type_combo), FALSE, FALSE, 0);

    // Size
    GtkWidget *label_size = gtk_label_new("Nombre de nœuds:");
    gtk_widget_set_halign(label_size, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_size, FALSE, FALSE, 0);

    app_data->tree_size_input = GTK_SPIN_BUTTON(gtk_spin_button_new_with_range(1, 1000000, 1));
    gtk_spin_button_set_value(app_data->tree_size_input, 15);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->tree_size_input), FALSE, FALSE, 0);

    // Degree (for N-ary)
    GtkWidget *label_degree = gtk_label_new("Degré N (N-aire):");
    gtk_widget_set_halign(label_degree, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_degree, FALSE, FALSE, 0);

    app_data->tree_degree_input = GTK_SPIN_BUTTON(gtk_spin_button_new_with_range(2, 5, 1));
    gtk_spin_button_set_value(app_data->tree_degree_input, 3);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->tree_degree_input), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(config_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);

    // Input Mode Selection
    GtkWidget *label_mode = gtk_label_new("Mode de création:");
    gtk_widget_set_halign(label_mode, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_mode, FALSE, FALSE, 0);

    GtkWidget *mode_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    
    GtkWidget *radio_random = gtk_radio_button_new_with_label(NULL, "Aléatoire");
    GtkWidget *radio_manual = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_random), "Manuel");
    
    gtk_box_pack_start(GTK_BOX(mode_hbox), radio_random, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(mode_hbox), radio_manual, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(config_vbox), mode_hbox, FALSE, FALSE, 0);

    app_data->tree_input_mode = 0; // Default: random
    
    // Random controls container
    app_data->tree_random_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    
    GtkWidget *btn_generate = gtk_button_new_with_label("Generer Arbre Aleatoire");
    gtk_widget_set_size_request(btn_generate, -1, 35);
    GdkRGBA gen_color = {0.2, 0.7, 0.3, 1.0};
    gtk_widget_override_background_color(btn_generate, GTK_STATE_FLAG_NORMAL, &gen_color);
    GtkWidget *btn_gen_label = gtk_bin_get_child(GTK_BIN(btn_generate));
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_generate, "clicked", G_CALLBACK(on_tree_generate_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(app_data->tree_random_controls), btn_generate, FALSE, FALSE, 0);
    
    gtk_box_pack_start(GTK_BOX(config_vbox), app_data->tree_random_controls, FALSE, FALSE, 0);

    // Manual controls container
    app_data->tree_manual_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    
    GtkWidget *label_manual_value = gtk_label_new("Valeur à insérer:");
    gtk_widget_set_halign(label_manual_value, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(app_data->tree_manual_controls), label_manual_value, FALSE, FALSE, 0);
    
    app_data->tree_manual_value_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app_data->tree_manual_value_entry), "Ex: 42");
    gtk_box_pack_start(GTK_BOX(app_data->tree_manual_controls), app_data->tree_manual_value_entry, FALSE, FALSE, 0);
    
    GtkWidget *btn_manual_insert = gtk_button_new_with_label("Ajouter cette Valeur");
    gtk_widget_set_size_request(btn_manual_insert, -1, 35);
    GdkRGBA manual_color = {0.3, 0.5, 0.8, 1.0};
    gtk_widget_override_background_color(btn_manual_insert, GTK_STATE_FLAG_NORMAL, &manual_color);
    GtkWidget *btn_manual_label = gtk_bin_get_child(GTK_BIN(btn_manual_insert));
    gtk_widget_override_color(btn_manual_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_manual_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_manual_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    g_signal_connect(btn_manual_insert, "clicked", G_CALLBACK(on_tree_manual_insert_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(app_data->tree_manual_controls), btn_manual_insert, FALSE, FALSE, 0);
    
    gtk_box_pack_start(GTK_BOX(config_vbox), app_data->tree_manual_controls, FALSE, FALSE, 0);
    
    // Connect mode toggle signals
    g_signal_connect(radio_random, "toggled", G_CALLBACK(on_tree_input_mode_toggled), app_data);
    g_signal_connect(radio_manual, "toggled", G_CALLBACK(on_tree_input_mode_toggled), app_data);

    // Parcours Frame
    GtkWidget *sep1 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep1, FALSE, FALSE, 5);

    GtkWidget *frame_traversal = gtk_frame_new(" Parcours ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_traversal, FALSE, FALSE, 0);
    GtkWidget *trav_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_traversal), trav_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(trav_vbox), 5);

    GtkWidget *label_trav = gtk_label_new("Type de parcours:");
    gtk_widget_set_halign(label_trav, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(trav_vbox), label_trav, FALSE, FALSE, 0);

    app_data->tree_traversal_combo = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(app_data->tree_traversal_combo, "Profondeur: Pré-ordre");
    gtk_combo_box_text_append_text(app_data->tree_traversal_combo, "Profondeur: Ordre");
    gtk_combo_box_text_append_text(app_data->tree_traversal_combo, "Profondeur: Post-ordre");
    gtk_combo_box_text_append_text(app_data->tree_traversal_combo, "Largeur (BFS)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->tree_traversal_combo), 0);
    gtk_box_pack_start(GTK_BOX(trav_vbox), GTK_WIDGET(app_data->tree_traversal_combo), FALSE, FALSE, 0);

    GtkWidget *btn_show_trav = gtk_button_new_with_label("Afficher Parcours");
    g_signal_connect(btn_show_trav, "clicked", G_CALLBACK(on_tree_show_traversal_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(trav_vbox), btn_show_trav, FALSE, FALSE, 0);

    // Operations Frame
    GtkWidget *sep2 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep2, FALSE, FALSE, 5);

    GtkWidget *frame_ops = gtk_frame_new(" Opérations ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_ops, FALSE, FALSE, 0);
    GtkWidget *ops_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_ops), ops_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(ops_vbox), 5);

    GtkWidget *btn_transform = gtk_button_new_with_label("Transformer N-aire → Binaire");
    g_signal_connect(btn_transform, "clicked", G_CALLBACK(on_tree_transform_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(ops_vbox), btn_transform, FALSE, FALSE, 0);

    // NAVIGATION FRAME
    GtkWidget *sep_nav = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep_nav, FALSE, FALSE, 10);

    GtkWidget *frame_nav = gtk_frame_new(" Navigation ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_nav, FALSE, FALSE, 0);
    GtkWidget *nav_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(frame_nav), nav_box);
    gtk_container_set_border_width(GTK_CONTAINER(nav_box), 5);

    GtkWidget *btn_return = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_return, -1, 35);
    GdkRGBA btn_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_return, GTK_STATE_FLAG_NORMAL, &btn_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_ret_label = gtk_bin_get_child(GTK_BIN(btn_return));
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_return, "clicked", G_CALLBACK(on_tree_return_clicked), window);
    gtk_box_pack_start(GTK_BOX(nav_box), btn_return, TRUE, TRUE, 0);

    GtkWidget *btn_reset = gtk_button_new_with_label("Réinitialiser");
    gtk_widget_set_size_request(btn_reset, -1, 35);
    GdkRGBA reset_bg = {0.9, 0.7, 0.2, 1.0};
    gtk_widget_override_background_color(btn_reset, GTK_STATE_FLAG_NORMAL, &reset_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_rst_label = gtk_bin_get_child(GTK_BIN(btn_reset));
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_reset, "clicked", G_CALLBACK(on_tree_reset_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(nav_box), btn_reset, TRUE, TRUE, 0);

    // RIGHT PANEL: Visualization
    GtkWidget *display_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_pack_start(GTK_BOX(main_hbox), display_vbox, TRUE, TRUE, 0);

    // Drawing area
    GtkWidget *frame_visual = gtk_frame_new(" Visualisation Graphique ");
    GtkWidget *visual_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(visual_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    app_data->tree_drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app_data->tree_drawing_area, 800, 500);
    gtk_widget_override_background_color(app_data->tree_drawing_area, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);
    g_signal_connect(app_data->tree_drawing_area, "draw", G_CALLBACK(draw_tree_callback), app_data);

    gtk_container_add(GTK_CONTAINER(visual_scroll), app_data->tree_drawing_area);
    gtk_container_add(GTK_CONTAINER(frame_visual), visual_scroll);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_visual, TRUE, TRUE, 0);

    // Info area
    GtkWidget *frame_info = gtk_frame_new(" Informations ");
    GtkWidget *info_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(info_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(info_scroll, -1, 120);

    app_data->tree_info_view = GTK_TEXT_VIEW(gtk_text_view_new());
    gtk_text_view_set_editable(app_data->tree_info_view, FALSE);
    gtk_text_view_set_wrap_mode(app_data->tree_info_view, GTK_WRAP_WORD);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->tree_info_view);
    gtk_text_buffer_set_text(buffer, "Bienvenue ! Configurez les paramètres et générez un arbre.", -1);

    gtk_container_add(GTK_CONTAINER(info_scroll), GTK_WIDGET(app_data->tree_info_view));
    gtk_container_add(GTK_CONTAINER(frame_info), info_scroll);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_info, FALSE, FALSE, 0);

    // Memory cleanup
    g_object_set_data_full(G_OBJECT(window), "app-data", app_data, g_free);

    gtk_widget_show_all(window);
}

// ****************************************************************************
//                    GRAPH UI CALLBACKS
// ****************************************************************************

// Forward declaration
static void on_graph_generate_random_clicked(GtkWidget *widget, gpointer data);
static void update_path_combos(AppData *app_data);

// Toggle between random and manual input modes
static void on_graph_input_mode_toggled(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))) return;

    const gchar *label = gtk_button_get_label(GTK_BUTTON(widget));

    if (g_strcmp0(label, "Aléatoire") == 0) {
        app_data->graph_input_mode = 0;
        gtk_widget_show(app_data->graph_random_controls);
        gtk_widget_hide(app_data->graph_manual_controls);
    } else if (g_strcmp0(label, "Manuel") == 0) {
        app_data->graph_input_mode = 1;
        gtk_widget_hide(app_data->graph_random_controls);
        gtk_widget_show(app_data->graph_manual_controls);
    }
}


// Clear manual input - clears the current graph
static void on_graph_clear_manual_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    
    // Since we removed graph_manual_input, this just clears the current graph
    if (app_data->current_graph) {
        graph_free(app_data->current_graph);
        app_data->current_graph = NULL;
    }
    
    if (app_data->current_path_result) {
        free_shortest_path_result(app_data->current_path_result);
        app_data->current_path_result = NULL;
    }
    
    if (app_data->current_all_pairs) {
        free_all_pairs_result(app_data->current_all_pairs);
        app_data->current_all_pairs = NULL;
    }
    
    gtk_widget_queue_draw(app_data->graph_drawing_area);
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
    gtk_text_buffer_set_text(buffer, "Graphe effacé.", -1);
}

// Dialog to add an edge manually
static void on_graph_add_edge_dialog_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Ajouter une Arête",
        NULL, GTK_DIALOG_MODAL,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Ajouter", GTK_RESPONSE_OK,
        NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 350, 200);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 15);
    gtk_container_add(GTK_CONTAINER(content), grid);
    
    // Source field
    GtkWidget *label_src = gtk_label_new("Source:");
    gtk_widget_set_halign(label_src, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), label_src, 0, 0, 1, 1);
    
    GtkWidget *entry_src = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_src), "Ex: Paris");
    gtk_grid_attach(GTK_GRID(grid), entry_src, 1, 0, 1, 1);
    
    // Destination field
    GtkWidget *label_dst = gtk_label_new("Destination:");
    gtk_widget_set_halign(label_dst, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), label_dst, 0, 1, 1, 1);
    
    GtkWidget *entry_dst = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_dst), "Ex: Lyon");
    gtk_grid_attach(GTK_GRID(grid), entry_dst, 1, 1, 1, 1);
    
    // Weight field
    GtkWidget *label_weight = gtk_label_new("Poids:");
    gtk_widget_set_halign(label_weight, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), label_weight, 0, 2, 1, 1);
    
    GtkWidget *entry_weight = gtk_spin_button_new_with_range(1, 1000, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(entry_weight), 1);
    gtk_grid_attach(GTK_GRID(grid), entry_weight, 1, 2, 1, 1);
    
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
        const gchar *src_txt = gtk_entry_get_text(GTK_ENTRY(entry_src));
        const gchar *dst_txt = gtk_entry_get_text(GTK_ENTRY(entry_dst));
        int weight = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(entry_weight));
        
        if (strlen(src_txt) > 0 && strlen(dst_txt) > 0) {
            // Get current graph settings
            gboolean is_directed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app_data->graph_directed_check));
            const gchar *type_str = gtk_combo_box_text_get_active_text(app_data->graph_type_combo);
            if (!type_str) type_str = "Entiers (Int)";
            
            // Build edge text
            gchar *edge_text = g_strdup_printf("%s %s %d\n", src_txt, dst_txt, weight);
            
            // If no graph exists, create from this edge
            // If graph exists, we'd need to add to it (complex)
            // For simplicity, we'll create a new graph with this edge
            
            Graph *new_graph = graph_create_from_text(edge_text, is_directed, (char*)type_str);
            g_free(edge_text);
            
            if (new_graph) {
                // Free old graph
                if (app_data->current_graph) {
                    graph_free(app_data->current_graph);
                }
                app_data->current_graph = new_graph;
                
                // Update display
                update_path_combos(app_data);
                gtk_widget_queue_draw(app_data->graph_drawing_area);
                
                GString *info = g_string_new("Arête ajoutée:\n");
                g_string_append_printf(info, "%s → %s (poids: %d)\n", src_txt, dst_txt, weight);
                GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
                gtk_text_buffer_set_text(buffer, info->str, -1);
                g_string_free(info, TRUE);
            }
        }
    }
    
    gtk_widget_destroy(dialog);
}

static void update_path_combos(AppData *app_data) {
    if (!app_data || !app_data->graph_source_input || !app_data->graph_target_input) return;

    // Remove all existing entries
    gtk_combo_box_text_remove_all(app_data->graph_source_input);
    gtk_combo_box_text_remove_all(app_data->graph_target_input);

    if (!app_data->current_graph || app_data->current_graph->num_vertices == 0) return;

    // Add each vertex label
    for (int i = 0; i < app_data->current_graph->num_vertices; i++) {
        // Create a nice label: "Index: Label" if helpful, or just Label
        // Just Label is cleanest for "Paris", "London"
        const char *txt = app_data->current_graph->vertices[i].label;
        gtk_combo_box_text_append_text(app_data->graph_source_input, txt);
        gtk_combo_box_text_append_text(app_data->graph_target_input, txt);
    }

    // Set defaults (0 -> Last)
    if (app_data->current_graph->num_vertices > 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_source_input), 0);
        int target = (app_data->current_graph->num_vertices > 1) ? app_data->current_graph->num_vertices - 1 : 0;
        gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_target_input), target);
    }
}

// Generate graph (random or manual)
void on_graph_generate_random_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;

    // Clear existing
    if (app_data->current_graph) {
        graph_free(app_data->current_graph);
        app_data->current_graph = NULL;
    }
    if (app_data->current_path_result) {
        free_shortest_path_result(app_data->current_path_result);
        app_data->current_path_result = NULL;
    }

    if (app_data->current_all_pairs) {
        free_all_pairs_result(app_data->current_all_pairs);
        app_data->current_all_pairs = NULL;
    }

    int num_vertices = gtk_spin_button_get_value_as_int(app_data->graph_vertices_input);
    int num_edges = gtk_spin_button_get_value_as_int(app_data->graph_edges_input);
    gboolean is_directed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app_data->graph_directed_check));

    // Get Data Type
    const gchar *type_str = gtk_combo_box_text_get_active_text(app_data->graph_type_combo);
    if (!type_str) type_str = "Entiers (Int)";

    // Create new graph
    // Use manual generation if mode is manual, else random
    if (app_data->graph_input_mode == 1) {
         // MANUAL MODE - now uses dialog button to add edges
         // If no graph exists, show instructions
         if (!app_data->current_graph) {
             GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_DESTROY_WITH_PARENT,
                 GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
                 "Mode Manuel Actif\n\nUtilisez le bouton '+ Ajouter une Arête' pour créer votre graphe.\nChaque arête que vous ajoutez créera automatiquement les sommets.");
             gtk_dialog_run(GTK_DIALOG(dialog));
             gtk_widget_destroy(dialog);
             return;
         }

         app_data->highlight_target = -1;
         app_data->graph_mode = 0;

         // Update combos with vertex labels
         update_path_combos(app_data);

         // Count edges
         int edge_count = 0;
         for (int i = 0; i < app_data->current_graph->num_vertices; i++) {
             Edge *edge = app_data->current_graph->vertices[i].adj_list;
             while (edge) {
                 edge_count++;
                 edge = edge->next;
             }
         }
         if (!is_directed) edge_count /= 2;

         // Build comprehensive info message
         GString *info = g_string_new("=== Graphe Manuel Créé avec Succès ===\n\n");
         g_string_append_printf(info, "✓ Sommets: %d\n", app_data->current_graph->num_vertices);
         g_string_append_printf(info, "✓ Arêtes: %d\n", edge_count);
         g_string_append_printf(info, "✓ Type: %s\n", is_directed ? "Orienté" : "Non-orienté");
         g_string_append(info, "\nSommets détectés:\n");
         
         for (int i = 0; i < app_data->current_graph->num_vertices && i < 20; i++) {
             g_string_append_printf(info, "  [%d] %s\n", i, app_data->current_graph->vertices[i].label);
         }
         if (app_data->current_graph->num_vertices > 20) {
             g_string_append_printf(info, "  ... et %d autres\n", app_data->current_graph->num_vertices - 20);
         }

         GtkTextBuffer *info_buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
         gtk_text_buffer_set_text(info_buffer, info->str, -1);
         g_string_free(info, TRUE);

         // Removed old corrupted inline logic - now using graph_create_from_text function
    } else {
        // ===================== MODE ALÉATOIRE =====================
        int num_vertices = gtk_spin_button_get_value_as_int(app_data->graph_vertices_input);
        int num_edges = gtk_spin_button_get_value_as_int(app_data->graph_edges_input);

        // Create or update graph
        if (!app_data->current_graph) {
            app_data->current_graph = graph_create(num_vertices, is_directed);
        } else {
            app_data->current_graph->is_directed = is_directed;
            if (app_data->current_graph->num_vertices != num_vertices) {
                graph_free(app_data->current_graph);
                app_data->current_graph = graph_create(num_vertices, is_directed);
            }
        }

        app_data->current_graph->element_type = type_str;
        get_type_info(type_str, &app_data->current_graph->element_size, &app_data->current_graph->compare_func);

        graph_generate_random(app_data->current_graph, num_vertices, num_edges);

        app_data->highlight_target = -1;
        app_data->graph_mode = 0;

        // Update combos with vertex labels
        update_path_combos(app_data);

        // Update info
        GString *info = g_string_new("=== Graphe Aléatoire Généré ===\n\n");
        g_string_append_printf(info, "✓ Sommets: %d\n", app_data->current_graph->num_vertices);

        int edge_count = 0;
        for (int i = 0; i < app_data->current_graph->num_vertices; i++) {
            Edge *edge = app_data->current_graph->vertices[i].adj_list;
            while (edge) {
                edge_count++;
                edge = edge->next;
            }
        }
        if (!is_directed) edge_count /= 2;

        g_string_append_printf(info, "✓ Arêtes: %d\n", edge_count);
        g_string_append_printf(info, "✓ Type: %s\n", is_directed ? "Orienté" : "Non-orienté");
        g_string_append_printf(info, "✓ Layout: Circulaire\n");

        GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
        gtk_text_buffer_set_text(buffer, info->str, -1);
        g_string_free(info, TRUE);
    }

    gtk_widget_queue_draw(app_data->graph_drawing_area);
}

// Clear graph
static void on_graph_clear_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    if (app_data->current_graph) {
        graph_free(app_data->current_graph);
        app_data->current_graph = NULL;
    }

    if (app_data->current_path_result) {
        free_shortest_path_result(app_data->current_path_result);
        app_data->current_path_result = NULL;
    }

    if (app_data->current_all_pairs) {
        free_all_pairs_result(app_data->current_all_pairs);
        app_data->current_all_pairs = NULL;
    }

    app_data->highlight_target = -1;
    app_data->graph_mode = 0;

    gtk_widget_queue_draw(app_data->graph_drawing_area);
}

// Mouse handlers for dragging nodes
static gboolean on_graph_button_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data->current_graph) return FALSE;

    double radius = 25.0;
    for (int i = 0; i < app_data->current_graph->num_vertices; i++) {
        double dx = event->x - app_data->current_graph->vertices[i].x;
        double dy = event->y - app_data->current_graph->vertices[i].y;
        if (sqrt(dx*dx + dy*dy) < radius) {
            app_data->dragged_vertex = i;
            return TRUE;
        }
    }
    return FALSE;
}

static gboolean on_graph_button_release(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    AppData *app_data = (AppData *)data;
    app_data->dragged_vertex = -1;
    return TRUE;
}

static gboolean on_graph_motion_notify(GtkWidget *widget, GdkEventMotion *event, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (app_data->dragged_vertex != -1 && app_data->current_graph) {
        app_data->current_graph->vertices[app_data->dragged_vertex].x = event->x;
        app_data->current_graph->vertices[app_data->dragged_vertex].y = event->y;
        gtk_widget_queue_draw(widget);
        return TRUE;
    }
    return FALSE;
}


// Timer for force-directed layout animation
static gboolean on_graph_layout_timer(gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_graph) return FALSE;

    double width = gtk_widget_get_allocated_width(app_data->graph_drawing_area);
    double height = gtk_widget_get_allocated_height(app_data->graph_drawing_area);
    
    graph_apply_force_layout(app_data->current_graph, width, height);
    gtk_widget_queue_draw(app_data->graph_drawing_area);
    
    return TRUE; // Continue timer
}

static void on_graph_layout_toggled(GtkToggleButton *button, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (gtk_toggle_button_get_active(button)) {
        if (app_data->layout_timer_id == 0) {
            app_data->layout_timer_id = g_timeout_add(30, on_graph_layout_timer, app_data);
        }
    } else {
        if (app_data->layout_timer_id != 0) {
            g_source_remove(app_data->layout_timer_id);
            app_data->layout_timer_id = 0;
        }
    }
}

// Calculate shortest path
static void on_graph_calculate_path_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data || !app_data->current_graph || app_data->current_graph->num_vertices == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
            "Générez d'abord un graphe.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    int source = gtk_combo_box_get_active(GTK_COMBO_BOX(app_data->graph_source_input));
    int target = gtk_combo_box_get_active(GTK_COMBO_BOX(app_data->graph_target_input));

    if (source < 0 || source >= app_data->current_graph->num_vertices ||
        target < 0 || target >= app_data->current_graph->num_vertices) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING, GTK_BUTTONS_OK,
            "Sommets source/cible invalides.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    const gchar *algo = gtk_combo_box_text_get_active_text(app_data->graph_algo_combo);
    if (!algo) algo = "Dijkstra";

    // Free old results
    if (app_data->current_path_result) {
        free_shortest_path_result(app_data->current_path_result);
        app_data->current_path_result = NULL;
    }
    if (app_data->current_all_pairs) {
        free_all_pairs_result(app_data->current_all_pairs);
        app_data->current_all_pairs = NULL;
    }

    GString *info = g_string_new("");

    if (g_strcmp0(algo, "Dijkstra") == 0) {
        g_string_append(info, "=== Algorithme de Dijkstra ===\n\n");

        app_data->current_path_result = dijkstra(app_data->current_graph, source);
        app_data->highlight_target = target;

        if (app_data->current_path_result) {
            GString *path = reconstruct_path(app_data->current_path_result, target);
            g_string_append_printf(info, "Source: %d\n", source);
            g_string_append_printf(info, "Cible: %d\n", target);
            g_string_append_printf(info, "Distance: %.2f\n", app_data->current_path_result->distances[target]);
            g_string_append_printf(info, "Chemin: %s\n", path->str);
            g_string_free(path, TRUE);
        }
    } else if (g_strcmp0(algo, "Bellman-Ford") == 0) {
        g_string_append(info, "=== Algorithme de Bellman-Ford ===\n\n");

        gboolean has_negative_cycle = FALSE;
        app_data->current_path_result = bellman_ford(app_data->current_graph, source, &has_negative_cycle);
        app_data->highlight_target = target;

        if (has_negative_cycle) {
            g_string_append(info, "ERREUR: Cycle de poids négatif détecté!\n");
        } else if (app_data->current_path_result) {
            GString *path = reconstruct_path(app_data->current_path_result, target);
            g_string_append_printf(info, "Source: %d\n", source);
            g_string_append_printf(info, "Cible: %d\n", target);
            g_string_append_printf(info, "Distance: %.2f\n", app_data->current_path_result->distances[target]);
            g_string_append_printf(info, "Chemin: %s\n", path->str);
            g_string_free(path, TRUE);
        }
    } else if (g_strcmp0(algo, "Floyd-Warshall") == 0) {
        g_string_append(info, "=== Algorithme de Floyd-Warshall ===\n\n");
        g_string_append(info, "Calcul de tous les plus courts chemins...\n\n");

        app_data->current_all_pairs = floyd_warshall(app_data->current_graph);
        app_data->highlight_target = target;

        if (app_data->current_all_pairs) {
            GString *path = reconstruct_path_floyd(app_data->current_all_pairs, source, target);
            g_string_append_printf(info, "Source: %d\n", source);
            g_string_append_printf(info, "Cible: %d\n", target);
            g_string_append_printf(info, "Distance: %.2f\n", app_data->current_all_pairs->distances[source][target]);
            g_string_append_printf(info, "Chemin: %s\n", path->str);
            g_string_free(path, TRUE);

            // Create temporary result for drawing
            app_data->current_path_result = g_new0(ShortestPathResult, 1);
            app_data->current_path_result->num_vertices = app_data->current_graph->num_vertices;
            app_data->current_path_result->source = source;
            app_data->current_path_result->distances = g_new(double, app_data->current_graph->num_vertices);
            app_data->current_path_result->predecessors = g_new(int, app_data->current_graph->num_vertices);
            app_data->current_path_result->visited = g_new(gboolean, app_data->current_graph->num_vertices);

            // Reconstruct predecessors from Floyd-Warshall for this specific source
            for (int i = 0; i < app_data->current_graph->num_vertices; i++) {
                app_data->current_path_result->distances[i] = app_data->current_all_pairs->distances[source][i];
                app_data->current_path_result->visited[i] = TRUE;

                // Find predecessor
                if (i == source) {
                    app_data->current_path_result->predecessors[i] = -1;
                } else if (app_data->current_all_pairs->next[source][i] == -1) {
                    app_data->current_path_result->predecessors[i] = -1;
                } else {
                    // Trace back one step
                    int current = source;
                    int prev = source;
                    while (current != i) {
                        prev = current;
                        current = app_data->current_all_pairs->next[current][i];
                        if (current == -1) break;
                    }
                    app_data->current_path_result->predecessors[i] = prev;
                }
            }
        }
    } else if (g_strcmp0(algo, "Arbre Couvrant (Prim)") == 0) {
        g_string_append(info, "=== Arbre Couvrant Minimum (Prim) ===\n\n");
        app_data->current_path_result = graph_mst_prim(app_data->current_graph);
        app_data->highlight_target = -1; 
        
        if (app_data->current_path_result) {
            double total_weight = 0;
            g_string_append(info, "Arêtes du MST:\n");
            for (int i = 1; i < app_data->current_graph->num_vertices; i++) {
                if (app_data->current_path_result->predecessors[i] != -1) {
                    int p = app_data->current_path_result->predecessors[i];
                    g_string_append_printf(info, "  %s - %s\n", 
                        app_data->current_graph->vertices[p].label,
                        app_data->current_graph->vertices[i].label);
                    total_weight += app_data->current_path_result->distances[i];
                }
            }
            g_string_append_printf(info, "\nPoids Total du MST: %.2f\n", total_weight);
        }
    }

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
    gtk_text_buffer_set_text(buffer, info->str, -1);
    g_string_free(info, TRUE);

    gtk_widget_queue_draw(app_data->graph_drawing_area);
}

// Reset graph UI
static void on_graph_reset_clicked(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (!app_data) return;

    if (app_data->current_graph) {
        graph_free(app_data->current_graph);
        app_data->current_graph = NULL;
    }

    if (app_data->current_path_result) {
        free_shortest_path_result(app_data->current_path_result);
        app_data->current_path_result = NULL;
    }

    if (app_data->current_all_pairs) {
        free_all_pairs_result(app_data->current_all_pairs);
        app_data->current_all_pairs = NULL;
    }

    app_data->highlight_target = -1;
    app_data->graph_mode = 0;

    gtk_spin_button_set_value(app_data->graph_vertices_input, 8);
    gtk_spin_button_set_value(app_data->graph_edges_input, 12);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_source_input), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_target_input), 7);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_algo_combo), 0);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
    gtk_text_buffer_set_text(buffer, "Interface réinitialisée.", -1);

    gtk_widget_queue_draw(app_data->graph_drawing_area);
}


// Return to main menu
static void on_graph_return_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *window = (GtkWidget *)data;
    gtk_widget_destroy(window);
}

// Handler for window destruction to stop timers
static void on_graph_window_destroy(GtkWidget *widget, gpointer data) {
    AppData *app_data = (AppData *)data;
    if (app_data && app_data->layout_timer_id != 0) {
        g_source_remove(app_data->layout_timer_id);
    }
}

// Create graph window
static void create_graph_window(GtkWidget *parent) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Gestion de Graphes et Plus Courts Chemins");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 700);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);

    AppData *app_data = g_new0(AppData, 1);
    app_data->current_graph = NULL;
    app_data->current_path_result = NULL;
    app_data->current_all_pairs = NULL;
    app_data->highlight_target = -1;
    app_data->graph_mode = 0;
    app_data->dragged_vertex = -1;

    // Main layout
    GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(window), main_hbox);

    // LEFT PANEL: Controls
    GtkWidget *control_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_size_request(control_vbox, 300, -1);
    gtk_box_pack_start(GTK_BOX(main_hbox), control_vbox, FALSE, FALSE, 0);

    // Configuration Frame
    GtkWidget *frame_config = gtk_frame_new(" Configuration ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_config, FALSE, FALSE, 0);
    GtkWidget *config_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_config), config_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(config_vbox), 5);

    // Directed checkbox
    app_data->graph_directed_check = GTK_CHECK_BUTTON(gtk_check_button_new_with_label("Graphe orienté"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app_data->graph_directed_check), TRUE);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->graph_directed_check), FALSE, FALSE, 0);

    // Data Type
    GtkWidget *label_type = gtk_label_new("Type de Données:");
    gtk_widget_set_halign(label_type, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_type, FALSE, FALSE, 0);

    app_data->graph_type_combo = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(app_data->graph_type_combo, "Entiers (Int)");
    gtk_combo_box_text_append_text(app_data->graph_type_combo, "Reels (Float)");
    gtk_combo_box_text_append_text(app_data->graph_type_combo, "Caracteres (Char)");
    gtk_combo_box_text_append_text(app_data->graph_type_combo, "Chaines de Caracteres");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_type_combo), 0);
    gtk_box_pack_start(GTK_BOX(config_vbox), GTK_WIDGET(app_data->graph_type_combo), FALSE, FALSE, 0);

    // Input Mode Selection
    GtkWidget *label_input_mode = gtk_label_new("Mode d'Entrée:");
    gtk_widget_set_halign(label_input_mode, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(config_vbox), label_input_mode, FALSE, FALSE, 5);

    GtkWidget *radio_random = gtk_radio_button_new_with_label(NULL, "Aléatoire");
    GtkWidget *radio_manual = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_random), "Manuel");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio_random), TRUE);
    gtk_box_pack_start(GTK_BOX(config_vbox), radio_random, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(config_vbox), radio_manual, FALSE, FALSE, 0);

    // Random controls container
    app_data->graph_random_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(config_vbox), app_data->graph_random_controls, FALSE, FALSE, 0);

    // Number of vertices
    GtkWidget *label_vertices = gtk_label_new("Nombre de sommets:");
    gtk_widget_set_halign(label_vertices, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(app_data->graph_random_controls), label_vertices, FALSE, FALSE, 0);

    app_data->graph_vertices_input = GTK_SPIN_BUTTON(gtk_spin_button_new_with_range(2, 30, 1));
    gtk_spin_button_set_value(app_data->graph_vertices_input, 8);
    gtk_box_pack_start(GTK_BOX(app_data->graph_random_controls), GTK_WIDGET(app_data->graph_vertices_input), FALSE, FALSE, 0);

    // Number of edges
    GtkWidget *label_edges = gtk_label_new("Nombre d'arêtes:");
    gtk_widget_set_halign(label_edges, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(app_data->graph_random_controls), label_edges, FALSE, FALSE, 0);

    app_data->graph_edges_input = GTK_SPIN_BUTTON(gtk_spin_button_new_with_range(1, 200, 1));
    gtk_spin_button_set_value(app_data->graph_edges_input, 12);
    gtk_box_pack_start(GTK_BOX(app_data->graph_random_controls), GTK_WIDGET(app_data->graph_edges_input), FALSE, FALSE, 0);

    // Manual controls container
    app_data->graph_manual_controls = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(config_vbox), app_data->graph_manual_controls, FALSE, FALSE, 0);

    GtkWidget *btn_add_edge = gtk_button_new_with_label("+ Ajouter une Arête");
    GdkRGBA add_color = {0.4, 0.7, 0.4, 1.0};
    gtk_widget_override_background_color(btn_add_edge, GTK_STATE_FLAG_NORMAL, &add_color);
    gtk_box_pack_start(GTK_BOX(app_data->graph_manual_controls), btn_add_edge, FALSE, FALSE, 0);

    GtkWidget *btn_clear_manual = gtk_button_new_with_label("Vider la Liste");
    gtk_box_pack_start(GTK_BOX(app_data->graph_manual_controls), btn_clear_manual, FALSE, FALSE, 2);

    // Initialize mode and connect signals
    app_data->graph_input_mode = 0;
    // Hide manual controls by default (start in random mode)
    gtk_widget_hide(app_data->graph_manual_controls);
    g_signal_connect(radio_random, "toggled", G_CALLBACK(on_graph_input_mode_toggled), app_data);
    g_signal_connect(radio_manual, "toggled", G_CALLBACK(on_graph_input_mode_toggled), app_data);
    g_signal_connect(btn_add_edge, "clicked", G_CALLBACK(on_graph_add_edge_dialog_clicked), app_data);
    g_signal_connect(btn_clear_manual, "clicked", G_CALLBACK(on_graph_clear_manual_clicked), app_data);

    gtk_box_pack_start(GTK_BOX(config_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);

    // Generate button (works for both modes)
    GtkWidget *btn_generate = gtk_button_new_with_label("Générer Graphe");
    gtk_widget_set_size_request(btn_generate, -1, 35);
    GdkRGBA gen_color = {0.2, 0.7, 0.3, 1.0};
    gtk_widget_override_background_color(btn_generate, GTK_STATE_FLAG_NORMAL, &gen_color);
    // Apply black color to the label inside the button
    GtkWidget *btn_gen_label = gtk_bin_get_child(GTK_BIN(btn_generate));
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_gen_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_generate, "clicked", G_CALLBACK(on_graph_generate_random_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(config_vbox), btn_generate, FALSE, FALSE, 0);

    // Clear button
    GtkWidget *btn_clear = gtk_button_new_with_label("Effacer Graphe");
    g_signal_connect(btn_clear, "clicked", G_CALLBACK(on_graph_clear_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(config_vbox), btn_clear, FALSE, FALSE, 0);

    // Algorithm Frame
    GtkWidget *sep1 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep1, FALSE, FALSE, 5);

    GtkWidget *frame_algo = gtk_frame_new(" Plus Court Chemin ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_algo, FALSE, FALSE, 0);
    GtkWidget *algo_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(frame_algo), algo_vbox);
    gtk_container_set_border_width(GTK_CONTAINER(algo_vbox), 5);

    // Algorithm selection
    GtkWidget *label_algo = gtk_label_new("Algorithme:");
    gtk_widget_set_halign(label_algo, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(algo_vbox), label_algo, FALSE, FALSE, 0);

    app_data->graph_algo_combo = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(app_data->graph_algo_combo, "Dijkstra");
    gtk_combo_box_text_append_text(app_data->graph_algo_combo, "Bellman-Ford");
    gtk_combo_box_text_append_text(app_data->graph_algo_combo, "Floyd-Warshall");
    gtk_combo_box_text_append_text(app_data->graph_algo_combo, "Arbre Couvrant (Prim)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app_data->graph_algo_combo), 0);
    gtk_box_pack_start(GTK_BOX(algo_vbox), GTK_WIDGET(app_data->graph_algo_combo), FALSE, FALSE, 0);

    // Source vertex
    GtkWidget *label_source = gtk_label_new("Sommet source:");
    gtk_widget_set_halign(label_source, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(algo_vbox), label_source, FALSE, FALSE, 0);

    app_data->graph_source_input = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_box_pack_start(GTK_BOX(algo_vbox), GTK_WIDGET(app_data->graph_source_input), FALSE, FALSE, 0);

    // Target vertex
    GtkWidget *label_target = gtk_label_new("Sommet cible:");
    gtk_widget_set_halign(label_target, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(algo_vbox), label_target, FALSE, FALSE, 0);

    app_data->graph_target_input = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_box_pack_start(GTK_BOX(algo_vbox), GTK_WIDGET(app_data->graph_target_input), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(algo_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);

    // Calculate button
    GtkWidget *btn_calculate = gtk_button_new_with_label("Calculer Plus Court Chemin");
    gtk_widget_set_size_request(btn_calculate, -1, 35);
    GdkRGBA calc_color = {0.2, 0.5, 0.9, 1.0};
    gtk_widget_override_background_color(btn_calculate, GTK_STATE_FLAG_NORMAL, &calc_color);
    // Apply black color to the label inside the button
    GtkWidget *btn_calc_label = gtk_bin_get_child(GTK_BIN(btn_calculate));
    gtk_widget_override_color(btn_calc_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_calc_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_calc_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_calc_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_calculate, "clicked", G_CALLBACK(on_graph_calculate_path_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(algo_vbox), btn_calculate, FALSE, FALSE, 0);

    // NAVIGATION FRAME
    GtkWidget *sep_nav = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(control_vbox), sep_nav, FALSE, FALSE, 10);

    GtkWidget *frame_nav = gtk_frame_new(" Navigation ");
    gtk_box_pack_start(GTK_BOX(control_vbox), frame_nav, FALSE, FALSE, 0);
    GtkWidget *nav_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(frame_nav), nav_box);
    gtk_container_set_border_width(GTK_CONTAINER(nav_box), 5);

    GtkWidget *btn_return = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_return, -1, 35);
    GdkRGBA ret_bg = {0.4, 0.6, 0.8, 1.0};
    gtk_widget_override_background_color(btn_return, GTK_STATE_FLAG_NORMAL, &ret_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_ret_label = gtk_bin_get_child(GTK_BIN(btn_return));
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_ret_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_return, "clicked", G_CALLBACK(on_graph_return_clicked), window);
    gtk_box_pack_start(GTK_BOX(nav_box), btn_return, TRUE, TRUE, 0);

    GtkWidget *btn_reset = gtk_button_new_with_label("Réinitialiser");
    gtk_widget_set_size_request(btn_reset, -1, 35);
    GdkRGBA rst_bg = {0.9, 0.7, 0.2, 1.0};
    gtk_widget_override_background_color(btn_reset, GTK_STATE_FLAG_NORMAL, &rst_bg);
    // Apply black color to the label inside the button
    GtkWidget *btn_rst_label = gtk_bin_get_child(GTK_BIN(btn_reset));
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_PRELIGHT, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_ACTIVE, &BLACK_COLOR);
    gtk_widget_override_color(btn_rst_label, GTK_STATE_FLAG_SELECTED, &BLACK_COLOR);
    g_signal_connect(btn_reset, "clicked", G_CALLBACK(on_graph_reset_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(nav_box), btn_reset, TRUE, TRUE, 0);

    GtkWidget *btn_layout = gtk_toggle_button_new_with_label("Layout Dynamique");
    gtk_widget_set_size_request(btn_layout, -1, 35);
    GdkRGBA lay_bg = {0.8, 0.4, 0.9, 1.0};
    gtk_widget_override_background_color(btn_layout, GTK_STATE_FLAG_NORMAL, &lay_bg);
    GtkWidget *btn_lay_label = gtk_bin_get_child(GTK_BIN(btn_layout));
    gtk_widget_override_color(btn_lay_label, GTK_STATE_FLAG_NORMAL, &BLACK_COLOR);
    g_signal_connect(btn_layout, "toggled", G_CALLBACK(on_graph_layout_toggled), app_data);
    gtk_box_pack_start(GTK_BOX(nav_box), btn_layout, TRUE, TRUE, 0);

    // RIGHT PANEL: Visualization
    GtkWidget *display_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_pack_start(GTK_BOX(main_hbox), display_vbox, TRUE, TRUE, 0);

    // Drawing area
    GtkWidget *frame_visual = gtk_frame_new(" Visualisation du Graphe ");
    GtkWidget *visual_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(visual_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    app_data->graph_drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app_data->graph_drawing_area, 800, 600);
    gtk_widget_override_background_color(app_data->graph_drawing_area, GTK_STATE_FLAG_NORMAL, &WHITE_COLOR);
    g_signal_connect(app_data->graph_drawing_area, "draw", G_CALLBACK(draw_graph_callback), app_data);

    // Mouse events for drag and drop
    gtk_widget_add_events(app_data->graph_drawing_area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);
    g_signal_connect(app_data->graph_drawing_area, "button-press-event", G_CALLBACK(on_graph_button_press), app_data);
    g_signal_connect(app_data->graph_drawing_area, "button-release-event", G_CALLBACK(on_graph_button_release), app_data);
    g_signal_connect(app_data->graph_drawing_area, "motion-notify-event", G_CALLBACK(on_graph_motion_notify), app_data);

    gtk_container_add(GTK_CONTAINER(visual_scroll), app_data->graph_drawing_area);
    gtk_container_add(GTK_CONTAINER(frame_visual), visual_scroll);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_visual, TRUE, TRUE, 0);

    // Info area
    GtkWidget *frame_info = gtk_frame_new(" Informations ");
    GtkWidget *info_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(info_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(info_scroll, -1, 150);

    app_data->graph_info_view = GTK_TEXT_VIEW(gtk_text_view_new());
    gtk_text_view_set_editable(app_data->graph_info_view, FALSE);
    gtk_text_view_set_wrap_mode(app_data->graph_info_view, GTK_WRAP_WORD);

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(app_data->graph_info_view);
    gtk_text_buffer_set_text(buffer, "Bienvenue ! Générez un graphe pour commencer.", -1);

    gtk_container_add(GTK_CONTAINER(info_scroll), GTK_WIDGET(app_data->graph_info_view));
    gtk_container_add(GTK_CONTAINER(frame_info), info_scroll);
    gtk_box_pack_start(GTK_BOX(display_vbox), frame_info, FALSE, FALSE, 0);

    // Memory cleanup
    g_signal_connect(window, "destroy", G_CALLBACK(on_graph_window_destroy), app_data);
    g_object_set_data_full(G_OBJECT(window), "app-data", app_data, g_free);

    gtk_widget_show_all(window);
}


// =========================================================================
//                             MENU PRINCIPAL ET INITIALISATION
// =========================================================================

static void module_callback(GtkWidget *widget, gpointer data) {
    const gchar *command = (const gchar *)data;
    if (!command) return;

    GtkWidget *parent_window = gtk_widget_get_toplevel(widget);
    if (!GTK_IS_WINDOW(parent_window)) return;

    // Creation directe - plus de g_idle_add
    if (g_strcmp0(command, "TABLEAUX") == 0) {
        create_array_window(parent_window);
        return;
    }
    if (g_strcmp0(command, "LISTES") == 0) {
        create_list_window(parent_window);
        return;
    }
    if (g_strcmp0(command, "ARBRES") == 0) {
        create_tree_window(parent_window);
        return;
    }
    if (g_strcmp0(command, "GRAPHES") == 0) {
        create_graph_window(parent_window);
        return;
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(parent_window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "La section %s n'est pas implementee pour ce TP.", command);

    gtk_window_set_title(GTK_WINDOW(dialog), "Module Non Disponible");
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// Enhanced button hover callback
static gboolean on_button_enter(GtkWidget *widget, GdkEventCrossing *event, gpointer data) {
    GdkRGBA hover_color = {0.95, 0.97, 1.0, 1.0};  // Light blue tint
    gtk_widget_override_background_color(widget, GTK_STATE_FLAG_NORMAL, &hover_color);
    return FALSE;
}

static gboolean on_button_leave(GtkWidget *widget, GdkEventCrossing *event, gpointer data) {
    GdkRGBA normal_color = {1.0, 1.0, 1.0, 1.0};  // White
    gtk_widget_override_background_color(widget, GTK_STATE_FLAG_NORMAL, &normal_color);
    return FALSE;
}

static GtkWidget *create_styled_button(GtkWidget *parent_grid, const gchar *text, const gchar *icon_name, const gchar *command, int row) {
    // Unified Blue Theme (Incredible Look)
    GdkRGBA color = {0.12, 0.56, 1.0, 1.0}; // Bleu vibrant unique (FST Blue)


    // Create main button
    GtkWidget *button = gtk_button_new();
    gtk_widget_set_size_request(button, -1, 80);  // Larger buttons
    gtk_widget_set_hexpand(button, TRUE);
    gtk_widget_set_halign(button, GTK_ALIGN_FILL);
    gtk_widget_set_margin_top(button, 8);
    gtk_widget_set_margin_bottom(button, 8);

    // White background
    GdkRGBA white = {1.0, 1.0, 1.0, 1.0};
    gtk_widget_override_background_color(button, GTK_STATE_FLAG_NORMAL, &white);

    // Main horizontal box with padding
    GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_widget_set_margin_start(main_hbox, 25);
    gtk_widget_set_margin_end(main_hbox, 25);
    gtk_widget_set_margin_top(main_hbox, 15);
    gtk_widget_set_margin_bottom(main_hbox, 15);

    // Colored accent bar (left side)
    GtkWidget *accent_box = gtk_event_box_new();
    gtk_widget_set_size_request(accent_box, 6, 50);
    gtk_widget_override_background_color(accent_box, GTK_STATE_FLAG_NORMAL, &color);
    gtk_box_pack_start(GTK_BOX(main_hbox), accent_box, FALSE, FALSE, 0);

    // Icon with colored background circle
    if (icon_name != NULL) {
        GtkWidget *icon_event_box = gtk_event_box_new();
        gtk_widget_set_size_request(icon_event_box, 54, 54);

        // Lighter version of the color for icon background
        GdkRGBA icon_bg = {
            color.red + (1.0 - color.red) * 0.7,
            color.green + (1.0 - color.green) * 0.7,
            color.blue + (1.0 - color.blue) * 0.7,
            1.0
        };
        gtk_widget_override_background_color(icon_event_box, GTK_STATE_FLAG_NORMAL, &icon_bg);

        GtkWidget *icon = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_DIALOG);  // Larger icon
        gtk_widget_set_margin_start(icon, 12);
        gtk_widget_set_margin_end(icon, 12);
        gtk_widget_set_margin_top(icon, 12);
        gtk_widget_set_margin_bottom(icon, 12);

        gtk_container_add(GTK_CONTAINER(icon_event_box), icon);
        gtk_box_pack_start(GTK_BOX(main_hbox), icon_event_box, FALSE, FALSE, 0);
    }

    // Text container
    GtkWidget *text_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_valign(text_vbox, GTK_ALIGN_CENTER);

    // Main title
    GtkWidget *label = gtk_label_new(text);
    PangoFontDescription *font_desc = pango_font_description_from_string("Segoe UI Bold 16");
    gtk_widget_override_font(label, font_desc);
    pango_font_description_free(font_desc);
    gtk_widget_override_color(label, GTK_STATE_FLAG_NORMAL, &color);
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(text_vbox), label, FALSE, FALSE, 0);

    // Subtitle
    const gchar *subtitles[] = {
        "Analysez et comparez les algorithmes de tri",
        "Manipulez des structures chaînées dynamiques",
        "Explorez les arbres binaires et N-aires",
        "Calculez les plus courts chemins"
    };

    GtkWidget *subtitle = gtk_label_new(subtitles[row % 4]);
    PangoFontDescription *sub_font = pango_font_description_from_string("Segoe UI 11");
    gtk_widget_override_font(subtitle, sub_font);
    pango_font_description_free(sub_font);

    GdkRGBA gray = {0.5, 0.5, 0.5, 1.0};
    gtk_widget_override_color(subtitle, GTK_STATE_FLAG_NORMAL, &gray);
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(text_vbox), subtitle, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(main_hbox), text_vbox, TRUE, TRUE, 0);

    // Arrow icon
    GtkWidget *arrow = gtk_image_new_from_icon_name("go-next-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_widget_override_color(arrow, GTK_STATE_FLAG_NORMAL, &color);
    gtk_box_pack_end(GTK_BOX(main_hbox), arrow, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(button), main_hbox);

    // Connect signals
    g_signal_connect(button, "clicked", G_CALLBACK(module_callback), g_strdup(command));
    g_signal_connect(button, "enter-notify-event", G_CALLBACK(on_button_enter), NULL);
    g_signal_connect(button, "leave-notify-event", G_CALLBACK(on_button_leave), NULL);

    gtk_grid_attach(GTK_GRID(parent_grid), button, 0, row, 1, 1);

    return button;
}


static GtkWidget *create_header_panel(void) {
    // Main header container
    GtkWidget *header_event_box = gtk_event_box_new();
    gtk_widget_set_size_request(header_event_box, -1, 160);

    // Gradient background (approximation with solid color - modern blue)
    GdkRGBA header_bg = {0.95, 0.97, 1.0, 1.0};  // Very light blue
    gtk_widget_override_background_color(header_event_box, GTK_STATE_FLAG_NORMAL, &header_bg);

    GtkWidget *header_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_valign(header_vbox, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(header_vbox, 30);
    gtk_widget_set_margin_bottom(header_vbox, 30);

    // Main title with emoji-like icon
    GtkWidget *title_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_halign(title_hbox, GTK_ALIGN_CENTER);

    // Icon
    // Logo
    // Use the specific uploaded image path
    // We create a pixbuf to scale it properly
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file_at_scale("C:/Users/mesrour/.gemini/antigravity/brain/8f951248-570e-43b4-b2a9-4f20ebf88f59/uploaded_image_1766916598773.png", 100, 100, TRUE, NULL);
    GtkWidget *title_icon;
    if (pixbuf) {
        title_icon = gtk_image_new_from_pixbuf(pixbuf);
        g_object_unref(pixbuf);
    } else {
        // Fallback if image not found
        title_icon = gtk_image_new_from_icon_name("applications-science-symbolic", GTK_ICON_SIZE_DIALOG);
    }
    
    gtk_box_pack_start(GTK_BOX(title_hbox), title_icon, FALSE, FALSE, 0);

    // Title text
    GtkWidget *title = gtk_label_new("Gestionnaire d'Algorithmes");
    PangoFontDescription *title_font = pango_font_description_from_string("Segoe UI Bold 32");
    gtk_widget_override_font(title, title_font);
    pango_font_description_free(title_font);

    // Gradient text color (using main color)
    GdkRGBA title_color = {0.15, 0.15, 0.25, 1.0};  // Dark blue-gray
    gtk_widget_override_color(title, GTK_STATE_FLAG_NORMAL, &title_color);

    gtk_box_pack_start(GTK_BOX(title_hbox), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header_vbox), title_hbox, FALSE, FALSE, 0);

    // Animated subtitle
    GtkWidget *description = gtk_label_new("🚀 Explorez, Analysez et Comparez les Structures de Données et Algorithmes");
    PangoFontDescription *desc_font = pango_font_description_from_string("Segoe UI 13");
    gtk_widget_override_font(description, desc_font);
    pango_font_description_free(desc_font);

    GdkRGBA desc_color = {0.4, 0.4, 0.5, 1.0};
    gtk_widget_override_color(description, GTK_STATE_FLAG_NORMAL, &desc_color);
    gtk_label_set_justify(GTK_LABEL(description), GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(header_vbox), description, FALSE, FALSE, 0);

    // Decorative line
    GtkWidget *line_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(line_box, GTK_ALIGN_CENTER);

    GtkWidget *line = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_size_request(line, 300, 3);
    GdkRGBA line_color = {0.2, 0.6, 0.86, 0.5};
    gtk_widget_override_background_color(line, GTK_STATE_FLAG_NORMAL, &line_color);
    gtk_box_pack_start(GTK_BOX(line_box), line, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(header_vbox), line_box, FALSE, FALSE, 5);

    gtk_container_add(GTK_CONTAINER(header_event_box), header_vbox);

    return header_event_box;
}

static void load_css(void) {
    // CSS dé©sactivé©
}

static void activate(GtkApplication *app, gpointer user_data) {
    load_css();

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Analyseur de Tri - Edition 2025");
    gtk_window_set_default_size(GTK_WINDOW(window), 750, 750);

    // Modern gradient background
    GdkRGBA window_bg = {0.98, 0.98, 0.99, 1.0};
    gtk_widget_override_background_color(window, GTK_STATE_FLAG_NORMAL, &window_bg);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), main_vbox);

    // Header
    GtkWidget *header_panel = create_header_panel();
    gtk_box_pack_start(GTK_BOX(main_vbox), header_panel, FALSE, FALSE, 0);

    // Content area with padding
    GtkWidget *content_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_start(content_box, 40);
    gtk_widget_set_margin_end(content_box, 40);
    gtk_widget_set_margin_top(content_box, 20);
    gtk_widget_set_margin_bottom(content_box, 30);

    // Menu section
    GtkWidget *menu_label = gtk_label_new("Choisissez un Module");
    PangoFontDescription *menu_font = pango_font_description_from_string("Segoe UI Semibold 14");
    gtk_widget_override_font(menu_label, menu_font);
    pango_font_description_free(menu_font);
    GdkRGBA label_color = {0.3, 0.3, 0.4, 1.0};
    gtk_widget_override_color(menu_label, GTK_STATE_FLAG_NORMAL, &label_color);
    gtk_widget_set_halign(menu_label, GTK_ALIGN_START);
    gtk_widget_set_margin_bottom(menu_label, 15);
    gtk_box_pack_start(GTK_BOX(content_box), menu_label, FALSE, FALSE, 0);

    // Button grid with modern frame
    GtkWidget *button_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(button_grid), 0);
    gtk_grid_set_row_homogeneous(GTK_GRID(button_grid), FALSE);
    gtk_widget_set_halign(button_grid, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand(button_grid, TRUE);

    // Modern card-style frame
    GtkWidget *frame = gtk_frame_new(NULL);
    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_NONE);
    gtk_container_add(GTK_CONTAINER(frame), button_grid);

    // White background for card
    GdkRGBA frame_bg = {1.0, 1.0, 1.0, 1.0};
    gtk_widget_override_background_color(frame, GTK_STATE_FLAG_NORMAL, &frame_bg);

    gtk_widget_set_margin_start(frame, 5);
    gtk_widget_set_margin_end(frame, 5);
    gtk_widget_set_margin_top(frame, 5);
    gtk_widget_set_margin_bottom(frame, 5);

    gtk_widget_set_hexpand(frame, TRUE);
    gtk_widget_set_halign(frame, GTK_ALIGN_FILL);

    // Modules disponibles (TP1 et TP2)
    create_styled_button(button_grid, "Tableaux", "view-sort-ascending", "TABLEAUX", 0);
    create_styled_button(button_grid, "Listes Chainees", "format-justify-left", "LISTES", 1);

    // Autres modules (pour l'interface, mais non implementes pour le TP)
    create_styled_button(button_grid, "Arbres", "emblem-documents", "ARBRES", 2);
    create_styled_button(button_grid, "Graphes", "network-wired", "GRAPHES", 3);

    gtk_box_pack_start(GTK_BOX(content_box), frame, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), content_box, TRUE, TRUE, 0);

    // Modern footer
    GtkWidget *footer_box = gtk_event_box_new();
    GdkRGBA footer_bg = {0.95, 0.97, 1.0, 1.0};
    gtk_widget_override_background_color(footer_box, GTK_STATE_FLAG_NORMAL, &footer_bg);
    gtk_widget_set_size_request(footer_box, -1, 50);

    GtkWidget *footer = gtk_label_new("✨ Projet de Développement C - 2025 ✨");
    PangoFontDescription *footer_font = pango_font_description_from_string("Segoe UI 10");
    gtk_widget_override_font(footer, footer_font);
    pango_font_description_free(footer_font);
    GdkRGBA footer_color = {0.4, 0.4, 0.5, 1.0};
    gtk_widget_override_color(footer, GTK_STATE_FLAG_NORMAL, &footer_color);
    gtk_label_set_justify(GTK_LABEL(footer), GTK_JUSTIFY_CENTER);

    gtk_container_add(GTK_CONTAINER(footer_box), footer);
    gtk_box_pack_end(GTK_BOX(main_vbox), footer_box, FALSE, FALSE, 0);

    gtk_widget_show_all(window);
}

int main(int argc, char **argv) {
    /* g_thread_init is deprecated and not needed in newer GLib */

    GtkApplication *app;
    int status;

    srand(time(NULL));

    app = gtk_application_new("org.fstm.structures", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    return status;
}

