#ifndef TEXTNORMALIZE_H
#define TEXTNORMALIZE_H

#include <string>
#include <cctype>
#include <cstddef>

// Used by Daniyal's modules (LinkedList, HashTable) for tags, keywords and category names.
// Same rule as normalizeTitle() in AVL.h, so both partners normalize text identically:
// "  Property   Rights " -> "property rights"  (lowercase, trimmed, inner spaces collapsed)
inline std::string normalizeKey(const std::string& text)
{
    std::string result;
    bool pendingSpace = false;

    for (std::size_t i = 0; i < text.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (std::isspace(c))
        {
            if (!result.empty())
            {
                pendingSpace = true;
            }
        }
        else
        {
            if (pendingSpace)
            {
                result += ' ';
                pendingSpace = false;
            }
            result += static_cast<char>(std::tolower(c));
        }
    }
    return result;
}

#endif
