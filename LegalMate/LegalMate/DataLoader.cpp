#include "DataLoader.h"
#include "InputUtils.h"
#include <fstream>
#include <iostream>

using namespace std;

static const int FIELD_COUNT = 6;

// Splits 'line' at every '|'. Stores the first maxFields pieces in fields[]
// and returns the TOTAL number of pieces (so extra fields can be detected).
static int splitFields(const string& line, string fields[], int maxFields)
{
    int total = 0;
    string current;
    for (size_t i = 0; i <= line.size(); i++)
    {
        if (i == line.size() || line[i] == '|')
        {
            if (total < maxFields)
            {
                fields[total] = current;
            }
            total++;
            current = "";
        }
        else
        {
            current += line[i];
        }
    }
    return total;
}

LoadResult loadDocumentsFromFile(const string& filename, SystemManager& system)
{
    LoadResult result;
    result.fileOpened = false;
    result.linesRead = 0;
    result.loaded = 0;
    result.rejected = 0;
    result.skipped = 0;

    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        return result;
    }
    result.fileOpened = true;

    string line;
    while (getline(file, line))
    {
        result.linesRead++;

        // A file saved by Notepad may start with an invisible UTF-8 marker.
        if (result.linesRead == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF)
        {
            line = line.substr(3);
        }

        line = trimText(line);   // also removes the \r of Windows line endings

        if (line.empty() || line[0] == '#')
        {
            result.skipped++;
            continue;
        }

        string fields[FIELD_COUNT];
        int found = splitFields(line, fields, FIELD_COUNT);
        if (found != FIELD_COUNT)
        {
            cout << "  Line " << result.linesRead << " rejected: expected " << FIELD_COUNT
                 << " fields but found " << found << endl;
            result.rejected++;
            continue;
        }

        int id = 0;
        if (!parseInt(fields[0], id))
        {
            cout << "  Line " << result.linesRead << " rejected: '" << trimText(fields[0])
                 << "' is not a valid ID" << endl;
            result.rejected++;
            continue;
        }

        if (system.addDocumentToSystem(id, fields[1], fields[2], fields[3], fields[4], fields[5]))
        {
            result.loaded++;
        }
        else
        {
            cout << "  Line " << result.linesRead << " rejected: " << system.getLastError() << endl;
            result.rejected++;
        }
    }

    return result;
}
