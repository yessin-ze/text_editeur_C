# 06 | Bloc-notes intelligent avec annulation et rétablissement

## 1. Présentation générale

Ce projet consiste à développer en langage **C** un mini-éditeur de texte en mode console permettant de créer, consulter, modifier, sauvegarder et charger des documents organisés en lignes, tout en gérant l'annulation (`Undo`) et le rétablissement (`Redo`) des modifications, ainsi que l'indexation des mots et l'affichage des statistiques du document.

Conformément aux règles d'organisation du projet :

* L'ensemble du code est regroupé dans un fichier unique `main.c` (sans fichiers d'en-tête `.h` personnalisés et sans `enum`).

* Les structures et prototypes sont définis en haut de `main.c`, puis le code est structuré en sections assignées à chaque membre de l'équipe.

* Les branchements et codes d'état utilisent des entiers (`int`) et des blocs `switch-case`.

### Justifications des structures de données

* **Liste doublement chaînée (`Document` / `LineNode`) :** permet d'insérer, modifier et supprimer une ligne à n'importe quelle position sans décaler un tableau, avec accès direct au début (`head`) et à la fin (`tail`) ainsi qu'un parcours bidirectionnel.
* **Deux piles d'actions (`ActionStack` / `Action` — Pattern Commande) :** au lieu de dupliquer l'intégralité du document à chaque édition, seules les opérations élémentaires (`insert`, `delete`, `modify`) sont empilées dans `undo_stack` et transférées vers `redo_stack` lors d'un `Undo`, ce qui réduit fortement l'empreinte mémoire.
* **Arbre Binaire de Recherche (`WordIndex` / `WordNode` / `LineRef`) :** indexe les mots distincts avec leur fréquence et la liste chaînée sans doublons de leurs numéros de ligne, permettant une recherche rapide et un affichage trié via un parcours infixe.

## 2. Organisation de l'équipe et architecture (`main.c`)

| Membre | Section (`main.c`) | Modules et responsabilités | Structures / Codes principaux | 
| ----- | ----- | ----- | ----- | 
| **Mohamed Yassine zegnanie** | Section 1 | Gestion des lignes (CRUD) + Annulation / Rétablissement (`Undo` / `Redo`) | `LineNode`, `Document`, `Action`, `ActionStack` | 
| **Mohamed chaabouni** | Section 2 | Index alphabétique par ABR, recherche et rechercher-remplacer | `LineRef`, `WordNode`, `WordIndex` | 
| **Yesser Ajil** | Section 3 | Sauvegarde / ouverture de fichiers `.txt` + Statistiques du document | `DocStats`, codes retour `0`, `-1`, `-2`, `-3` | 
| **Wanis Tbouli** | Section 4 + `data/` + `README.md` | Affichage du document, menu console, saisie sécurisée, jeux de test et documentation | `EditorState`, `switch (choice)` | 

## Explication détaillée du code — Section 2 : ABR, recherche et remplacement

La section 2 réalise le module complémentaire d'indexation des mots et de recherche, ainsi que la fonctionnalité de recherche et remplacement.

### Structures de données

* `LineRef` : liste simplement chaînée des numéros de lignes où apparaît un mot, sans doublons.
* `WordNode` : nœud de l'arbre binaire de recherche (ABR), contenant le mot, sa fréquence, la liste de ses références et les pointeurs vers ses fils gauche et droit.
* `WordIndex` : contient la racine de l'ABR et le nombre de mots distincts.

### Fonctions principales

* `insert_word` : compare les mots avec `strcmp` pour descendre à gauche ou à droite dans l'ABR. Si le mot existe déjà, sa fréquence est incrémentée et sa liste de références est mise à jour.
* `build_index` : libère l'ancien arbre, parcourt la liste doublement chaînée du document et insère chaque mot dans l'ABR à partir d'une copie temporaire de la ligne.
* `search_word` : recherche un mot en suivant les branches de l'ABR. Retourne un pointeur vers le nœud trouvé ou `NULL`.
* `print_index` : utilise le parcours infixe (gauche, racine, droite) pour afficher les mots dans l'ordre de comparaison de `strcmp`, leur fréquence et leurs numéros de lignes.
* `free_tree` : utilise le parcours postfixe (gauche, droite, racine) pour libérer les nœuds, les chaînes et les listes de références.
* `find_and_replace` : parcourt les lignes, remplace les occurrences de mots entiers en conservant les séparateurs et appelle `editor_modify` de la section 1. Cette fonction utilise les piles Undo/Redo et enregistre une action par ligne modifiée.

### Choix de conception et intégration

Les mots sont constitués de lettres, chiffres ou `_`. La recherche distingue majuscules et minuscules ; les caractères accentués UTF-8 ne sont pas entièrement pris en charge. Le remplacement accepte un mot de remplacement non vide et limite la longueur des lignes traitées à un million de caractères. En cas d'erreur pendant le remplacement, les lignes déjà modifiées restent annulables.

L'index doit être initialisé avec `WordIndex index = {NULL, 0};`, puis reconstruit avec `build_index` avant la recherche et l'affichage de l'index, notamment après une édition, un Undo/Redo ou un chargement. Le code de retour doit être contrôlé avant d'utiliser l'index. `free_tree(index.root)` libère l'arbre à la fin de l'utilisation.

La section utilise les listes chaînées, les ABR et, indirectement, les piles de la section 1. Elle n'utilise pas de file d'attente. Les notions principales proviennent des cours ProgC-S5 à S10.


## 3. Explication détaillée du code — Section 3 (**Yesser Ajil**)

La **Section 3** prend en charge le **Module obligatoire #5** (persistance des documents au format `.txt`) et le **Module complémentaire #2** (calcul et affichage des statistiques du document et des métadonnées de session).

### 3.1. Structure `DocStats` et codes retour `int`

La structure `DocStats` regroupe les statistiques calculées sur le document ainsi que l'horodatage de la dernière sauvegarde :

```
typedef struct {
    int total_lines;
    int total_words;
    int total_chars;
    int longest_line;
    time_t last_saved;
} DocStats;

```

Les fonctions d'entrée/sortie fichier retournent des codes entiers explicites :

* `0` : opération réussie.

* `-1` : erreur d'ouverture de fichier (`fopen` a retourné `NULL`).

* `-2` : erreur de lecture ou d'écriture (`fprintf` en échec ou `ferror` détecté).

* `-3` : erreur d'allocation mémoire (`malloc` a retourné `NULL`).

### 3.2. Fonctions internes de gestion des lignes

* `vider_lignes(Document *doc)` : parcourt la liste doublement chaînée à partir de `doc->head`, sauvegarde `courant->next` avant de libérer `courant->text` puis `courant` (évitant tout accès après libération), et réinitialise `head`, `tail` à `NULL` ainsi que `line_count` à `0`.

* `ajouter_ligne_fin(Document *doc, const char *texte)` : alloue dynamiquement un `LineNode` et une chaîne de taille `strlen(texte) + 1` (incluant l'octet du caractère nul `'\0'`), copie le texte avec `strcpy`, insère le nœud en fin de liste (`tail`) et incrémente `line_count`. En cas d'échec d'allocation, la mémoire partiellement allouée est libérée et la fonction retourne `-3`.

### 3.3. Enregistrement et chargement de fichiers (`.txt`)

* `save_document(Document *doc, const char *filename, DocStats *stats)` :

  1. Vérifie la validité des pointeurs `doc` et `filename` (retourne `-1` si invalides).

  2. Ouvre `filename` en mode écriture (`"w"`). Si l'ouverture échoue, retourne `-1`.

  3. Parcourt la liste des lignes de `doc->head` à `doc->tail` et écrit chaque ligne suivie de `\n` via `fprintf`. En cas d'échec d'écriture, ferme le fichier et retourne `-2`.

  4. Ferme le fichier, met à jour `doc->filename`, remet `doc->is_modified` à `0`, recalcule les statistiques et enregistre l'heure actuelle dans `stats->last_saved` via `time(NULL)`.

  5. Retourne `0`.

* `load_document(Document *doc, const char *filename, DocStats *stats)` :

  1. Vérifie `doc` et `filename` puis ouvre le fichier en mode lecture (`"r"`). Retourne `-1` si l'ouverture échoue.

  2. Vide les lignes existantes de `doc` avec `vider_lignes(doc)`, met à jour `doc->filename` et `doc->is_modified = 0`.

  3. Lit le fichier ligne par ligne avec `fgets`, retire les caractères `\r` et `\n` en fin de ligne grâce à `ligne[strcspn(ligne, "\r\n")] = '\0'`, et ajoute chaque ligne via `ajouter_ligne_fin`. Retourne `-3` si l'allocation mémoire échoue.

  4. Contrôle `ferror(f)` pour détecter d'éventuelles erreurs de lecture (retourne `-2` si vrai), ferme le fichier, met à jour les statistiques et retourne `0`.

### 3.4. Calcul et affichage des statistiques

* `compute_stats(const Document *doc, DocStats *stats)` :

  * Initialise `total_lines`, `total_words`, `total_chars` et `longest_line` à `0`.

  * Parcourt chaque `LineNode` : incrémente `total_lines`, additionne `strlen(courant->text)` à `total_chars` et met à jour `longest_line` si la ligne courante est plus longue.

  * Compte les mots caractère par caractère avec `isspace` (`<ctype.h>`) et un indicateur `dans_un_mot` (`0` ou `1`) afin de ne pas compter plusieurs fois un mot séparé par plusieurs espaces ou tabulations.

* `display_stats(const DocStats *stats, const Document *doc)` :

  * Affiche le nom du fichier actif, le nombre de lignes, de mots, de caractères et la longueur de la ligne la plus longue.

  * Formate `stats->last_saved` en date et heure lisibles (`JJ/MM/AAAA HH:MM:SS`) via `localtime` et `strftime`, ou affiche `"Jamais"` si aucune sauvegarde n'a encore été effectuée (`last_saved == 0`).

## 4. Explication détaillée du code — Section 4 (**Wanis Tbouli**)

La **Section 4** implémente l'interface console (**TUI ANSI**), le visionneur de document, la saisie sécurisée et la boucle principale dans `main()` :

* **`EditorState` :** regroupe l'état complet de la session (`doc`, `undo_stack`, `redo_stack`, `index`, `stats`, `index_dirty`, `status_msg`, `status_type`) afin de conserver le dernier message de retour entre les rafraîchissements d'écran et de reconstruire l'ABR uniquement lorsque `index_dirty == 1`.
* **Saisie sécurisée (sans `scanf`) :** `read_line` lit via `fgets`, supprime `\r`/`\n` et vide le tampon `stdin` en cas de dépassement ; `read_int` s'appuie sur `read_line` + `strtol` avec vérification de plage (`INT_MIN`..`INT_MAX`, `ERANGE`) ; `confirm_action` valide les confirmations (`o`/`y`/`n`) avant chargement ou fermeture si le document comporte des modifications non sauvegardées.
* **Visionneuse de document :** `display_document` et `display_range` affichent les lignes avec numérotation alignée à droite en gris (`%4d | `), ou `[Document vide]` lorsque le document est vide.
* **Boucle principale et libération mémoire :** le `switch (choice)` (`0`–`12`) relie toutes les fonctionnalités des sections 1, 2 et 3, puis libère proprement `doc`, `undo_stack`, `redo_stack` et `index.root` avant de quitter.

## 5. Compilation et exécution

Pour compiler le programme avec les options d'avertissement activées et les symboles de débogage :

```bash
gcc -Wall -Wextra -g main.c -o editor
./editor
```

Pour vérifier l'absence de fuites mémoire :

```bash
valgrind --leak-check=full ./editor
```
