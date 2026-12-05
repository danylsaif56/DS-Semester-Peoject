#ifndef INPUTUTILS_H
#define INPUTUTILS_H

#include <string>
#include <cctype>
#include <cstddef>

// Removes leading and trailing whitespace (spaces, tabs, \r, \n).
inline std::string trimText(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])))
    {
        start++;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])))
    {
        end--;
    }
    return text.substr(start, end - start);
}

// Converts a WHOLE string to an int. Returns false for "", "12abc", "abc",
// or a number that is too big. Never throws (unlike std::stoi).
inline bool parseInt(const std::string& text, int& value)
{
    std::string s = trimText(text);
    if (s.empty()) return false;

    std::size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+')
    {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= s.size()) return false;

    long long result = 0;
    for (; i < s.size(); i++)
    {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
        result = result * 10 + (s[i] - '0');
        if (result > 1000000000LL) return false;
    }
    value = negative ? -static_cast<int>(result) : static_cast<int>(result);
    return true;
}

#endif
