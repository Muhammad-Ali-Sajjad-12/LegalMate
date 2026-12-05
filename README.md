# LegalMate – AI-Based Legal Document Explorer

LegalMate is a desktop application that stores legal guidance documents, finds them by keyword, groups them by category and recommends related documents. It was built as a Data Structures lab semester project at FAST-NUCES, Chiniot-Faisalabad Campus.

The core is written in C++ with our own hand-written data structures. The user interface is built with Qt.

## Features

- Keyword search with relevance ranking (tag match +3, title/text match +1)
- View any document by its ID
- Browse documents by category
- List all document titles from A to Z
- Add and delete documents, saved to `documents.csv`
- Related-document recommendations based on shared tags
- Qt desktop UI with light and dark mode
- DSA Visualizer that draws the AVL tree, BST, linked list, hash table and graph

## Data Structures Used

| Structure | Where it is used | Problem it solves |
|---|---|---|
| AVL Tree | Main document store, keyed by document ID | Fast find, add and delete, always balanced |
| Binary Search Tree | Documents ordered by title | A to Z title list |
| Hash Table (chaining, 211 buckets) | Keyword index, keyword to document IDs | Fast keyword search |
| Linked List (template) | Document ID lists, keyword lists, search results, graph edges | Flexible building block for the other structures |
| Category Index | List of categories, each with its own list of IDs | Browse by category |
| Graph (adjacency list) | Documents linked by shared tags | Recommendations using BFS up to 2 levels |

All structures are updated together by the `LegalMate` class, so they never go out of sync when a document is added or deleted.

## Project Structure

```
LegalMate/
├── Project1/          C++ backend + console menu
│   ├── AVLTree.h
│   ├── BST.h
│   ├── HashTable.h
│   ├── LinkedList.h
│   ├── Graph.h
│   ├── Categories.h
│   ├── Search.h
│   ├── TextUtils.h
│   ├── FileManager.h
│   ├── Document.h
│   ├── LegalMate.h    class that connects all structures
│   ├── main.cpp       console menu
│   └── documents.csv  30 legal documents
└── LegalMateQt/       Qt desktop front end (reuses the Project1 headers)
    ├── main.cpp
    ├── MainWindow.h
    ├── DSAVisualizer.h
    ├── GraphCanvas.h
    ├── assets/
    └── CMakeLists.txt
```

## How to Run

### Console version

```bash
cd Project1
g++ -std=c++17 main.cpp -o legalmate
./legalmate
```

Run it from inside `Project1` so it can find `documents.csv`.

### Qt version

Requires Qt 6 (Widgets) and CMake.

```bash
cd LegalMateQt
cmake -S . -B build
cmake --build build
```

The build copies `documents.csv` and the `assets` folder next to the executable.

## Dataset

30 documents in 6 categories (5 each): Property & Tenancy, Contracts, Consumer Rights, Criminal, Employment and Family. The index holds 440 keywords and 122 document links.

## Tools

C++17, Qt 6, CMake, VS Code, Git and GitHub.

## Team

- Muhammad Ali Sajjad
- Muhammad Ahmad Raza

## Future Scope

A web front end (React) and a retrieval-based AI assistant (RAG) were planned but not implemented due to time constraints. The current design can support them later.
