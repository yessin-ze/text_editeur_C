/* ============================================================================
 * Mini Console Text Editor (Standard C)
 * ============================================================================
 * Compile: gcc -Wall -Wextra main.c -o editor
 * Run:     ./editor
 * ============================================================================ */

/* ============================================================================
 * SECTION 0: INCLUDES, CONSTANTS & DATA STRUCTURES
 * ============================================================================ */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* --- Constants ------------------------------------------------------------ */



/* --- Data Structures: Section 1  --- */
typedef struct Action {
    int type; // type of action (1=insert, 2=delete, 3=replace)
    int line_number;
    char *old_text;
    char *new_text;
    struct Action *next;
} Action;

typedef struct {
    Action *top;
    int size;
} ActionStack; // undo/redo stack

/* --- Data Structures: Section 2 ---------------- */
/* Liste simplement chainee des numeros de lignes. */
typedef struct LineRef {
    int line_number;
    struct LineRef *next;
} LineRef;

/* Noeud de l'arbre binaire de recherche (ABR). */
typedef struct WordNode {
    char *word;
    int frequency; // Nombre total d'occurrences
    LineRef *lines; // Liste chainee sans doublons
    struct WordNode *left, *right; // Fils gauche et droit
} WordNode;

/* Gestion de l'ABR. */
typedef struct {
    WordNode *root;
    int unique_words;
} WordIndex;

/* --- Data Structures: Section 3 ---------- */
//5edmet yesser
/* Codes retour fichiers :
 *  0 = OK
 * -1 = Erreur ouverture fichier
 * -2 = Erreur lecture / ecriture
 * -3 = Erreur memoire
 */

typedef struct LineNode {
    char *text;
    struct LineNode *prev;
    struct LineNode *next;
} LineNode;

typedef struct {
    LineNode *head;
    LineNode *tail;
    int line_count;
    char filename[256];
    int is_modified;
} Document;

typedef struct {
    int total_lines;
    int total_words;
    int total_chars;
    int longest_line;
    time_t last_saved;
} DocStats;

int save_document(Document *doc, const char *filename, DocStats *stats);
int load_document(Document *doc, const char *filename, DocStats *stats);
void compute_stats(const Document *doc, DocStats *stats);
void display_stats(const DocStats *stats, const Document *doc);

/* --- Function Prototypes -------------------------------------------------- */
/* Section 2 : ABR, recherche et remplacement.
 * 0 = succes, -1 = argument invalide,
 * -3 = erreur memoire.
 * find_and_replace retourne le nombre de
 * remplacements ou un code negatif.
 */

int insert_word(WordIndex *index, const char *word,
                int line_number);

int build_index(const Document *doc, WordIndex *index);

WordNode *search_word(const WordIndex *index,
                      const char *word);

void print_index(const WordNode *root);

void free_tree(WordNode *root);

int find_and_replace(Document *doc,
                     ActionStack *undo_stack,
                     ActionStack *redo_stack,
                     const char *word,
                     const char *replacement);

/* Fonctions auxiliaires de la section 2. */

int word_char(char c);

int valid_word(const char *word);

int add_line_ref(WordNode *node, int number);

int same_word(const char *text, int start,
              int end, const char *word);

/*fin des fcts auxiliaires de la section 2.*/

int insert_line(Document *doc, int position, const char *text);
int modify_line(Document *doc, int position, const char *text);
int delete_line(Document *doc, int position);
void free_document(Document *doc);
const char *get_line(const Document *doc, int position);
char *copy_string(const char *src);
void init_stack(ActionStack *stack);
void free_action(Action *act);
void clear_stack(ActionStack *stack);
int push_action(ActionStack *stack, int type, int line_number, const char *old_text, const char *new_text);
Action *pop_action(ActionStack *stack);
int undo(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack);
int redo(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack);
int editor_insert(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack, int position, const char *text);
int editor_modify(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack, int position, const char *new_text);
int editor_delete(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack, int position);


/* ============================================================================
 * SECTION 1: CORE ENGINE — DOUBLY LINKED LIST & UNDO/REDO STACKS (Person 1)
 * ============================================================================ */
int insert_line(Document *doc, int position, const char *text) //doc est un variable global c'est pour se la entre come pointer
{
    if (doc == NULL || text == NULL) {
        return -1; // Parametre invalide
    }
    if (position < 1 || position > doc->line_count + 1) {
        return -2; // Position invalide
    }

    // 1. Allouer le noeud
    LineNode *nouveau = malloc(sizeof(LineNode));
    if (nouveau == NULL) {
        return -3; // Erreur memoire
    }

    // 2. Allouer et copier le texte de la ligne
    nouveau->text = malloc(strlen(text) + 1);
    if (nouveau->text == NULL) {
        free(nouveau); // Eviter une fuite memoire si le 2e malloc echoue
        return -3;
    }
    strcpy(nouveau->text, text);

    if (doc->head == NULL) { // liste vide
        doc->head = nouveau;
        doc->tail = nouveau;
        nouveau->next = NULL;
        nouveau->prev = NULL;
    } else if (position == 1) {
        // Insertion au debut
        nouveau->next = doc->head;
        nouveau->prev = NULL;
        doc->head->prev = nouveau;
        doc->head = nouveau;
    } else if (position == doc->line_count + 1) { // insertion a la fin
        nouveau->next = NULL;
        nouveau->prev = doc->tail;
        doc->tail->next = nouveau;
        doc->tail = nouveau;
    } else {
        // Insertion a la position
        LineNode *courant = doc->head;
        for (int i = 1; i < position; i++) {
            courant = courant->next;
        }
        nouveau->next = courant;
        nouveau->prev = courant->prev;
        courant->prev->next = nouveau;
        courant->prev = nouveau;
    }

    doc->line_count++;
    doc->is_modified = 1;
    return 0; // Succes
}

int modify_line(Document *doc, int position, const char *text) {
    if (doc == NULL || text == NULL) {
        return -1; // Parametre invalide
    }
    if (position < 1 || position > doc->line_count) {
        return -2; // Position invalide
    }

    char *nouveau_texte = malloc(strlen(text) + 1);
    if (nouveau_texte == NULL) {
        return -3; // Erreur memoire
    }
    strcpy(nouveau_texte, text);

    LineNode *courant = NULL;
    if (position == 1) {
        courant = doc->head;
    } else if (position == doc->line_count) {
        courant = doc->tail;
    } else {
        courant = doc->head;
        for (int i = 1; i < position; i++) {
            courant = courant->next;
        }
    }

    free(courant->text);
    courant->text = nouveau_texte;

    doc->is_modified = 1;
    return 0; // Succes
}

int delete_line(Document *doc, int position) {
    if (doc == NULL) {
        return -1; // Parametre invalide
    }
    if (position < 1 || position > doc->line_count) {
        return -2; // Position invalide
    }

    LineNode *cible = NULL;
    if (doc->line_count == 1) {
        // Cas 1 : C'etait la seule ligne du document
        cible = doc->head;
        doc->head = NULL;
        doc->tail = NULL;
    } else if (position == 1) {
        cible = doc->head;
        doc->head = doc->head->next;
        doc->head->prev = NULL;
    } else if (position == doc->line_count) {
        cible = doc->tail;
        doc->tail = doc->tail->prev;
        doc->tail->next = NULL;
    } else {
        cible = doc->head;
        for (int i = 1; i < position; i++) {
            cible = cible->next;
        }
        cible->prev->next = cible->next;
        cible->next->prev = cible->prev;
    }

    free(cible->text);
    free(cible);
    doc->line_count--;
    doc->is_modified = 1;
    return 0; // Succes
}

void free_document(Document *doc) {
    if (doc == NULL) return;

    LineNode *courant = doc->head;
    while (courant != NULL) {
        LineNode *suivant = courant->next; // Sauvegarder le suivant AVANT de liberer
        free(courant->text);
        free(courant);
        courant = suivant;
    }

    doc->head = NULL;
    doc->tail = NULL;
    doc->line_count = 0;
    doc->is_modified = 0;
}

const char *get_line(const Document *doc, int position) {
    if (doc == NULL || position < 1 || position > doc->line_count) {
        return NULL;
    }
    if (position == 1) return doc->head->text;
    if (position == doc->line_count) return doc->tail->text;

    LineNode *courant = doc->head;
    for (int i = 1; i < position; i++) {
        courant = courant->next;
    }
    return courant->text;
}// on va utiliser ca pour retourner la cahien avant la modification ou suprimation

// Petit utilitaire pour dupliquer une chaine proprement and safely  (standard C, portable)
char *copy_string(const char *src) {
    if (src == NULL) return NULL;
    char *copy = malloc(strlen(src) + 1);
    if (copy == NULL) return NULL;
    strcpy(copy, src);
    return copy;
}

void init_stack(ActionStack *stack) {
    stack->top = NULL;
    stack->size = 0;
}

void free_action(Action *act) {
    if (act == NULL) return;
    free(act->old_text); // free(NULL) est sans danger en C
    free(act->new_text);
    free(act);
}

void clear_stack(ActionStack *stack) {
    if (stack == NULL) return;
    Action *courant = stack->top;
    while (courant != NULL) {
        Action *suivant = courant->next;
        free_action(courant);
        courant = suivant;
    }
    stack->top = NULL;
    stack->size = 0;
}

//  Empiler
int push_action(ActionStack *stack, int type, int line_number,
                const char *old_text, const char *new_text) {
    if (stack == NULL) return -1;

    Action *act = malloc(sizeof(Action));
    if (act == NULL) return -3;

    act->type = type;
    act->line_number = line_number;
    act->old_text = copy_string(old_text);
    act->new_text = copy_string(new_text);

    // Verifier si une allocation de chaine a echoue
    if ((old_text != NULL && act->old_text == NULL) ||
        (new_text != NULL && act->new_text == NULL)) {
        free_action(act);
        return -3;
    }

    act->next = stack->top;
    stack->top = act;
    stack->size++;
    return 0;
}

// Depiler 
Action *pop_action(ActionStack *stack) {
    if (stack == NULL || stack->top == NULL) return NULL;

    Action *act = stack->top;
    stack->top = act->next;
    act->next = NULL;
    stack->size--;
    return act;
}
int undo(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack) {
    Action *act = pop_action(undo_stack);
    if (act == NULL) {
        return -1; // Rien a annuler
    }

    int status = 0;
    switch (act->type) {
        case 1: // Annuler un INSERT -> on supprime la ligne
            status = delete_line(doc, act->line_number);
            break;
        case 2: // Annuler un DELETE -> on reinserer l'ancienne ligne
            status = insert_line(doc, act->line_number, act->old_text);
            break;
        case 3: // Annuler un MODIFY -> on remet l'ancien texte
            status = modify_line(doc, act->line_number, act->old_text);
            break;
        default:
            status = -1;
            break;
    }

    if (status == 0) {
        // Transferer l'action sur redo_stackk
        act->next = redo_stack->top;
        redo_stack->top = act;
        redo_stack->size++;
    } else {
        free_action(act);
    }
    return status;
}   
int redo(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack) {
    Action *act = pop_action(redo_stack);
    if (act == NULL) {
        return -1; // Rien a retablir
    }

    int status = 0;
    switch (act->type) {
        case 1: // Retablir un INSERT -> on reinserer new_text
            status = insert_line(doc, act->line_number, act->new_text);
            break;
        case 2: // Retablir un DELETE -> on resupprime la ligne
            status = delete_line(doc, act->line_number);
            break;
        case 3: // Retablir un MODIFY -> on remet new_text
            status = modify_line(doc, act->line_number, act->new_text);
            break;
        default:
            status = -1;
            break;
    }

    if (status == 0) {
        // Transferer l'action sur undo_stack
        act->next = undo_stack->top;
        undo_stack->top = act;
        undo_stack->size++;
    } else {
        free_action(act);
    }
    return status;
}
// 1. Inserer une ligne + enregistrer dans undo_stack
int editor_insert(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack,int position, const char *text) {
    int status = insert_line(doc, position, text);
    if (status != 0) {
        return status; // Rien modifie
    }

    if (push_action(undo_stack, 1, position, NULL, text) != 0) { // sauve garde le action
        delete_line(doc, position); // Rollback si manque de memoire
        return -3;
    }

    clear_stack(redo_stack); // Toute nouvelle edition invalide l'historique Redo just comme ctr +z et ctr + shift + z 
    return 0;
}

// 2. Modifier une ligne + enregistrer l'ancien et le nouveau texte
int editor_modify(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack,int position, const char *new_text) {
    if (doc == NULL || new_text == NULL) {
        return -1;
    }

    const char *old_text = get_line(doc, position);
    if (old_text == NULL) {
        return -2; // Position invalide
    }

    // Copier old_text dans undo_stack AVANT que modify_line ne le libere
    if (push_action(undo_stack, 3, position, old_text, new_text) != 0) {
        return -3;
    }

    int status = modify_line(doc, position, new_text);
    if (status != 0) {
        free_action(pop_action(undo_stack)); // Rollback si modify_line echoue
        return status;
    }

    clear_stack(redo_stack);
    return 0;
}

// 3. Supprimer une ligne + enregistrer le texte supprime
int editor_delete(Document *doc, ActionStack *undo_stack, ActionStack *redo_stack,int position) {
    if (doc == NULL) {
        return -1;
    }

    const char *old_text = get_line(doc, position);
    if (old_text == NULL) {
        return -2; // Position invalide
    }

    // Copier old_text dans undo_stack AVANT que delete_line ne le libere
    if (push_action(undo_stack, 2, position, old_text, NULL) != 0) {
        return -3;
    }

    int status = delete_line(doc, position);
    if (status != 0) {
        free_action(pop_action(undo_stack)); // Rollback si delete_line echoue
        return status;
    }

    clear_stack(redo_stack);
    return 0;
}


/* ============================================================================
 * SECTION 2: ABR SEARCH & REPLACE (Person 2)
 * ============================================================================ */
/* Un mot est une suite de lettres, chiffres ou underscores.
 * La comparaison respecte les majuscules. */
int word_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}
int valid_word(const char *word) {
    if (word == NULL || *word == '\0') return 0;
    for (int i = 0; word[i] != '\0'; i++) {
        if (!word_char(word[i])) return 0;
    }
    return 1;
}

/* Liste simplement chainee : ajouter une reference sans doublon,
 * en ordre croissant. */
int add_line_ref(WordNode *node, int number) {
    LineRef *current = node->lines;
    LineRef *previous = NULL;
    while (current != NULL && current->line_number < number) {
        previous = current;
        current = current->next;
    }
    if (current != NULL && current->line_number == number) return 0;

    LineRef *ref = malloc(sizeof(LineRef));
    if (ref == NULL) return -3;
    ref->line_number = number;
    // Relier la nouvelle cellule a la liste (debut ou milieu/fin).
    ref->next = current;
    if (previous == NULL) node->lines = ref;
    else previous->next = ref;
    return 0;
}

/* Inserer un mot dans l'ABR ou incrementer sa frequence. */
int insert_word(WordIndex *index, const char *word, int line_number) {
    if (index == NULL || !valid_word(word) || line_number < 1) return -1;

    // ABR : partir de la racine et retenir le parent du futur noeud.
    WordNode *current = index->root;
    WordNode *parent = NULL;
    int cmp = 0;
    while (current != NULL) {
        cmp = strcmp(word, current->word);
        if (cmp == 0) {
            // Mot deja present : frequence + liste de references.
            if (add_line_ref(current, line_number) != 0) return -3;
            current->frequency++;
            return 0;
        }
        parent = current;
        // ABR : mot plus petit a gauche, plus grand a droite.
        if (cmp < 0) current = current->left;
        else current = current->right;
    }

    // Allocation dynamique d'un nouveau noeud de l'ABR.
    WordNode *node = malloc(sizeof(WordNode));
    if (node == NULL) return -3;
    node->word = copy_string(word);
    node->frequency = 1;
    node->lines = NULL;
    node->left = NULL;
    node->right = NULL;
    if (node->word == NULL || add_line_ref(node, line_number) != 0) {
        free_tree(node);
        return -3;
    }

    // Relier le noeud a son parent, ou creer la racine.
    if (parent == NULL) index->root = node;
    else if (cmp < 0) parent->left = node;
    else parent->right = node;
    index->unique_words++;
    return 0;
}

/* Reconstruire l'index a partir du document actuel.
 * index doit etre initialise a {NULL, 0} avant le premier appel. */
int build_index(const Document *doc, WordIndex *index) {
    if (doc == NULL || index == NULL) return -1;

    free_tree(index->root);
    index->root = NULL;
    index->unique_words = 0;

    // Parcours de la liste doublement chainee du document (section 1).
    const LineNode *line = doc->head;
    int number = 1;
    while (line != NULL) {
        // Copie temporaire pour ne pas modifier le texte original.
        char *buffer = copy_string(line->text);
        if (buffer == NULL) {
            free_tree(index->root);
            index->root = NULL;
            index->unique_words = 0;
            return -3;
        }
        int i = 0;
        while (buffer[i] != '\0') {
            if (!word_char(buffer[i])) {
                i++;
            } else {
                int start = i;
                while (word_char(buffer[i])) i++;
                char separator = buffer[i];
                buffer[i] = '\0';
                // Inserer le mot extrait dans l'ABR.
                if (insert_word(index, buffer + start, number) != 0) {
                    free(buffer);
                    free_tree(index->root);
                    index->root = NULL;
                    index->unique_words = 0;
                    return -3;
                }
                buffer[i] = separator;
            }
        }
        free(buffer);
        line = line->next;
        number++;
    }
    return 0;
}

/* Recherche dans l'ABR : suivre une seule branche a chaque comparaison. */
WordNode *search_word(const WordIndex *index, const char *word) {
    if (index == NULL || !valid_word(word)) return NULL;
    WordNode *current = index->root;
    while (current != NULL) {
        int cmp = strcmp(word, current->word);
        if (cmp == 0) return current;
        if (cmp < 0) current = current->left;
        else current = current->right;
    }
    return NULL;
}

/* Parcours infixe : gauche, racine, droite. */
void print_index(const WordNode *root) {
    if (root == NULL) return;
    print_index(root->left);
    printf("%s : %d occurrence(s), lignes :", root->word, root->frequency);
    // Parcourir la liste chainee des numeros de lignes.
    const LineRef *ref = root->lines;
    while (ref != NULL) {
        printf(" %d", ref->line_number);
        ref = ref->next;
    }
    printf("\n");
    print_index(root->right);
}

/* Parcours postfixe : liberer les fils avant leur parent. */
void free_tree(WordNode *root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    // Liberer aussi la liste chainee associee a chaque noeud.
    LineRef *ref = root->lines;
    while (ref != NULL) {
        LineRef *next = ref->next;
        free(ref);
        ref = next;
    }
    free(root->word);
    free(root);
}

/* Comparer le mot situe entre start et end (end exclu)
 * avec le mot recherche, caractere par caractere. */
int same_word(const char *text, int start, int end, const char *word) {
    int i = start;
    int j = 0;

    while (i < end && word[j] != '\0' && text[i] == word[j]) {
        i++;
        j++;
    }
    if (i == end && word[j] == '\0') return 1;
    return 0;
}

/* Remplacer les mots entiers en conservant les separateurs.
 * Une action Undo par ligne modifiee.
 * Reconstruire l'index apres l'appel.
 * En cas d'erreur, les lignes deja modifiees restent annulables. */
int find_and_replace(Document *doc, ActionStack *undo_stack,
                     ActionStack *redo_stack, const char *word,
                     const char *replacement) {
    /* Limite de securite pour utiliser des longueurs de type int. */
    const int max_length = 1000000;
    int old_len, new_len, total = 0, number = 1;
    LineNode *line;

    if (doc == NULL || undo_stack == NULL || redo_stack == NULL ||
        !valid_word(word) || !valid_word(replacement)) return -1;
    if (strcmp(word, replacement) == 0) return 0;
    if (strlen(word) > (unsigned int)max_length ||
        strlen(replacement) > (unsigned int)max_length)
        return -1;

    old_len = strlen(word);
    new_len = strlen(replacement);
    // Parcourir la liste doublement chainee des lignes (section 1).
    line = doc->head;

    while (line != NULL) {
        const char *text = line->text;
        int length, i = 0, start, count = 0;
        if (strlen(text) > (unsigned int)max_length) return -1;
        length = strlen(text);

        /* 1. Compter les occurrences du mot entier dans la ligne. */
        while (text[i] != '\0') {
            if (!word_char(text[i])) {
                i++;
            } else {
                start = i;
                while (word_char(text[i])) i++;
                if (same_word(text, start, i, word)) count++;
            }
        }

        if (count > 0) {
            int base, new_length, j = 0, k, status;
            char *result;

            /* 2. Calculer la nouvelle taille avant malloc.
             * base = longueur de la ligne sans les mots remplaces. */
            base = length - count * old_len;
            if (count > (max_length - base) / new_len) return -1;
            new_length = base + count * new_len;
            result = malloc(new_length + 1);
            if (result == NULL) return -3;

            /* 3. Construire la nouvelle ligne caractere par caractere. */
            i = 0;
            while (text[i] != '\0') {
                if (!word_char(text[i])) {
                    result[j] = text[i];
                    j++;
                    i++;
                } else {
                    start = i;
                    while (word_char(text[i])) i++;
                    if (same_word(text, start, i, word)) {
                        for (k = 0; k < new_len; k++) {
                            result[j] = replacement[k];
                            j++;
                        }
                    } else {
                        for (k = start; k < i; k++) {
                            result[j] = text[k];
                            j++;
                        }
                    }
                }
            }
            result[j] = '\0';

            /* 4. Piles Undo/Redo (section 1) : editor_modify appelle
             * modify_line, empile l'action dans Undo et vide Redo. */
            status = editor_modify(doc, undo_stack, redo_stack,
                                   number, result);
            free(result);
            if (status != 0) return status;
            total = total + count;
        }
        line = line->next;
        number++;
    }
    return total;
}


/* ============================================================================
 * SECTION 3: FILE I/O & DOCUMENT STATISTICS (Person 3)
 * ============================================================================ */
//5edmet yesser 
/* Sauvegarder le document dans un fichier .txt */
int save_document(Document *doc, const char *filename, DocStats *stats) {
    if (doc == NULL || filename == NULL) {
        return -1;
    }

    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        return -1;
    }

    LineNode *courant = doc->head;
    while (courant != NULL) {
        if (fprintf(f, "%s\n", courant->text) < 0) {
            fclose(f);
            return -2;
        }
        courant = courant->next;
    }

    fclose(f);

    strcpy(doc->filename, filename);
    doc->is_modified = 0;

    if (stats != NULL) {
        compute_stats(doc, stats);
        stats->last_saved = time(NULL);
    }

    return 0;
}

/* Charger un fichier .txt dans le document */
int load_document(Document *doc, const char *filename, DocStats *stats) {
    if (doc == NULL || filename == NULL) {
        return -1;
    }

    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        return -1;
    }

    free_document(doc);
    strcpy(doc->filename, filename);

    char ligne[1024];
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        /* Enlever '\n' a la fin */
        ligne[strcspn(ligne, "\r\n")] = '\0';

        if (insert_line(doc, doc->line_count + 1, ligne) != 0) {
            fclose(f);
            return -3;
        }
    }

    if (ferror(f)) {
        fclose(f);
        return -2;
    }

    fclose(f);
    doc->is_modified = 0;

    if (stats != NULL) {
        compute_stats(doc, stats);
    }

    return 0;
}

/* Calculer les statistiques du document */
void compute_stats(const Document *doc, DocStats *stats) {
    if (doc == NULL || stats == NULL) {
        return;
    }

    stats->total_lines = 0;
    stats->total_words = 0;
    stats->total_chars = 0;
    stats->longest_line = 0;

    LineNode *courant = doc->head;
    while (courant != NULL) {
        int longueur = (int)strlen(courant->text);
        int dans_un_mot = 0;

        stats->total_lines++;
        stats->total_chars += longueur;

        if (longueur > stats->longest_line) {
            stats->longest_line = longueur;
        }

        for (int i = 0; courant->text[i] != '\0'; i++) {
            if (isspace((unsigned char)courant->text[i])) {
                dans_un_mot = 0;
            } else if (dans_un_mot == 0) {
                dans_un_mot = 1;
                stats->total_words++;
            }
        }

        courant = courant->next;
    }
}

/* Afficher les statistiques */
void display_stats(const DocStats *stats, const Document *doc) {
    if (stats == NULL || doc == NULL) {
        return;
    }

    printf("\n--- Statistiques ---\n");
    printf("Fichier : %s\n", doc->filename[0] != '\0' ? doc->filename : "Aucun");
    printf("Lignes : %d\n", stats->total_lines);
    printf("Mots : %d\n", stats->total_words);
    printf("Caracteres : %d\n", stats->total_chars);
    printf("Ligne la plus longue : %d caracteres\n", stats->longest_line);

    if (stats->last_saved == 0) {
        printf("Derniere sauvegarde : Jamais\n");
    } else {
        struct tm *info_temps = localtime(&stats->last_saved);
        char date_str[50];
        strftime(date_str, sizeof(date_str), "%d/%m/%Y %H:%M:%S", info_temps);
        printf("Derniere sauvegarde : %s\n", date_str);
    }
}

/* ============================================================================
 * SECTION 4: CONSOLE UI & MAIN (Person 4)
 * ============================================================================ */

int main(void) {
    return 0;
}
