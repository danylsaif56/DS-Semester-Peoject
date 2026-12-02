#ifndef DOCUMENTMANAGER_H
#define DOCUMENTMANAGER_H

#include <string>
#include "Document.h"
#include "Constants.h"

// The central repository: a dynamically grown array of Document records.
// It does NOT know about the BST, AVL, hash tables or graph.
class DocumentManager
{
private:
    Document* documents;
    int documentCount;
    int capacity;
    std::string lastError;

    void grow();                       // doubles the capacity
    int indexOfId(int id) const;       // position in array, or -1

public:
    DocumentManager();
    ~DocumentManager();

    // The repository owns a raw array, so copying it is not allowed.
    DocumentManager(const DocumentManager&) = delete;
    DocumentManager& operator=(const DocumentManager&) = delete;

    bool isDuplicateId(int id) const;

    // Returns true on success. On failure returns false and sets getLastError().
    bool addDocument(const Document& doc);

    // Returns nullptr if the ID does not exist.
    // WARNING: the pointer can become invalid after addDocument/deleteRecord
    // (the array may grow or shift). Use it immediately; do not store it.
    Document* findById(int id);
    const Document* findById(int id) const;

    // Removes the record. Does NOT free doc.tags (see Document.h).
    bool deleteRecord(int id);

    void displayAll() const;

    int getCount() const;
    Document* getAt(int index);        // nullptr if index is out of range
    const std::string& getLastError() const;
};

#endif
