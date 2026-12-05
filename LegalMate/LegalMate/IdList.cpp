#include "IdList.h"

IdList::IdList() : head(nullptr), tail(nullptr), count(0), cursorNode(nullptr), cursorIndex(0)
{
}

IdList::~IdList()
{
    clear();
}

void IdList::clear()
{
    while (head != nullptr)
    {
        IdNode* next = head->next;
        delete head;
        head = next;
    }
    tail = nullptr;
    count = 0;
    cursorNode = nullptr;
    cursorIndex = 0;
}

bool IdList::contains(int id) const
{
    for (const IdNode* node = head; node != nullptr; node = node->next)
    {
        if (node->documentId == id)
        {
            return true;
        }
    }
    return false;
}

bool IdList::insert(int id)
{
    if (contains(id))
    {
        return false;
    }
    IdNode* fresh = new IdNode;
    fresh->documentId = id;
    fresh->next = nullptr;

    if (tail == nullptr)
    {
        head = fresh;
    }
    else
    {
        tail->next = fresh;
    }
    tail = fresh;
    count++;
    return true;
}

bool IdList::remove(int id)
{
    IdNode* previous = nullptr;
    IdNode* current = head;
    while (current != nullptr && current->documentId != id)
    {
        previous = current;
        current = current->next;
    }
    if (current == nullptr)
    {
        return false;
    }

    if (previous == nullptr)
    {
        head = current->next;
    }
    else
    {
        previous->next = current->next;
    }
    if (current == tail)
    {
        tail = previous;
    }

    delete current;
    count--;
    cursorNode = nullptr;      // the cached position may be gone
    cursorIndex = 0;
    return true;
}

int IdList::size() const
{
    return count;
}

int IdList::getAt(int index) const
{
    if (index < 0 || index >= count)
    {
        return -1;
    }

    IdNode* node = head;
    int position = 0;
    if (cursorNode != nullptr && index >= cursorIndex)
    {
        node = cursorNode;     // continue from the last visited node
        position = cursorIndex;
    }
    while (position < index)
    {
        node = node->next;
        position++;
    }
    cursorNode = node;
    cursorIndex = index;
    return node->documentId;
}
