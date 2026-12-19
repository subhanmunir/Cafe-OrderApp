#pragma once

std::string walletHistory(const std::string& user) {
    std::ostringstream out;
    std::vector<Transaction> history;
    long long balance;
    require(readWalletBalance(user, balance, &history), "Could not read the wallet.");
    out << balance << '\n';
    std::stable_sort(history.begin(), history.end(), [](const Transaction& x, const Transaction& y) {
        return x.timestamp < y.timestamp;
    });
    for (auto it = history.rbegin(); it != history.rend(); ++it)
        out << localDate(it->timestamp) << '\t' << it->description << '\t' << it->amount << '\n';
    return out.str();
}
