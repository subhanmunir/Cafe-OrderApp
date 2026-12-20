// Converts text to lowercase for case-insensitive matching.

#pragma once

std::string lowerCase(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}
