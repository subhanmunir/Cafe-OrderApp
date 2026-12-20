// Displays receipts and lets terminal customers cancel, collect, rate, or reorder.

#pragma once

void reportUpdate(const SavedOrder& order, OrderAction action, int item = 0, int stars = 0) {
    const std::string error = updateOrder(order, action, item, stars);
    if (!error.empty()) {
        std::cout << error << '\n';
    } else if (action == OrderAction::Cancel && order.payment == demoPayment) {
        std::cout << "Refunded PKR " << order.amount << " to your demo wallet.\n";
    } else if (action == OrderAction::Rate) {
        std::cout << "Rating saved.\n";
    }
}

void rateItem(const SavedOrder& order) {
    std::string choice;
    int number, stars;
    std::cout << "Receipt item number (0 to go back): ";
    if (!std::getline(std::cin, choice) || choice == "0") {
        return;
    }
    if (!parsePositiveInteger(choice, number) || static_cast<std::size_t>(number) > order.items.size() ||
        order.ratings.count(number)) {
        std::cout << "Choose an unrated item from the receipt.\n";
        return;
    }
    std::cout << "Stars from 1 to 5 (0 to cancel): ";
    if (!std::getline(std::cin, choice) || choice == "0") {
        return;
    }
    if (!parsePositiveInteger(choice, stars) || stars > 5) {
        std::cout << "Enter a rating from 1 to 5.\n";
        return;
    }
    reportUpdate(order, OrderAction::Rate, number, stars);
}

// Match receipt dishes to the current catalog and use current prices in the reorder preview.
bool reorder(const Cafe& cafe, const SavedOrder& order, std::vector<int>& cart) {
    std::vector<int> additions(cart.size(), 0);
    for (const ReceiptItem& item : order.items) {
        const auto match = std::find_if(cafe.items.begin(), cafe.items.end(),
            [&](const MenuItem& current) { return current.name == item.name; });
        if (match == cafe.items.end() || item.quantity <= 0) {
            std::cout << "Unavailable: " << item.line << '\n';
            continue;
        }
        const std::size_t index = match - cafe.items.begin();
        if (item.quantity > std::numeric_limits<int>::max() - cart[index] - additions[index]) {
            std::cout << "Quantity too large for " << item.name << ".\n";
            return false;
        }
        additions[index] += item.quantity;
    }
    const CartSummary summary = summarizeCart(cafe, additions);
    if (summary.total == 0) {
        std::cout << "No items from this receipt are available.\n";
        return false;
    }
    std::cout << "Current prices\n" << summary.items << "Additional total: PKR " << summary.total << '\n';
    if (!confirm("Add these items to your cart?")) {
        return false;
    }
    for (std::size_t i = 0; i < cart.size(); ++i) {
        cart[i] += additions[i];
    }
    showCart(cafe, cart);
    return true;
}

bool showOrderDetails(const std::string& account, const std::string& number,
                      const Cafe& cafe, std::vector<int>& cart) {
    while (std::cin) {
        SavedOrder order;
        if (!readOrder(number, order) || order.customer != account) {
            std::cout << "This order is unavailable. Refresh My orders and try again.\n";
            return false;
        }
        std::cout << "\nOrder " << number << " | " << localDate(order.timestamp) << '\n'
                  << order.cafe << "\nPickup status: " << pickupStatus(order) << '\n';
        if (order.demoPickupSeconds <= 0 && !order.pickup.empty() &&
            (order.status == "Pending" || order.status == "Preparing")) {
            std::cout << "Original pickup estimate: " << order.pickup << '\n';
        }
        for (std::size_t i = 0; i < order.items.size(); ++i) {
            std::cout << i + 1 << ". " << order.items[i].line;
            const auto rating = order.ratings.find(i + 1);
            if (rating != order.ratings.end()) {
                std::cout << " | Your rating: " << rating->second << "/5";
            }
            std::cout << '\n';
        }
        std::cout << totalLabel << order.amount << '\n'
                  << "Payment: " << (order.payment.empty() ? "Not recorded" : order.payment) << '\n';
        const std::string status = currentStatus(order);
        const bool ready = status == "Ready for pickup" || status == "Ready";
        const bool canRate = status == "Collected" && order.ratings.size() < order.items.size();
        if (status == "Pending") {
            std::cout << "C. Cancel order\n";
        } else if (ready) {
            std::cout << "P. Confirm pickup\n";
        } else if (canRate) {
            std::cout << "T. Rate an item\n";
        }
        std::cout << "B. Buy again\nR. Refresh pickup status\n0. Back to My orders\nChoose an option: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return false;
        }
        if (choice == "R" || choice == "r") {
            continue;
        }
        if ((choice == "C" || choice == "c") && status == "Pending") {
            if (confirm(order.payment == demoPayment ? "Cancel and refund the full total?" : "Cancel order?")) {
                reportUpdate(order, OrderAction::Cancel);
            }
        } else if ((choice == "P" || choice == "p") && ready) {
            if (confirm("Have you collected your food?")) {
                reportUpdate(order, OrderAction::Collect);
            }
        } else if ((choice == "T" || choice == "t") && canRate) {
            rateItem(order);
        } else if (choice == "B" || choice == "b") {
            if (reorder(cafe, order, cart)) {
                return true;
            }
        } else {
            std::cout << "Choose an option shown for this order.\n";
        }
    }
    return false;
}

void showMyOrders(const std::string& account, const Cafe& cafe, std::vector<int>& cart) {
    while (std::cin) {
        std::vector<SavedOrder> orders;
        const bool complete = loadAccountOrders(account, orders);
        std::cout << "\nMy orders\n";
        if (!complete) {
            std::cout << "Some orders could not be read.\n";
        }
        if (orders.empty()) {
            if (complete) {
                std::cout << "You have no orders yet.\n";
            }
            return;
        }
        std::sort(orders.begin(), orders.end(), [](const SavedOrder& a, const SavedOrder& b) {
            if (a.timestamp != b.timestamp) {
                return a.timestamp > b.timestamp;
            }
            return a.suffix > b.suffix;
        });
        for (std::size_t i = 0; i < orders.size(); ++i) {
            const SavedOrder& order = orders[i];
            std::cout << i + 1 << ". " << order.cafe << " | " << localDate(order.timestamp)
                      << " | PKR " << order.amount << "\n   #" << order.number
                      << " | " << pickupStatus(order) << '\n';
        }
        std::cout << "Enter a list number for details, R to refresh, or 0 for the menu: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return;
        }
        if (choice == "R" || choice == "r") {
            continue;
        }
        int number;
        if (!parsePositiveInteger(choice, number) ||
            static_cast<std::size_t>(number) > orders.size()) {
            std::cout << "Choose an order from the list.\n";
            continue;
        }
        if (showOrderDetails(account, orders[number - 1].number, cafe, cart)) {
            return;
        }
    }
}
