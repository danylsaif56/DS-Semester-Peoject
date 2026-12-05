#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <string>

// Singly linked list of tag strings. Each document owns one list through
// Document::tags (head pointer). SystemManager also reuses it for the
// recent-search history.
struct TagNode
{
    std::string tag;
    TagNode* next;

    TagNode(const std::string& value) : tag(value), next(nullptr) {}
};

// Normalizes the tag (lowercase, trimmed) and appends it at the end.
// Returns false if the tag is empty or already in the list.
bool insertTag(TagNode*& head, const std::string& tag);

// Removes the tag. Returns false if it is not in the list.
bool removeTag(TagNode*& head, const std::string& tag);

// True if the (normalized) tag is in the list.
bool searchTag(const TagNode* head, const std::string& tag);

// Deletes every node; head becomes nullptr.
void clearList(TagNode*& head);

// Prints "property, ownership, land" or "(no tags)".
void displayTags(const TagNode* head);

#endif
