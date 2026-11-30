# Mini Console Text Editor (C)

A console-based mini text editor written in standard C with zero external libraries and a single-file architecture (`main.c`).

## Project Structure

```text
.
├── main.c           # Single source file containing all 5 sections
├── data/
│   └── sample.txt   # Multi-paragraph sample text file for testing
└── README.md        # Project overview and team split
```

## 4-Person Section Split (`main.c`)

- **Top of File — Data Structures & Prototypes:** `#include`s, constants, `struct`/`enum` definitions, and all function prototypes.
- **Section 1 — Core Engine (Person 1):** Doubly Linked List for document lines (`insert`, `modify`, `delete`, `display`, `free`) and two Stacks for Undo/Redo using the Command Pattern (storing actions, not full snapshots).
- **Section 2 — ABR Search & Replace (Person 2):** Binary Search Tree (ABR) for word indexing, word search, alphabetical frequency display, and Find & Replace.
- **Section 3 — File I/O & Stats (Person 3):** Save/load `.txt` files with error checking and document statistics (line/word/char counts, timestamps).
- **Section 4 — Console UI & Main (Person 4):** Safe input helpers (`fgets` + `strtol`, no `scanf`), ANSI color formatting, interactive menu loop, and `main()`.

## Compile & Run

```bash
gcc -Wall -Wextra main.c -o editor && ./editor
```
