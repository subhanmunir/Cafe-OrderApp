// Finds dishes that recur in a customer's non-cancelled orders at the active café.

#pragma once

std::string frequentItems(const std::string& user) {
    std::ostringstream out;
    std::vector<SavedOrder> orders;
    require(loadAccountOrders(user, orders), "Could not read your order history.");
    std::map<std::string, long long> counts;
    for (const auto& order : orders) {
        if (order.cafe != menu.name || order.status == "Cancelled") continue;
        // Count each dish once per order regardless of the number of portions.
        std::set<std::string> items;
        for (const auto& item : order.items) items.insert(item.name);
        for (const auto& name : items) ++counts[name];
    }
    for (const auto& entry : counts)
        if (entry.second >= 4) out << entry.first << '\t' << entry.second << '\n';
    return out.str();
}
