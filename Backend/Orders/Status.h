// Formats order status and pickup timing for staff-managed and older timed demo orders.

#pragma once

std::string currentStatus(const SavedOrder& order) {
    if (order.demoPickupSeconds <= 0 || order.status != "Pending" || order.timestamp <= 0) {
        return order.status.empty() ? "Unavailable" : order.status;
    }
    // For a timed demo order, derive progress from elapsed time without rewriting the receipt.
    const long long elapsed = (currentMilliseconds() - order.timestamp) / 1000;
    if (elapsed >= order.demoPickupSeconds) {
        return "Ready for pickup";
    }
    return elapsed >= preparingAfterSeconds ? "Preparing" : "Pending";
}

std::string pickupStatus(const SavedOrder& order) {
    const std::string status = currentStatus(order);
    if (!order.itemMinutes.empty() && (status == "Pending" || status == "Preparing")) {
        const int minutes = *std::max_element(order.itemMinutes.begin(), order.itemMinutes.end())
                            + order.extraMinutes;
        const long long due = order.timestamp + minutes * 60000LL;
        std::ostringstream label;
        label << status << "  /  " << minutes << " min  /  Pickup " << localDate(due).substr(12);
        if (order.extraMinutes) label << "  (+" << order.extraMinutes << " min delay)";
        return label.str();
    }
    if (order.demoPickupSeconds <= 0 || order.status != "Pending" || order.timestamp <= 0) {
        return status;
    }
    if (status == "Ready for pickup") {
        return status + " (demo)";
    }
    const long long elapsed = std::max(0LL, (currentMilliseconds() - order.timestamp) / 1000);
    std::ostringstream label;
    label << status << " (demo, ready in " << std::max(0LL, order.demoPickupSeconds - elapsed) << "s)";
    return label.str();
}
