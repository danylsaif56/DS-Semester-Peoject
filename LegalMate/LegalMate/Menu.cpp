#include "Menu.h"
#include "InputUtils.h"
#include "TreeComparison.h"
#include "WebServer.h"
#include <iostream>

using namespace std;

Menu::Menu(SystemManager& systemManager) : system(systemManager), inputClosed(false)
{
}

// ---------------------------------------------------------------- input helpers

bool Menu::promptLine(const string& prompt, string& answer)
{
    if (inputClosed)
    {
        return false;
    }
    cout << prompt;
    if (!getline(cin, answer))
    {
        inputClosed = true;
        return false;
    }
    return true;
}

// Keeps asking until the user types a whole number. Returns false only if
// the input stream has ended.
bool Menu::promptInt(const string& prompt, int& answer)
{
    string line;
    while (promptLine(prompt, line))
    {
        if (parseInt(line, answer))
        {
            return true;
        }
        cout << "Invalid input. Please enter a whole number." << endl;
    }
    return false;
}

// ---------------------------------------------------------------- printing helpers

void Menu::showMenu() const
{
    cout << "\n========== LEGALMATE ==========" << endl;
    cout << "1. Add New Document" << endl;
    cout << "2. Delete Document" << endl;
    cout << "3. View All Documents" << endl;
    cout << "4. Search by Keyword" << endl;
    cout << "5. Search by Document ID" << endl;
    cout << "6. Search by Title" << endl;
    cout << "7. Browse Categories" << endl;
    cout << "8. View Document Details" << endl;
    cout << "9. View Related Documents" << endl;
    cout << "10. View Search History" << endl;
    cout << "11. Compare BST and AVL Heights" << endl;
    cout << "12. Hash Table Statistics" << endl;
    cout << "13. Check Consistency (debug)" << endl;
    cout << "14. Open Web Interface (browser)" << endl;
    cout << "0. Exit" << endl;
}

void Menu::printSummary(const Document& doc) const
{
    cout << "ID: " << doc.id << " | " << doc.title << " | " << doc.category << endl;
    cout << "    " << doc.description << endl;
}

void Menu::printDetails(const Document& doc) const
{
    cout << "\n---------- Document " << doc.id << " ----------" << endl;
    cout << "Title:       " << doc.title << endl;
    cout << "Category:    " << doc.category << endl;
    cout << "Description: " << doc.description << endl;
    cout << "Content:     " << doc.content << endl;
    cout << "Tags:        ";
    for (const TagNode* tag = doc.tags; tag != nullptr; tag = tag->next)
    {
        cout << tag->tag << (tag->next != nullptr ? ", " : "");
    }
    cout << endl;
}

void Menu::showResults(const int* ids, int count)
{
    for (int i = 0; i < count; i++)
    {
        const Document* doc = system.getDocument(ids[i]);
        if (doc != nullptr)
        {
            printSummary(*doc);
        }
    }
}

// After a list of results, lets the user open one of them.
void Menu::offerDetails(const int* ids, int count)
{
    if (count == 0)
    {
        return;
    }
    int chosen = 0;
    if (!promptInt("Enter an ID from the list to see full details (0 to skip): ", chosen) || chosen == 0)
    {
        return;
    }
    bool inList = false;
    for (int i = 0; i < count; i++)
    {
        if (ids[i] == chosen)
        {
            inList = true;
        }
    }
    const Document* doc = inList ? system.getDocument(chosen) : nullptr;
    if (doc == nullptr)
    {
        cout << "That ID is not in the list." << endl;
        return;
    }
    printDetails(*doc);
}

// Runs the consistency check after a change and only speaks up on trouble.
void Menu::checkConsistencyQuietly()
{
    string report;
    if (!system.verifyConsistency(report))
    {
        cout << "WARNING: the consistency check found problems:\n" << report;
    }
}

// ---------------------------------------------------------------- menu actions

void Menu::addDocument()
{
    int id = 0;
    string title, category, description, content, tags;

    if (!promptInt("Document ID (positive number): ", id)) return;
    if (!promptLine("Title: ", title)) return;
    if (!promptLine("Category: ", category)) return;
    if (!promptLine("Short description: ", description)) return;
    if (!promptLine("Content: ", content)) return;
    if (!promptLine("Tags (comma separated, e.g. property, land): ", tags)) return;

    if (system.addDocumentToSystem(id, title, category, description, content, tags))
    {
        cout << "Document " << id << " added. Total documents: " << system.getDocumentCount() << endl;
        checkConsistencyQuietly();
    }
    else
    {
        cout << "Could not add the document: " << system.getLastError() << endl;
    }
}

void Menu::deleteDocument()
{
    int id = 0;
    if (!promptInt("ID of the document to delete: ", id)) return;

    const Document* doc = system.getDocument(id);
    if (doc == nullptr)
    {
        cout << "No document with ID " << id << " exists." << endl;
        return;
    }
    printSummary(*doc);

    string answer;
    if (!promptLine("Delete this document? (y/n): ", answer)) return;
    answer = trimText(answer);
    if (answer != "y" && answer != "Y")
    {
        cout << "Deletion cancelled." << endl;
        return;
    }

    if (system.deleteDocumentFromSystem(id))
    {
        cout << "Document " << id << " deleted from every index. Total documents: "
             << system.getDocumentCount() << endl;
        checkConsistencyQuietly();
    }
    else
    {
        cout << "Could not delete: " << system.getLastError() << endl;
    }
}

void Menu::searchByKeyword()
{
    string keyword;
    if (!promptLine("Keyword: ", keyword)) return;
    if (trimText(keyword).empty())
    {
        cout << "Please type a keyword." << endl;
        return;
    }

    system.recordSearch(keyword);

    int ids[MAX_RESULTS];
    int count = system.searchKeyword(keyword, ids, MAX_RESULTS);
    if (count == 0)
    {
        cout << "No documents found." << endl;
        return;
    }
    cout << count << " document(s) found:" << endl;
    showResults(ids, count);
    offerDetails(ids, count);
}

void Menu::searchById()
{
    int id = 0;
    if (!promptInt("Document ID: ", id)) return;

    const Document* doc = system.findDocumentById(id);   // BST lookup
    if (doc == nullptr)
    {
        cout << "No document with ID " << id << " was found." << endl;
        return;
    }
    printDetails(*doc);
}

void Menu::searchByTitle()
{
    string title;
    if (!promptLine("Title (not case sensitive): ", title)) return;
    if (trimText(title).empty())
    {
        cout << "Please type a title." << endl;
        return;
    }

    const Document* doc = system.findDocumentByTitle(title);   // AVL lookup
    if (doc == nullptr)
    {
        cout << "No document with that title was found." << endl;
        return;
    }
    printDetails(*doc);
}

void Menu::browseCategories()
{
    string names[200];
    int categoryCount = system.getCategories(names, 200);
    if (categoryCount == 0)
    {
        cout << "There are no categories yet." << endl;
        return;
    }

    cout << "Categories:" << endl;
    for (int i = 0; i < categoryCount; i++)
    {
        int ids[MAX_RESULTS];
        int n = system.getCategoryDocuments(names[i], ids, MAX_RESULTS);
        cout << "  " << (i + 1) << ". " << names[i] << " (" << n << ")" << endl;
    }

    int choice = 0;
    if (!promptInt("Choose a category number (0 to cancel): ", choice) || choice == 0) return;
    if (choice < 1 || choice > categoryCount)
    {
        cout << "Invalid category number." << endl;
        return;
    }

    int ids[MAX_RESULTS];
    int count = system.getCategoryDocuments(names[choice - 1], ids, MAX_RESULTS);
    if (count == 0)
    {
        cout << "No documents found in that category." << endl;
        return;
    }
    showResults(ids, count);
    offerDetails(ids, count);
}

void Menu::viewDetails()
{
    int id = 0;
    if (!promptInt("Document ID: ", id)) return;

    const Document* doc = system.getDocument(id);
    if (doc == nullptr)
    {
        cout << "No document with ID " << id << " exists." << endl;
        return;
    }
    printDetails(*doc);
}

void Menu::viewRelated()
{
    int id = 0;
    if (!promptInt("Document ID: ", id)) return;

    const Document* doc = system.getDocument(id);
    if (doc == nullptr)
    {
        cout << "No document with ID " << id << " exists." << endl;
        return;
    }

    int ids[MAX_RESULTS];
    int weights[MAX_RESULTS];
    int count = system.getRelated(id, ids, weights, MAX_RESULTS);
    if (count == 0)
    {
        cout << "No related documents are currently available." << endl;
        return;
    }

    cout << "Documents related to " << id << " (" << doc->title << "):" << endl;
    for (int i = 0; i < count; i++)
    {
        const Document* related = system.getDocument(ids[i]);
        if (related != nullptr)
        {
            cout << "  " << (i + 1) << ". [" << related->id << "] " << related->title
                 << " - shares " << weights[i] << " tags: "
                 << system.sharedTagsText(id, related->id) << endl;
        }
    }
}

void Menu::compareTrees()
{
    int n = system.getDocumentCount();
    if (n < 8)
    {
        n = 30;     // too few documents for a clear picture, so use a fixed size
    }
    printTreeComparison(n);
}

void Menu::checkConsistency()
{
    string report;
    if (system.verifyConsistency(report))
    {
        cout << "Consistency check passed: every index agrees with the repository ("
             << system.getDocumentCount() << " documents)." << endl;
    }
    else
    {
        cout << "Consistency check FAILED:\n" << report;
    }
}

void Menu::openWebInterface()
{
    cout << "\nStarting the web interface ..." << endl;
    runWebServer(system, 8080, "index.html", true);
    cout << "Web interface stopped. Back to the menu." << endl;
}

// ---------------------------------------------------------------- main loop

void Menu::run()
{
    bool running = true;
    while (running && !inputClosed)
    {
        showMenu();

        int choice = 0;
        if (!promptInt("Enter your choice: ", choice))
        {
            break;      // input ended
        }

        switch (choice)
        {
            case 1:  addDocument();                     break;
            case 2:  deleteDocument();                  break;
            case 3:  system.displayAllDocuments();      break;
            case 4:  searchByKeyword();                 break;
            case 5:  searchById();                      break;
            case 6:  searchByTitle();                   break;
            case 7:  browseCategories();                break;
            case 8:  viewDetails();                     break;
            case 9:  viewRelated();                     break;
            case 10: system.printSearchHistory();       break;
            case 11: compareTrees();                    break;
            case 12: system.printHashStatistics();      break;
            case 13: checkConsistency();                break;
            case 14: openWebInterface();                break;
            case 0:  running = false;                   break;
            default: cout << "Invalid option. Please choose a number from 0 to 14." << endl;
        }
    }

    cout << "\nGoodbye." << endl;
}
