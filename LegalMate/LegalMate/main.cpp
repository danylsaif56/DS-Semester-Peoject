#include <iostream>
#include <string>
#include "SystemManager.h"
#include "DataLoader.h"
#include "Menu.h"

using namespace std;

int main(int argc, char* argv[])
{
    // The data file is looked for in the working directory. In Visual Studio
    // that is the project folder (the one that contains the .vcxproj file).
    string dataFile = "documents.txt";
    if (argc > 1)
    {
        dataFile = argv[1];
    }

    SystemManager system;

    cout << "Loading documents from " << dataFile << " ..." << endl;
    LoadResult result = loadDocumentsFromFile(dataFile, system);
    if (!result.fileOpened)
    {
        cout << "Could not open " << dataFile << ". Starting with an empty library." << endl;
    }
    else
    {
        cout << "Loaded " << result.loaded << " document(s), rejected " << result.rejected
             << " line(s), skipped " << result.skipped << " blank/comment line(s)." << endl;

        string report;
        if (!system.verifyConsistency(report))
        {
            cout << "WARNING: consistency check failed after loading:\n" << report;
        }
    }

    Menu menu(system);
    menu.run();
    return 0;
}
