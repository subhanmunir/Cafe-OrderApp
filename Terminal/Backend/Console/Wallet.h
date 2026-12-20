// Provides demo wallet recharges and displays the balance and transaction history in the terminal.

#pragma once

void rechargeWallet(const std::string& account) {
    std::cout << "Demo funds to add in PKR (0 to cancel): ";
    std::string input;
    if (!std::getline(std::cin, input) || input.empty() || input == "0") {
        return;
    }
    int amount;
    if (!parsePositiveInteger(input, amount)) {
        std::cout << "Enter a positive whole number.\n";
        return;
    }
    std::ostringstream prompt;
    prompt << "Add PKR " << amount << " in demo funds?";
    if (!confirm(prompt.str())) {
        return;
    }

    const StorageLock lock;
    long long balance;
    std::vector<std::string> lines;
    // | !readWalletBalance(account, balance) |||Check the balance and record the credit under the same lock used by checkout.
    if (!lock.acquired() || !readWalletBalance(account, balance) ||
        amount > std::numeric_limits<long long>::max() - balance || !readLines(rechargeFile, lines)) {
        std::cout << "Could not access the demo wallet. Try again.\n";
        return;
    }
    std::ostringstream row;
    row << currentMilliseconds() << '\t' << amount << '\t' << account;
    lines.push_back(row.str());
    if (!saveLines(rechargeFile, lines)) {
        std::cout << "Recharge failed.\n";
        return;
    }
    std::cout << "Demo wallet balance: PKR " << balance + amount << '\n';
}

void showWallet(const std::string& account) {
    while (std::cin) {
        long long balance;
        std::vector<Transaction> history;
        if (!readWalletBalance(account, balance, &history)) {
            std::cout << "Could not read the demo wallet.\n";
            return;
        }
        std::cout << "\nDemo wallet balance: PKR " << balance
                  << "\n1. Add demo funds\n2. Transaction history\n0. Back to menu\nChoose an option: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return;
        }
        if (choice == "1") {
            rechargeWallet(account);
        } else if (choice == "2") {
            std::stable_sort(history.begin(), history.end(), [](const Transaction& a, const Transaction& b) {
                return a.timestamp < b.timestamp;
            });
            std::cout << "\nTransaction history\nOpening balance: PKR " << startingBalance << '\n';
            for (const Transaction& entry : history) {
                std::cout << localDate(entry.timestamp) << " | " << entry.description
                          << " | " << (entry.amount > 0 ? "+" : "") << entry.amount << " PKR\n";
            }
        } else {
            std::cout << "Choose 1, 2 or 0.\n";
        }
    }
}
