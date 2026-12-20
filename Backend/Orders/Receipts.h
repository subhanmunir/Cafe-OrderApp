// Reads saved receipts for customer history, wallet accounting, and the kitchen queue.

#pragma once

struct ReceiptItem {
    std::string name;
    std::string line;
    int quantity = 0;
};

// Older receipts have only the printed line, so keep it even if parsing fails.
ReceiptItem parseReceiptItem(const std::string& line) {
    ReceiptItem item;
    item.line = line;
    const std::size_t price = line.rfind(" - PKR ");
    const std::size_t separator = line.rfind(" x ", price);
    if (price != std::string::npos && separator != std::string::npos &&
        parsePositiveInteger(line.substr(separator + 3, price - separator - 3), item.quantity)) {
        item.name = line.substr(0, separator);
    }
    return item;
}

struct SavedOrder {
    std::string number;
    std::string cafe;
    std::string customer;
    std::string status;
    std::string payment;
    std::string pickup;
    std::vector<ReceiptItem> items;
    std::map<int, int> ratings;
    long long refundedAt = 0;
    long long amount = 0;
    long long demoPickupSeconds = 0;
    std::vector<int> itemMinutes;
    int extraMinutes = 0;
    // Counter state is -1 while pending, 0–10 preparing, 20–30 ready, or 40–50 handed over.
    std::map<int, int> counterStates;
    long long timestamp = 0;
    unsigned int suffix = 0;
};

bool readOrder(const std::string& number, SavedOrder& order) {
    const std::string path = std::string(ordersDirectory) + '/' + number + "/order.txt";
    std::ifstream file(path);
    if (!file) {
        // Ignore an in-progress order until the writer publishes order.txt.
        return errno == ENOENT;
    }

    std::string line;
    // Receipt metadata ends at the Items marker. Lines after it are the original item descriptions.
    bool readingItems = false;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (readingItems) {
            if (!line.empty()) {
                order.items.push_back(parseReceiptItem(line));
            }
            continue;
        }
        if (line == "Items:") {
            readingItems = true;
            continue;
        }
        const std::size_t separator = line.find(": ");
        if (separator == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, separator);
        const std::string value = line.substr(separator + 2);
        if (key == "Order") {
            order.number = value;
        } else if (key == "Customer") {
            order.customer = value;
        } else if (key == "Cafe") {
            order.cafe = value;
        } else if (key == "Status") {
            order.status = value;
        } else if (key == "Payment") {
            order.payment = value;
        } else if (key == "Refunded at") {
            std::istringstream(value) >> order.refundedAt;
        } else if (key == "Rating") {
            std::istringstream rating(value);
            int item, stars;
            if (rating >> item >> stars && item > 0 && stars >= 1 && stars <= 5) {
                order.ratings[item] = stars;
            }
        } else if (key == "Item minutes") {
            std::istringstream times(value);
            int minutes;
            while (times >> std::ws && !times.eof()) {
                if (!(times >> minutes) || minutes < 1 || minutes > 1440) return false;
                order.itemMinutes.push_back(minutes);
            }
            if (order.itemMinutes.empty()) return false;
        } else if (key == "Delay minutes") {
            if (!(std::istringstream(value) >> order.extraMinutes) ||
                order.extraMinutes < 0 || order.extraMinutes > 10) return false;
        } else if (key == "Counter status") {
            std::istringstream fields(value);
            int counter, state;
            if (fields >> counter >> state && counter >= 1 && counter <= 5 &&
                (state == -1 || state == 0 || state == 5 || state == 10 ||
                 state == 20 || state == 25 || state == 30 ||
                 state == 40 || state == 45 || state == 50)) {
                order.counterStates[counter] = state;
            }
        } else if (key == "Estimated pickup") {
            order.pickup = value;
        } else if (key == "Demo pickup seconds") {
            std::istringstream duration(value);
            char extra;
            if (!(duration >> order.demoPickupSeconds) || (duration >> extra)) {
                order.demoPickupSeconds = 0;
            }
        } else if (line.compare(0, totalLabel.size(), totalLabel) == 0) {
            std::istringstream total(line.substr(totalLabel.size()));
            char extra;
            if (!(total >> order.amount) || order.amount <= 0 || (total >> extra)) {
                order.amount = 0;
            }
        }
    }
    if (!order.itemMinutes.empty() && order.itemMinutes.size() != order.items.size()) return false;
    if (file.bad() || order.number != number || order.customer.empty() ||
        order.cafe.empty() || order.items.empty() || order.amount <= 0) {
        return false;
    }
    // Order numbers contain the creation time in milliseconds and a collision suffix.
    std::istringstream id(number);
    char dash;
    if (!(id >> order.timestamp >> dash >> order.suffix) || dash != '-') {
        order.timestamp = 0;
        order.suffix = 0;
    }
    return true;
}

// An empty account selects all orders. Report unreadable receipts that could belong to the requested account.
bool loadAccountOrders(const std::string& account, std::vector<SavedOrder>& orders) {
    orders.clear();
    errno = 0;
    std::unique_ptr<DIR, decltype(&closedir)> entries(opendir(ordersDirectory), closedir);
    if (!entries) {
        return errno == ENOENT;
    }

    bool complete = true;
    while (true) {
        errno = 0;
        const dirent* entry = readdir(entries.get());
        if (entry == nullptr) {
            return complete && errno == 0;
        }
        const std::string name = entry->d_name;
        if (name == "." || name == ".." || name == ".wallet.lock") {
            continue;
        }
        SavedOrder order;
        if (!readOrder(name, order)) {
            if (account.empty() || order.customer.empty() || order.customer == account) {
                complete = false;
            }
        } else if (!order.customer.empty() && (account.empty() || order.customer == account)) {
            orders.push_back(std::move(order));
        }
    }
}
