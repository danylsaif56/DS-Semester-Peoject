#ifndef MENU_H
#define MENU_H

#include <string>
#include "SystemManager.h"

// Console user interface. It only asks questions and prints answers; every
// real operation is delegated to SystemManager.
class Menu
{
private:
    SystemManager& system;
    bool inputClosed;      // true when the input stream ended (Ctrl+Z / end of file)

    bool promptLine(const std::string& prompt, std::string& answer);
    bool promptInt(const std::string& prompt, int& answer);

    void showMenu() const;
    void printSummary(const Document& doc) const;
    void printDetails(const Document& doc) const;
    void showResults(const int* ids, int count);
    void offerDetails(const int* ids, int count);
    void checkConsistencyQuietly();

    void addDocument();
    void deleteDocument();
    void searchByKeyword();
    void searchById();
    void searchByTitle();
    void browseCategories();
    void viewDetails();
    void viewRelated();
    void compareTrees();
    void checkConsistency();
    void openWebInterface();

public:
    explicit Menu(SystemManager& systemManager);
    void run();
};

#endif
