// Applies cancellations, pickup confirmations, and item ratings to saved receipts.

#pragma once

enum class OrderAction { Cancel, Collect, Rate };

std::string updateOrder(const SavedOrder& displayed, OrderAction action, int item = 0, int stars = 0) {
    // Recheck the saved order under the write lock because the displayed copy may be stale.
    const StorageLock lock;
    SavedOrder order;
    if (!lock.acquired() || !readOrder(displayed.number, order) || order.customer != displayed.customer) {
        return "Could not access this order. Try again.";
    }

    const std::string status = currentStatus(order);
    bool refund = false;
    if (action == OrderAction::Cancel) {
        if (status != "Pending") {
            return "Only pending orders can be cancelled.";
        }
        refund = order.payment == demoPayment;
        order.status = "Cancelled";
    } else if (action == OrderAction::Collect) {
        if (!order.itemMinutes.empty()) {
            return "Show your order number to staff at pickup.";
        }
        if (status != "Ready for pickup" && status != "Ready") {
            return "This order is unavailable for pickup.";
        }
        order.status = "Collected";
    } else if (status != "Collected" || item < 1 || static_cast<std::size_t>(item) > order.items.size() ||
               stars < 1 || stars > 5 || order.ratings.count(item)) {
        return "Only unrated items from collected orders can be rated.";
    }

    // Keep the receipt and refund together. A single replacement commits both.
    const std::string path = std::string(ordersDirectory) + '/' + order.number + "/order.txt";
    std::vector<std::string> lines;
    if (!readLines(path, lines)) {
        return "Could not read this receipt.";
    }
    auto headerEnd = std::find(lines.begin(), lines.end(), "Items:");
    if (headerEnd == lines.end()) {
        return "Incomplete receipt.";
    }
    for (auto it = lines.begin(); it != headerEnd; ++it) {
        if (it->find("Status: ") == 0) {
            *it = "Status: " + order.status;
        } else if (refund && it->find("Payment: ") == 0) {
            *it = "Payment: " + refundedPayment;
        }
    }
    std::ostringstream extra;
    if (refund) {
        extra << "Refunded at: " << currentMilliseconds();
    } else if (action == OrderAction::Rate) {
        extra << "Rating: " << item << ' ' << stars;
    }
    if (!extra.str().empty()) {
        lines.insert(headerEnd, extra.str());
    }
    if (!saveLines(path, lines)) {
        return "Could not save the change. Try again.";
    }
    return "";
}
