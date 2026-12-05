#include "SystemManager.h"
#include "InputUtils.h"
#include <iostream>

using namespace std;

SystemManager::SystemManager()
{
    searchHistory = nullptr;
    historyCount = 0;
    lastError = "";
}

SystemManager::~SystemManager()
{
    // The repository never frees tag lists, so free them here.
    for (int i = 0; i < repository.getCount(); i++)
    {
        Document* doc = repository.getAt(i);
        clearList(doc->tags);
    }
    clearList(searchHistory);
    // Members (repository, trees, hash tables, graph) clean themselves up.
}

// ---------------------------------------------------------------- helpers

int SystemManager::countSharedTags(const TagNode* a, const TagNode* b)
{
    int shared = 0;
    for (const TagNode* node = a; node != nullptr; node = node->next)
    {
        if (searchTag(b, node->tag))
        {
            shared++;
        }
    }
    return shared;
}

int SystemManager::copyIds(const IdList* list, int* results, int maxResults)
{
    if (list == nullptr)
    {
        return 0;
    }
    int n = list->size();
    if (n > maxResults)
    {
        n = maxResults;
    }
    for (int i = 0; i < n; i++)
    {
        results[i] = list->getAt(i);
    }
    return n;
}

// Removes a document from EVERY structure, in a safe order, ignoring
// entries that are not there. Used by delete and to undo a failed add.
bool SystemManager::purgeDocument(int id)
{
    Document* doc = repository.findById(id);
    if (doc == nullptr)
    {
        return false;
    }

    // 1) Read what the cleanup needs BEFORE the record is removed.
    string normTitle = normalizeTitle(doc->title);
    string normCategory = normalizeTitle(doc->category);

    // 2) Remove the ID from the indexes.
    idIndex.remove(id);

    int storedId = 0;
    if (titleIndex.search(normTitle, storedId) && storedId == id)
    {
        titleIndex.remove(normTitle);
    }

    for (const TagNode* tag = doc->tags; tag != nullptr; tag = tag->next)
    {
        keywordIndex.removeDocumentFromKeyword(tag->tag, id);
    }
    categoryIndex.removeDocumentFromKeyword(normCategory, id);

    // 3) Graph: removes the vertex and every edge that touches it.
    graph.removeVertex(id);

    // 4) Free the tag list, then remove the record itself (last).
    clearList(doc->tags);
    repository.deleteRecord(id);
    return true;
}

// ---------------------------------------------------------------- add / delete

bool SystemManager::addDocumentToSystem(int id, const string& titleIn, const string& categoryIn,
                                        const string& descriptionIn, const string& contentIn,
                                        const string& tagsCsv)
{
    string title = trimText(titleIn);
    string category = trimText(categoryIn);
    string description = trimText(descriptionIn);
    string content = trimText(contentIn);

    // ---- 1. Validate everything BEFORE changing anything ----
    if (id <= 0)
    {
        lastError = "ID must be a positive number";
        return false;
    }
    if (title.empty())
    {
        lastError = "Title must not be empty";
        return false;
    }
    if (category.empty())
    {
        lastError = "Category must not be empty";
        return false;
    }
    if (description.empty())
    {
        lastError = "Description must not be empty";
        return false;
    }
    if (content.empty())
    {
        lastError = "Content must not be empty";
        return false;
    }
    if (repository.isDuplicateId(id))
    {
        lastError = "Duplicate ID " + to_string(id);
        return false;
    }

    string normTitle = normalizeTitle(title);
    string normCategory = normalizeTitle(category);
    if (titleIndex.contains(normTitle))
    {
        lastError = "A document with this title already exists";
        return false;
    }

    // ---- 2. Build the tag list (normalized, duplicates removed) ----
    TagNode* tags = nullptr;
    int tagCount = 0;
    string current;
    for (size_t i = 0; i <= tagsCsv.size(); i++)
    {
        if (i == tagsCsv.size() || tagsCsv[i] == ',')
        {
            string tag = normalizeTitle(current);
            if (!tag.empty() && insertTag(tags, tag))
            {
                tagCount++;
            }
            current = "";
        }
        else
        {
            current += tagsCsv[i];
        }
    }
    if (tagCount == 0)
    {
        clearList(tags);
        lastError = "At least one tag is required";
        return false;
    }

    // ---- 3. Store the record ----
    Document doc;
    doc.id = id;
    doc.title = title;
    doc.category = category;
    doc.description = description;
    doc.content = content;
    doc.tags = tags;
    if (!repository.addDocument(doc))
    {
        lastError = repository.getLastError();
        clearList(tags);
        return false;
    }

    // ---- 4. Update every index ----
    bool ok = idIndex.insert(id);
    ok = ok && titleIndex.insert(normTitle, id);
    for (const TagNode* tag = tags; ok && tag != nullptr; tag = tag->next)
    {
        ok = keywordIndex.insertKeyword(tag->tag, id);
    }
    ok = ok && categoryIndex.insertKeyword(normCategory, id);
    ok = ok && graph.addVertex(id);

    // ---- 5. Connect to related documents ----
    for (int i = 0; ok && i < repository.getCount(); i++)
    {
        Document* other = repository.getAt(i);
        if (other->id == id)
        {
            continue;
        }
        int shared = countSharedTags(tags, other->tags);
        if (shared >= MIN_SHARED_TAGS)
        {
            ok = graph.addEdge(id, other->id, shared);
        }
    }

    // ---- 6. If anything failed, undo everything ----
    if (!ok)
    {
        purgeDocument(id);
        lastError = "Internal error while indexing the document; all changes were undone";
        return false;
    }

    lastError = "";
    return true;
}

bool SystemManager::deleteDocumentFromSystem(int id)
{
    if (!repository.isDuplicateId(id))
    {
        lastError = "ID " + to_string(id) + " not found";
        return false;
    }
    purgeDocument(id);
    lastError = "";
    return true;
}

// ---------------------------------------------------------------- lookups

const Document* SystemManager::getDocument(int id) const
{
    return repository.findById(id);
}

const Document* SystemManager::findDocumentById(int id) const
{
    if (!idIndex.search(id))          // BST first
    {
        return nullptr;
    }
    return repository.findById(id);   // then the real record
}

const Document* SystemManager::findDocumentByTitle(const string& title) const
{
    int id = 0;
    if (!titleIndex.search(normalizeTitle(title), id))   // AVL tree first
    {
        return nullptr;
    }
    return repository.findById(id);
}

int SystemManager::searchKeyword(const string& keyword, int* results, int maxResults) const
{
    string key = normalizeTitle(keyword);
    if (key.empty())
    {
        return 0;
    }
    return copyIds(keywordIndex.searchKeyword(key), results, maxResults);
}

int SystemManager::getCategoryDocuments(const string& category, int* results, int maxResults) const
{
    string key = normalizeTitle(category);
    if (key.empty())
    {
        return 0;
    }
    return copyIds(categoryIndex.searchKeyword(key), results, maxResults);
}

int SystemManager::getCategories(string* names, int maxNames)
{
    int count = 0;
    for (int i = 0; i < repository.getCount() && count < maxNames; i++)
    {
        Document* doc = repository.getAt(i);
        string norm = normalizeTitle(doc->category);

        bool seen = false;
        for (int j = 0; j < count; j++)
        {
            if (normalizeTitle(names[j]) == norm)
            {
                seen = true;
                break;
            }
        }
        if (!seen)
        {
            names[count] = doc->category;
            count++;
        }
    }
    return count;
}

int SystemManager::getRelated(int id, int* ids, int* weights, int maxResults) const
{
    if (!graph.hasVertex(id))
    {
        return 0;
    }
    return graph.getRankedNeighbours(id, ids, weights, maxResults);
}

string SystemManager::sharedTagsText(int idA, int idB) const
{
    const Document* a = repository.findById(idA);
    const Document* b = repository.findById(idB);
    if (a == nullptr || b == nullptr)
    {
        return "";
    }

    string text;
    for (const TagNode* node = a->tags; node != nullptr; node = node->next)
    {
        if (searchTag(b->tags, node->tag))
        {
            if (!text.empty())
            {
                text += ", ";
            }
            text += node->tag;
        }
    }
    return text;
}

// ---------------------------------------------------------------- search history

void SystemManager::recordSearch(const string& term)
{
    string norm = normalizeTitle(term);
    if (norm.empty())
    {
        return;
    }
    if (insertTag(searchHistory, norm))     // duplicates are ignored by the list
    {
        historyCount++;
        if (historyCount > MAX_HISTORY)     // forget the oldest search
        {
            string oldest = searchHistory->tag;
            removeTag(searchHistory, oldest);
            historyCount--;
        }
    }
}

void SystemManager::printSearchHistory() const
{
    if (searchHistory == nullptr)
    {
        cout << "No searches yet." << endl;
        return;
    }
    cout << "Recent keyword searches (oldest first):" << endl;
    int number = 1;
    for (const TagNode* node = searchHistory; node != nullptr; node = node->next)
    {
        cout << "  " << number << ". " << node->tag << endl;
        number++;
    }
}

int SystemManager::getHistoryCount() const
{
    return historyCount;
}

// ---------------------------------------------------------------- display / info

const Document* SystemManager::getDocumentAt(int index)
{
    return repository.getAt(index);
}

int SystemManager::getSearchHistory(string* out, int maxItems) const
{
    int count = 0;
    for (const TagNode* node = searchHistory; node != nullptr && count < maxItems; node = node->next)
    {
        out[count] = node->tag;
        count++;
    }
    return count;
}

static HashStats makeStats(const HashTable& table)
{
    HashStats stats;
    stats.entries = table.getEntryCount();
    stats.bucketsUsed = table.getBucketsUsed();
    stats.bucketCount = HASH_TABLE_SIZE;
    stats.longestChain = table.getLongestChain();
    stats.loadFactor = table.getLoadFactor();
    return stats;
}

HashStats SystemManager::getKeywordStats() const
{
    return makeStats(keywordIndex);
}

HashStats SystemManager::getCategoryStats() const
{
    return makeStats(categoryIndex);
}

int SystemManager::getEdgeCount() const
{
    return graph.edgeCount();
}

int SystemManager::getIdIndexHeight() const
{
    return idIndex.height();
}

int SystemManager::getTitleIndexHeight() const
{
    return titleIndex.height();
}

void SystemManager::displayAllDocuments() const
{
    repository.displayAll();
}

void SystemManager::printHashStatistics() const
{
    cout << "--- Keyword index ---" << endl;
    keywordIndex.printStats();
    cout << "--- Category index ---" << endl;
    categoryIndex.printStats();
}

int SystemManager::getDocumentCount() const
{
    return repository.getCount();
}

const string& SystemManager::getLastError() const
{
    return lastError;
}

// ---------------------------------------------------------------- consistency check

static void addProblem(string& report, int& problems, const string& message)
{
    problems++;
    if (problems <= 20)
    {
        report += "  - " + message + "\n";
    }
}

bool SystemManager::verifyConsistency(string& report)
{
    report = "";
    int problems = 0;
    int total = repository.getCount();

    int* neighbourIds = new int[total + 1];
    int* neighbourWeights = new int[total + 1];

    // ---- Direction 1: everything in the repository must be indexed ----
    for (int i = 0; i < total; i++)
    {
        const Document* doc = repository.getAt(i);
        string label = "Document " + to_string(doc->id);

        if (!idIndex.search(doc->id))
        {
            addProblem(report, problems, label + " missing from the BST");
        }

        int titleId = 0;
        if (!titleIndex.search(normalizeTitle(doc->title), titleId) || titleId != doc->id)
        {
            addProblem(report, problems, label + " missing from (or wrong in) the AVL tree");
        }

        if (doc->tags == nullptr)
        {
            addProblem(report, problems, label + " has no tags");
        }
        for (const TagNode* tag = doc->tags; tag != nullptr; tag = tag->next)
        {
            const IdList* list = keywordIndex.searchKeyword(tag->tag);
            if (list == nullptr || !list->contains(doc->id))
            {
                addProblem(report, problems, label + " missing under keyword '" + tag->tag + "'");
            }
        }

        const IdList* categoryList = categoryIndex.searchKeyword(normalizeTitle(doc->category));
        if (categoryList == nullptr || !categoryList->contains(doc->id))
        {
            addProblem(report, problems, label + " missing from the category index");
        }

        if (!graph.hasVertex(doc->id))
        {
            addProblem(report, problems, label + " has no graph vertex");
        }
        else
        {
            int n = graph.getRankedNeighbours(doc->id, neighbourIds, neighbourWeights, total);

            for (int j = 0; j < n; j++)
            {
                if (repository.findById(neighbourIds[j]) == nullptr)
                {
                    addProblem(report, problems, label + " has a graph edge to missing document "
                                                 + to_string(neighbourIds[j]));
                }
            }

            // The edges must be exactly the pairs that share enough tags.
            for (int k = 0; k < total; k++)
            {
                const Document* other = repository.getAt(k);
                if (other->id == doc->id)
                {
                    continue;
                }
                int shared = countSharedTags(doc->tags, other->tags);
                int foundWeight = 0;
                for (int j = 0; j < n; j++)
                {
                    if (neighbourIds[j] == other->id)
                    {
                        foundWeight = neighbourWeights[j];
                    }
                }
                bool shouldHaveEdge = (shared >= MIN_SHARED_TAGS);
                if (shouldHaveEdge && foundWeight != shared)
                {
                    addProblem(report, problems, "Edge " + to_string(doc->id) + "-" + to_string(other->id)
                                                 + " should have weight " + to_string(shared));
                }
                if (!shouldHaveEdge && foundWeight != 0)
                {
                    addProblem(report, problems, "Edge " + to_string(doc->id) + "-" + to_string(other->id)
                                                 + " should not exist");
                }
            }
        }
    }

    // ---- Direction 2: nothing in an index may point to a missing document ----
    if (idIndex.size() != total)
    {
        addProblem(report, problems, "BST holds " + to_string(idIndex.size()) + " IDs but the repository has "
                                     + to_string(total));
    }
    if (titleIndex.size() != total)
    {
        addProblem(report, problems, "AVL tree holds " + to_string(titleIndex.size())
                                     + " titles but the repository has " + to_string(total));
    }
    if (graph.vertexCount() != total)
    {
        addProblem(report, problems, "Graph has " + to_string(graph.vertexCount())
                                     + " vertices but the repository has " + to_string(total));
    }
    if (!titleIndex.isValid())
    {
        addProblem(report, problems, "AVL tree structure is invalid");
    }

    int* ids = new int[total + 1];
    int n = idIndex.fillInorder(ids, total);
    for (int i = 0; i < n; i++)
    {
        if (repository.findById(ids[i]) == nullptr)
        {
            addProblem(report, problems, "BST contains missing ID " + to_string(ids[i]));
        }
    }
    n = titleIndex.fillInorderIds(ids, total);
    for (int i = 0; i < n; i++)
    {
        if (repository.findById(ids[i]) == nullptr)
        {
            addProblem(report, problems, "AVL tree contains missing ID " + to_string(ids[i]));
        }
    }
    delete[] ids;

    for (int i = 0; i < total; i++)
    {
        const Document* doc = repository.getAt(i);

        for (const TagNode* tag = doc->tags; tag != nullptr; tag = tag->next)
        {
            const IdList* list = keywordIndex.searchKeyword(tag->tag);
            for (int k = 0; list != nullptr && k < list->size(); k++)
            {
                const Document* other = repository.findById(list->getAt(k));
                if (other == nullptr)
                {
                    addProblem(report, problems, "Keyword '" + tag->tag + "' points to missing ID "
                                                 + to_string(list->getAt(k)));
                }
                else if (!searchTag(other->tags, tag->tag))
                {
                    addProblem(report, problems, "Keyword '" + tag->tag + "' points to document "
                                                 + to_string(other->id) + " which does not have that tag");
                }
            }
        }

        string normCategory = normalizeTitle(doc->category);
        const IdList* categoryList = categoryIndex.searchKeyword(normCategory);
        for (int k = 0; categoryList != nullptr && k < categoryList->size(); k++)
        {
            const Document* other = repository.findById(categoryList->getAt(k));
            if (other == nullptr)
            {
                addProblem(report, problems, "Category '" + normCategory + "' points to missing ID "
                                             + to_string(categoryList->getAt(k)));
            }
            else if (normalizeTitle(other->category) != normCategory)
            {
                addProblem(report, problems, "Category '" + normCategory + "' points to document "
                                             + to_string(other->id) + " from another category");
            }
        }
    }

    delete[] neighbourIds;
    delete[] neighbourWeights;

    if (problems > 20)
    {
        report += "  ... and " + to_string(problems - 20) + " more\n";
    }
    return problems == 0;
}
