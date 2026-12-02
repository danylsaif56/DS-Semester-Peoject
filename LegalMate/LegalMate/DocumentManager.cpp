#include "DocumentManager.h"
#include <iostream>

using namespace std;

DocumentManager::DocumentManager()
{
    capacity = INITIAL_CAPACITY;
    documentCount = 0;
    documents = new Document[capacity];
    lastError = "";
}

DocumentManager::~DocumentManager()
{
    // Frees the array and the strings inside it.
    // Tag lists are NOT freed here (they are owned by the LinkedList module).
    delete[] documents;
    documents = nullptr;
}

void DocumentManager::grow()
{
    int newCapacity = capacity * 2;
    Document* bigger = new Document[newCapacity];

    for (int i = 0; i < documentCount; i++)
    {
        bigger[i] = documents[i];      // copies strings and the tags pointer
    }

    delete[] documents;                // safe: Document has no destructor freeing tags
    documents = bigger;
    capacity = newCapacity;
}

int DocumentManager::indexOfId(int id) const
{
    for (int i = 0; i < documentCount; i++)
    {
        if (documents[i].id == id)
        {
            return i;
        }
    }
    return -1;
}

bool DocumentManager::isDuplicateId(int id) const
{
    return indexOfId(id) != -1;
}

bool DocumentManager::addDocument(const Document& doc)
{
    if (doc.id <= 0)
    {
        lastError = "ID must be a positive number";
        return false;
    }
    if (doc.title.empty())
    {
        lastError = "Title must not be empty";
        return false;
    }
    if (doc.category.empty())
    {
        lastError = "Category must not be empty";
        return false;
    }
    if (isDuplicateId(doc.id))
    {
        lastError = "Duplicate ID " + to_string(doc.id);
        return false;
    }

    if (documentCount == capacity)
    {
        grow();
    }

    documents[documentCount] = doc;
    documentCount++;
    lastError = "";
    return true;
}

Document* DocumentManager::findById(int id)
{
    int index = indexOfId(id);
    if (index == -1)
    {
        return nullptr;
    }
    return &documents[index];
}

const Document* DocumentManager::findById(int id) const
{
    int index = indexOfId(id);
    if (index == -1)
    {
        return nullptr;
    }
    return &documents[index];
}

bool DocumentManager::deleteRecord(int id)
{
    int index = indexOfId(id);
    if (index == -1)
    {
        lastError = "ID " + to_string(id) + " not found";
        return false;
    }

    // Shift everything after 'index' one place to the left.
    for (int i = index; i < documentCount - 1; i++)
    {
        documents[i] = documents[i + 1];
    }

    // Reset the now-unused last slot so its strings are released.
    documents[documentCount - 1] = Document();
    documentCount--;
    lastError = "";
    return true;
}

void DocumentManager::displayAll() const
{
    if (documentCount == 0)
    {
        cout << "No documents stored." << endl;
        return;
    }

    for (int i = 0; i < documentCount; i++)
    {
        cout << "ID: " << documents[i].id
             << " | Title: " << documents[i].title
             << " | Category: " << documents[i].category << endl;
        cout << "    " << documents[i].description << endl;
    }
}

int DocumentManager::getCount() const
{
    return documentCount;
}

Document* DocumentManager::getAt(int index)
{
    if (index < 0 || index >= documentCount)
    {
        return nullptr;
    }
    return &documents[index];
}

const string& DocumentManager::getLastError() const
{
    return lastError;
}
