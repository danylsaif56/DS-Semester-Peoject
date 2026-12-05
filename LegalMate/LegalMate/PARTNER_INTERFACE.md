# Interface Farooq's code expects from Daniyal's modules

Farooq's `SystemManager` is the only code that calls these. If your signatures
are different, change them to match this list (or tell Farooq so that only
`SystemManager.cpp` has to change). File names follow the project guide.

Shared rules
- `Constants.h` is shared: `HASH_TABLE_SIZE` and `MIN_SHARED_TAGS` live there. Do not make a second copy.
- Tags, keywords and category names are stored lowercase, trimmed (the functions normalize them).
- Tag lists are NOT owned by the repository. `SystemManager` frees them with `clearList`.

## LinkedList.h  (tags; Document.h only forward-declares `struct TagNode;`)
```cpp
struct TagNode { std::string tag; TagNode* next; TagNode(const std::string& value); };   // must be a struct, fields public

bool insertTag(TagNode*& head, const std::string& tag);   // normalizes, appends; false if empty or duplicate
bool removeTag(TagNode*& head, const std::string& tag);   // false if not found
bool searchTag(const TagNode* head, const std::string& tag);
void clearList(TagNode*& head);                           // deletes every node, head becomes nullptr
void displayTags(const TagNode* head);                    // not used by Farooq's code, but required by the guide
```

## IdList.h  (list of document IDs)
```cpp
class IdList {
public:
    bool insert(int id);            // false if already present
    bool remove(int id);            // false if not present
    bool contains(int id) const;
    int  size() const;
    int  getAt(int index) const;    // 0 .. size()-1, insertion order
};
```

## HashTable.h  (used twice: keyword index and category index)
```cpp
class HashTable {
public:
    HashTable();                    // uses HASH_TABLE_SIZE from Constants.h
    bool insertKeyword(const std::string& keyword, int documentId);   // true if the ID was added
    const IdList* searchKeyword(const std::string& keyword) const;    // nullptr if the keyword is not present
    bool removeDocumentFromKeyword(const std::string& keyword, int documentId);  // deletes the entry when its list becomes empty
    void printStats() const;        // entries, buckets used, longest chain, load factor
    void displayTable() const;
};
```

## Graph.h  (related documents, undirected, weight = number of shared tags)
```cpp
class Graph {
public:
    bool addVertex(int id);                       // false if it already exists
    bool hasVertex(int id) const;
    int  vertexCount() const;
    bool addEdge(int a, int b, int weight);       // false for self-edge, duplicate edge or unknown vertex
    bool removeVertex(int id);                    // also removes every edge that touches it
    int  getRankedNeighbours(int id, int* ids, int* weights, int maxSize) const;
         // fills both arrays, highest weight first, equal weights in the same order every time; returns how many
};
```
(`displayNeighbours`, `bfs`, `dfs`, `removeEdge` are still yours to write and test; the menu does not call them yet.)
