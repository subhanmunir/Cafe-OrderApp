// Returns the wallet balance followed by transaction rows sorted newest first.

#pragma once

std::string walletHistory(const std::string& user) {
    std::ostringstream out;
    std::vector<Transaction> history;
    long long balance;
    std::vector<SavedOrder> orders;
    require(loadAccountOrders(user, orders) && calculateWalletBalance(user, orders, balance, &history),
            "Could not read the wallet.");
    out << balance << '\n';
    std::stable_sort(history.begin(), history.end(), [](const Transaction& x, const Transaction& y) {
        return x.timestamp < y.timestamp;
    });
    for (auto it = history.rbegin(); it != history.rend(); ++it)
        out << localDate(it->timestamp) << '\t' << it->description << '\t' << it->amount << '\n';
    return out.str();
}
