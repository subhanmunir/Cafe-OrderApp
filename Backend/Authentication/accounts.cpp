// Reads and updates line-paired account records for customer and staff sign-in.

#include "../Storage/storage.h"
#include <string>

namespace {
const char* const accountsFile = "accounts.txt";
const std::string demoStudentKey = "student 000001";
const std::string staffKey = "staff concordia2";

std::string counterKey(int counter) {
    return "staff counter" + std::to_string(counter);
}

bool hasEmailFormat(const std::string& email) {
    const std::size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || email.find('@', at + 1) != std::string::npos) {
        return false;
    }

    const std::size_t domainDot = email.find('.', at + 1);
    return domainDot != std::string::npos && domainDot > at + 1 &&
           email.back() != '.' && email.find_first_of(" \t\r\n") == std::string::npos;
}

// Prefer saved accounts so password changes override the built-in demo defaults.
bool findAccount(const std::string& accountKey, std::string& password) {
    std::vector<std::string> records;
    if (!readLines(accountsFile, records) || records.size() % 2 != 0) {
        return false;
    }
    for (std::size_t i = 0; i < records.size(); i += 2) {
        if (records[i] == accountKey) {
            password = records[i + 1];
            return true;
        }
    }
    if (accountKey == demoStudentKey) {
        password = "nust123";
        return true;
    }
    if (accountKey == staffKey) {
        password = "C2staff!";
        return true;
    }
    for (int counter = 1; counter <= 4; ++counter) {
        if (accountKey == counterKey(counter)) {
            password = std::string(4, static_cast<char>('0' + counter));
            return true;
        }
    }
    return false;
}

// Replace the matching password or append a new key and password pair.
bool storePassword(const std::string& key, const std::string& password) {
    std::vector<std::string> records;
    if (!readLines(accountsFile, records) || records.size() % 2 != 0) {
        return false;
    }
    for (std::size_t i = 0; i < records.size(); i += 2) {
        if (records[i] == key) {
            records[i + 1] = password;
            return saveLines(accountsFile, records);
        }
    }
    records.push_back(key);
    records.push_back(password);
    return saveLines(accountsFile, records);
}
}
