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
