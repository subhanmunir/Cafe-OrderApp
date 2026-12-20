// Reconstructs the demo wallet balance and optional history from credits and saved receipts.

#pragma once

struct Transaction {
    long long timestamp;
    long long amount;
    std::string description;
};

bool readWalletBalance(const std::string& account, long long& balance,
                       std::vector<Transaction>* history = nullptr) {
    std::vector<SavedOrder> orders;
    std::vector<std::string> recharges;
    if (!loadAccountOrders(account, orders) || !readLines(rechargeFile, recharges)) {
        return false;
    }
    balance = startingBalance;
    for (const std::string& line : recharges) {
        std::istringstream row(line);
        long long timestamp;
        int amount;
        std::string owner;
        if (!(row >> timestamp >> amount) || amount <= 0 || row.get() != '\t' ||
            !std::getline(row, owner)) {
            return false;
        }
        if (owner != account) {
            continue;
        }
        if (amount > std::numeric_limits<long long>::max() - balance) {
            return false;
        }
        balance += amount;
        if (history) {
            history->push_back({timestamp, amount, "Previous wallet credit"});
        }
    }
    // A refunded order has no net effect on the balance, but the history shows both entries.
    for (const SavedOrder& order : orders) {
        if (order.payment == demoPayment) {
            if (order.amount > balance) {
                return false;
            }
            balance -= order.amount;
        } else if (order.payment != refundedPayment) {
            continue;
        }
        if (history) {
            history->push_back({order.timestamp, -order.amount, "Order #" + order.number});
            if (order.payment == refundedPayment) {
                history->push_back({order.refundedAt, order.amount, "Refund #" + order.number});
            }
        }
    }
    return true;
}
