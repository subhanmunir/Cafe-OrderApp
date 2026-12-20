// Handles terminal account lookup, registration, sign-in, and password changes.

#include <cctype>
#include "../Storage/storage.h"
#include <iostream>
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

// Verify the existing password before committing the replacement under the account lock.
void changePassword(const std::string& account) {
    std::string current;
    std::cout << "Current password (blank to cancel): ";
    if (!std::getline(std::cin, current) || current.empty()) {
        return;
    }
    std::string saved;
    if (!findAccount(account, saved) || current != saved) {
        std::cout << "Incorrect current password.\n";
        return;
    }
    std::string replacement;
    std::cout << "New password (blank to cancel): ";
    if (!std::getline(std::cin, replacement) || replacement.empty()) {
        return;
    }
    if (replacement == current || replacement.find_first_not_of(" \t\r\n") == std::string::npos) {
        std::cout << "Choose a different, nonblank password.\n";
        return;
    }
    std::string confirmation;
    std::cout << "Confirm new password: ";
    if (!std::getline(std::cin, confirmation) || confirmation != replacement) {
        std::cout << "Passwords do not match.\n";
        return;
    }
    const StorageLock lock(true);
    if (!lock.acquired() || !findAccount(account, saved) || saved != current ||
        !storePassword(account, replacement)) {
        std::cout << "Could not update your password. Try again.\n";
        return;
    }
    std::cout << "Password updated.\n";
}

bool signInOrRegister(bool isStudent, std::string& signedInAccount) {
    const std::string idLabel = isStudent ? "CMS ID" : "Email";
    const std::string accountPrefix = isStudent ? "student " : "non-student email ";

    while (true) {
        std::cout << "\n1. Log in\n2. Register\n0. Back\nChoose an option: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return false;
        }
        if (choice != "1" && choice != "2") {
            std::cout <<"Please enter 1, 2, or 0.\n";
            continue;
        }

        std::cout << idLabel << (isStudent ? " (at least 6 digits, blank to go back): "
                                         : " (blank to go back): ");
        std::string id;
        if (!std::getline(std::cin, id)) {
            return false;
        }
        if (id.empty()) {
            continue;
        }

        std::string legacyUsernameKey;
        if (isStudent) {
            if (id.size() < 6 || id.find_first_not_of("0123456789") != std::string::npos) {
                std::cout << "CMS ID must contain at least 6 digits and no other characters.\n";
                continue;
            }
        } else {
            if (!hasEmailFormat(id)) {
                std::cout << "Enter an email address like name@example.com.\n";
                continue;
            }
            legacyUsernameKey = "non-student " + id;
            for (char& character : id) {
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            }
        }

        std::cout << "Password: ";
        std::string password;
        if (!std::getline(std::cin, password)) {
            return false;
        }
        if (password.find_first_not_of(" \t\r\n") == std::string::npos) {
            std::cout << "Enter a password.\n";
            continue;
        }

        std::string accountKey = accountPrefix + id;
        const StorageLock lock(true);
        if (!lock.acquired()) {
            std::cout << "Accounts are busy. Please try again.\n";
            continue;
        }
        std::string savedPassword;
        const bool accountExists = findAccount(accountKey, savedPassword);
        std::string legacyPassword;
        // Existing visitor usernames can look like email addresses.
        const bool legacyUsernameExists =
            !legacyUsernameKey.empty() && findAccount(legacyUsernameKey, legacyPassword);

        if (choice == "2") {
            if (accountExists || legacyUsernameExists) {
                std::cout << "That "<< idLabel<< " is already registered.\n";
                continue;
            }
            if (!storePassword(accountKey, password)) {
                std::cout << "Could not save the account.\n";
                continue;
            }
            std::cout << "\nAccount created. You are signed in.\n";
            signedInAccount = accountKey;
            return true;
        }

        const bool matchesAccount = accountExists && savedPassword == password;
        const bool matchesLegacyUsername = legacyUsernameExists && legacyPassword == password;
        if (matchesAccount || matchesLegacyUsername) {
            if (!matchesAccount) {
                accountKey = legacyUsernameKey;
            }
            std::cout << "\nLogin successful.\n";
            signedInAccount = accountKey;
            return true;
        }
        std::cout << "Incorrect " << idLabel << " or password. Try again.\n";
    }
}
