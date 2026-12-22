#ifndef CONSOLE_INPUT_H
#define CONSOLE_INPUT_H

// Shared console input helpers. Inline permits use from multiple .cpp files.
#include <iostream>
#include <sstream>
#include <string>

// Read a full line so a name can contain spaces.
inline std::string Ask(const std::string &prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    // Trim surrounding spaces without removing spaces inside a passenger name.
    std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

// Return -1 if the line is empty, out of range or contains extra characters.
inline int AskNumber(const std::string &prompt) {
    std::string s = Ask(prompt);
    // Parse the whole line; reject extra text instead of leaving it in cin.
    std::istringstream input(s);
    int value;
    char extra;
    if (!(input >> value) || (input >> extra))
        return -1;
    return value;
}

#endif
