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


/* ============================================================================
 * SECTION 1: CORE ENGINE — DOUBLY LINKED LIST & UNDO/REDO STACKS (Person 1)
 * ============================================================================ */


/* ============================================================================
 * SECTION 2: ABR SEARCH & REPLACE (Person 2)
 * ============================================================================ */


/* ============================================================================
 * SECTION 3: FILE I/O & DOCUMENT STATISTICS (Person 3)
 * ============================================================================ */
//5edmet yesser 
/* Vider les lignes actuelles d'un document */
void vider_lignes(Document *doc) {
    LineNode *courant = doc->head;
    while (courant != NULL) {
        LineNode *suivant = courant->next;
        free(courant->text);
        free(courant);
        courant = suivant;
    }
    doc->head = NULL;
    doc->tail = NULL;
    doc->line_count = 0;
}

/* Ajouter une ligne a la fin du document */
int ajouter_ligne_fin(Document *doc, const char *texte) {
    LineNode *nouveau = malloc(sizeof(LineNode));
    if (nouveau == NULL) {
        return -3;
    }

    nouveau->text = malloc(strlen(texte) + 1);
    if (nouveau->text == NULL) {
        free(nouveau);
        return -3;
    }

    strcpy(nouveau->text, texte);
    nouveau->prev = doc->tail;
    nouveau->next = NULL;

    if (doc->tail == NULL) {
        doc->head = nouveau;
        doc->tail = nouveau;
    } else {
        doc->tail->next = nouveau;
        doc->tail = nouveau;
    }

    doc->line_count++;
    return 0;
}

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

    vider_lignes(doc);
    strcpy(doc->filename, filename);
    doc->is_modified = 0;

    char ligne[1024];
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        /* Enlever '\n' a la fin */
        ligne[strcspn(ligne, "\r\n")] = '\0';

        if (ajouter_ligne_fin(doc, ligne) != 0) {
            fclose(f);
            return -3;
        }
    }

    if (ferror(f)) {
        fclose(f);
        return -2;
    }

    fclose(f);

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
