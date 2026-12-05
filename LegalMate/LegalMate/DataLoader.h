#ifndef DATALOADER_H
#define DATALOADER_H

#include <string>
#include "SystemManager.h"

struct LoadResult
{
    bool fileOpened;   // false if the file could not be opened
    int linesRead;     // every line in the file
    int loaded;        // documents added successfully
    int rejected;      // lines that looked like documents but were refused
    int skipped;       // blank lines and # comment lines
};

// File format, one document per line (no | allowed inside a field):
//   id|title|category|description|content|tag1,tag2,tag3
// Lines starting with # are comments. Every document goes through
// SystemManager::addDocumentToSystem, the same function the menu uses.
// A bad line is reported and skipped; it never stops the load.
LoadResult loadDocumentsFromFile(const std::string& filename, SystemManager& system);

#endif
