#ifndef IDLIST_H
#define IDLIST_H

// Singly linked list of document IDs (insertion order, no duplicates).
// Written once and reused: it is the value stored under every key of the
// keyword index and the category index.
class IdList
{
private:
    struct IdNode
    {
        int documentId;
        IdNode* next;
    };

    IdNode* head;
    IdNode* tail;
    int count;

    // Remembers the last node visited by getAt(), so a loop
    // "for i in 0..size()-1: getAt(i)" costs O(n) in total, not O(n^2).
    mutable IdNode* cursorNode;
    mutable int cursorIndex;

public:
    IdList();
    ~IdList();

    // The list owns its nodes, so copying is not allowed.
    IdList(const IdList&) = delete;
    IdList& operator=(const IdList&) = delete;

    bool insert(int id);            // false if already present
    bool remove(int id);            // false if not present
    bool contains(int id) const;
    int  size() const;
    int  getAt(int index) const;    // 0 .. size()-1 in insertion order; -1 if out of range
    void clear();
};

#endif
