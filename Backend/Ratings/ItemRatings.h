#pragma once

std::string itemRatings() {
    std::vector<SavedOrder> orders;
    require(loadAccountOrders("", orders), "Could not read item ratings.");
    std::map<std::string, std::pair<long long, long long>> ratings;
    for (const auto& order : orders) {
        if (order.cafe != menu.name || order.status != "Collected") continue;
        for (const auto& rating : order.ratings) {
            if (static_cast<std::size_t>(rating.first) > order.items.size()) continue;
            auto& total = ratings[order.items[rating.first - 1].name];
            total.first += rating.second;
            ++total.second;
        }
    }
    std::ostringstream out;
    for (const auto& entry : ratings)
        out << entry.first << '\t' << entry.second.first << '\t' << entry.second.second << '\n';
    return out.str();
}
