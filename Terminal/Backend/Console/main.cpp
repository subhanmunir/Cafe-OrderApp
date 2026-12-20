// Runs the terminal app's role selection, account sign-in, and café browsing loop.

#include <iostream>
#include <string>

bool signInOrRegister(bool isStudent, std::string& signedInAccount);
bool browseCafeMenu(const std::string& signedInAccount, bool& logout);

int main() {
    std::cout << "NUST Cafe Order App\n";
    while (true) {
        std::cout << "\n1. Student\n2. Non-student\n0. Exit\n";
        std::cout << "Choose an option: ";

        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return 0;
        }
        if (choice != "1"&& choice != "2") {
            std::cout << "Please enter 1, 2, or 0.\n";
            continue;
        }

        const bool isStudent = choice =="1";
        std::string signedInAccount;
        if (signInOrRegister(isStudent, signedInAccount)) {
            // Return to role selection after explicit sign-out. Exiting the menu ends the program.
            bool logout = false;
            if (!browseCafeMenu(signedInAccount, logout)) {
                return 1;
            }
            if (!logout) {
                return 0;
            }
            std::cout << "Logged out.\n";
        }

        if (!std::cin) {
            return 0;
        }
    }
}
