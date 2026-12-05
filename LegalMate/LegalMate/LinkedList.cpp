#include "LinkedList.h"
#include "TextNormalize.h"
#include <iostream>

using namespace std;

bool insertTag(TagNode*& head, const string& tag)
{
    string value = normalizeKey(tag);
    if (value.empty())
    {
        return false;
    }

    // Walk to the end, checking for a duplicate on the way.
    TagNode* last = nullptr;
    for (TagNode* node = head; node != nullptr; node = node->next)
    {
        if (node->tag == value)
        {
            return false;
        }
        last = node;
    }

    TagNode* fresh = new TagNode(value);
    if (last == nullptr)
    {
        head = fresh;          // list was empty
    }
    else
    {
        last->next = fresh;
    }
    return true;
}

bool removeTag(TagNode*& head, const string& tag)
{
    string value = normalizeKey(tag);

    TagNode* previous = nullptr;
    TagNode* current = head;
    while (current != nullptr && current->tag != value)
    {
        previous = current;
        current = current->next;
    }
    if (current == nullptr)
    {
        return false;          // not found
    }

    if (previous == nullptr)
    {
        head = current->next;  // removing the head
    }
    else
    {
        previous->next = current->next;
    }
    delete current;
    return true;
}

bool searchTag(const TagNode* head, const string& tag)
{
    string value = normalizeKey(tag);
    for (const TagNode* node = head; node != nullptr; node = node->next)
    {
        if (node->tag == value)
        {
            return true;
        }
    }
    return false;
}

void clearList(TagNode*& head)
{
    while (head != nullptr)
    {
        TagNode* next = head->next;
        delete head;
        head = next;
    }
}

void displayTags(const TagNode* head)
{
    if (head == nullptr)
    {
        cout << "(no tags)" << endl;
        return;
    }
    for (const TagNode* node = head; node != nullptr; node = node->next)
    {
        cout << node->tag;
        if (node->next != nullptr)
        {
            cout << ", ";
        }
    }
    cout << endl;
}
