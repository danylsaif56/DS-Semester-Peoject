#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <string>

// TagNode is defined in Daniyal's LinkedList.h.
// A forward declaration is enough here because Document only stores a pointer.
struct TagNode;

// One record per legal document. The repository (DocumentManager) is the
// single source of truth: title, category and content are stored only here.
struct Document
{
    int id;
    std::string title;
    std::string category;
    std::string description;
    std::string content;
    TagNode* tags;          // head of this document's tag list (may be nullptr)

    Document() : id(0), tags(nullptr) {}
};

// OWNERSHIP RULE: Document has NO destructor. The repository never frees
// 'tags'. The integration layer (delete-document sequence) frees the tag list
// using the LinkedList module BEFORE calling DocumentManager::deleteRecord.
// This avoids double-free when the repository array grows and copies records.

#endif
