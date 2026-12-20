// Tracks daily stock, preparation times, and per-counter progress for the active café.

// Kitchen settings and today's sales are read under the checkout lock for writes.
struct ItemPlan {
    int limit = 30;
    int minutes = 10;
    long long sold = 0;
    long long extra = 0;
    bool stopped = false;

    long long remaining() const {
        return stopped ? 0 : std::max(0LL, limit + extra - sold);
    }
};

const std::string settingsPath = "kitchen.txt";

int counterFor(const MenuItem& item) {
    const auto& category = item.category;
    if (category == "Pasta" || category == "Dessert" || category == "Rice" ||
        category == "Curry" || category == "Bread") return 1;
    if (category == "Drinks" || category == "Juices" || category == "Shakes" || item.name == "Tea") return 2;
    if (category == "Burger" || category == "Wraps" || category == "Sandwich" ||
        category == "Pizza" || category == "Shawarma") return 3;
    if (category == "BBQ" || category == "Breakfast" || category == "Fries" ||
        category == "RollParatha" || item.name == "Fries" || item.name == "Chicken roll") return 4;
    return 4;
}

int counterForDish(const std::string& name) {
    auto dish = std::find_if(menu.items.begin(), menu.items.end(),
        [&](const MenuItem& item) { return item.name == name; });
    // Counter 4 also handles items from earlier menus that have since been removed.
    return dish == menu.items.end() ? 4 : counterFor(*dish);
}

// Fold the former snacks counter into counter 4 and derive states for receipts without counter records.
std::map<int, int> counterStates(const SavedOrder& order) {
    if (!order.counterStates.empty()) {
        auto states = order.counterStates;
        auto snacks = states.find(5);
        if (snacks != states.end()) {
            auto counter = states.find(4);
            if (counter == states.end()) states[4] = snacks->second;
            else if (counter->second < 0 || snacks->second < 0) counter->second = -1;
            else {
                int phase = std::min(counter->second / 20, snacks->second / 20);
                counter->second = phase * 20 + std::max(counter->second % 20, snacks->second % 20);
            }
            states.erase(snacks);
        }
        return states;
    }
    int state = -1;
    if (order.status == "Preparing") state = order.extraMinutes;
    if (order.status == "Ready for pickup") state = 20 + order.extraMinutes;
    std::map<int, int> result;
    for (const auto& item : order.items) result[counterForDish(item.name)] = state;
    return result;
}

int counterDelay(int state) {
    return state < 0 ? 0 : state % 20;
}

int itemDelay(const SavedOrder& order, const ReceiptItem& item) {
    if (order.counterStates.empty()) return order.extraMinutes;
    const auto states = counterStates(order);
    auto state = states.find(counterForDish(item.name));
    return state == states.end() ? order.extraMinutes : counterDelay(state->second);
}

std::string dayOf(long long timestamp) {
    return localDate(timestamp).substr(0, 11);
}

struct Kitchen {
    std::string today = dayOf(currentMilliseconds());
    std::map<std::string, ItemPlan> plans;
    std::vector<SavedOrder> orders;

    Kitchen() {
        std::vector<std::string> settings;
        require(readLines(settingsPath, settings) && loadAccountOrders("", orders),
                "Cannot read kitchen records. Please retry.");
        for (const auto& line : settings) {
            std::istringstream fields(line);
            std::string name, date;
            require(std::getline(fields, name, '\t') && std::getline(fields, date, '\t'),
                    "Invalid kitchen record.");
            auto& plan = plans[name];
            require(static_cast<bool>(fields >> plan.limit >> plan.minutes >> plan.extra >> plan.stopped)
                    && plan.limit > 0 && plan.minutes > 0 && plan.minutes <= 1440
                    && plan.extra >= 0 && plan.extra <= 2147483647, "Invalid kitchen settings.");
            // Daily overrides expire at the date change. Saved limits and prep times carry forward.
            if (date != today) {
                plan.extra = 0;
                plan.stopped = false;
            }
        }
        for (const auto& order : orders) {
            // | order.status == "Cancelled" || dayOf(order.timestamp) != today)|Count today's portions from this café's orders and exclude cancelled orders.
            if (order.cafe != menu.name || order.status == "Cancelled" || dayOf(order.timestamp) != today)
                continue;
            for (const auto& dish : order.items) plans[dish.name].sold += dish.quantity;
        }
    }

    void save() const {
        std::vector<std::string> lines;
        for (const auto& entry : plans) {
            const ItemPlan& plan = entry.second;
            std::ostringstream row;
            row << entry.first << '\t' << today << '\t' << plan.limit << ' ' << plan.minutes
                << ' ' << plan.extra << ' ' << plan.stopped;
            lines.push_back(row.str());
        }
        require(saveLines(settingsPath, lines), "Could not save the kitchen settings.");
    }

    // Capture prep times in the order its nonempty cart lines will appear on the receipt.
    std::vector<int> checkCart(const std::vector<int>& cart) {
        std::vector<int> times;
        for (std::size_t i = 0; i < cart.size(); ++i) {
            if (!cart[i]) continue;
            const auto& name = menu.items[i].name;
            const auto& plan = plans[name];
            std::ostringstream message;
            message << name << ": " << plan.remaining() << " portions available. Please adjust your cart.";
            require(cart[i] <= plan.remaining(), message.str());
            times.push_back(plan.minutes);
        }
        return times;
    }

    // Emit dish rows in catalog order, then active queue rows for the requested staff counter.
    std::string board(int counter) {
        std::ostringstream result;
        for (const auto& dish : menu.items) {
            const ItemPlan& plan = plans[dish.name];
            result << "D\t" << plan.remaining() << '\t' << plan.minutes;
            if (counter) result << '\t' << plan.limit << '\t' << plan.sold << '\t' << plan.extra
                              << '\t' << plan.stopped;
            result << '\n';
        }
        if (!counter) return result.str();
        orders.erase(std::remove_if(orders.begin(), orders.end(), [](const SavedOrder& order) {
            return order.cafe != menu.name || order.itemMinutes.empty() ||
                   (order.status != "Pending" && order.status != "Preparing" && order.status != "Ready for pickup");
        }), orders.end());
        std::sort(orders.begin(), orders.end(), [](const SavedOrder& a, const SavedOrder& b) {
            return a.timestamp == b.timestamp ? a.suffix < b.suffix : a.timestamp < b.timestamp;
        });
        for (const auto& order : orders) {
            const auto states = counterStates(order);
            auto state = states.find(counter);
            if (state == states.end() || state->second >= 40) continue;
            const char* status = state->second < 0 ? "Pending" : state->second < 20 ? "Preparing" : "Ready for pickup";
            result << "Q\t" << order.number << '\t' << localDate(order.timestamp) << '\t'
                   << status << '\t' << pickupStatus(order) << '\t';
            for (const auto& dish : order.items)
                if (counterForDish(dish.name) == counter)
                    result << dish.quantity << " x " << dish.name << "    ";
            result << '\t' << (order.status == "Ready for pickup" ? "1" : "0");
            result << '\n';
        }
        return result.str();
    }

    void advance(int counter, const std::string& number, const std::string& choice) const {
        auto found = std::find_if(orders.begin(), orders.end(),
            [&](const SavedOrder& order) { return order.number == number && order.cafe == menu.name; });
        require(found != orders.end() && !found->itemMinutes.empty(), "Order unavailable.");
        const bool ready = choice == "ready";
        const bool pickup = choice == "pickup";
        require(pickup || ready || choice == "0" || choice == "5" || choice == "10", "Select a preparation time.");
        require(pickup ? found->status == "Ready for pickup" :
                found->status == "Pending" || found->status == "Preparing", "The order is not at that stage.");
        auto states = counterStates(*found);
        auto state = states.find(counter);
        require(state != states.end() && (pickup ? state->second >= 20 && state->second < 40 :
                ready ? state->second >= 0 && state->second < 20 : state->second == -1),
                "Your counter's order status has already changed or is unavailable.");
        state->second = (pickup || ready) ? state->second + 20 : std::stoi(choice);
        // Derive the customer-facing stage from all counters involved in the order.
        bool allReady = std::all_of(states.begin(), states.end(),
            [](const std::pair<const int, int>& entry) { return entry.second >= 20; });
        bool allCollected = std::all_of(states.begin(), states.end(),
            [](const std::pair<const int, int>& entry) { return entry.second >= 40; });
        // Estimate completion from the slowest item after applying its counter's delay.
        int base = 0, estimate = 0;
        for (std::size_t i = 0; i < found->items.size() && i < found->itemMinutes.size(); ++i) {
            const int minutes = found->itemMinutes[i];
            base = std::max(base, minutes);
            estimate = std::max(estimate, minutes + counterDelay(states.at(counterForDish(found->items[i].name))));
        }
        const std::string path = std::string(ordersDirectory) + '/' + number + "/order.txt";
        std::vector<std::string> lines;
        require(readLines(path, lines), "Cannot open this order.");
        auto status = std::find(lines.begin(), lines.end(), "Status: " + found->status);
        require(status != lines.end(), "Order status unavailable.");
        *status = allCollected ? "Status: Collected" : allReady ? "Status: Ready for pickup" : "Status: Preparing";
        auto items = std::find(lines.begin(), lines.end(), "Items:");
        require(items != lines.end(), "Order items unavailable.");
        auto metadataEnd = std::remove_if(lines.begin(), items, [](const std::string& line) {
            return line.find("Counter status: ") == 0 || line.find("Delay minutes: ") == 0;
        });
        items = lines.erase(metadataEnd, items);
        std::vector<std::string> metadata;
        metadata.push_back("Delay minutes: " + std::to_string(estimate - base));
        for (const auto& entry : states)
            metadata.push_back("Counter status: " + std::to_string(entry.first) + " " + std::to_string(entry.second));
        lines.insert(items, metadata.begin(), metadata.end());
        require(saveLines(path, lines), "Could not update the order.");
    }
};

std::string staffAction(int staffCounter, const std::string& action, const std::string& a,
                        const std::string& b, const std::string& c) {
    require(staffCounter != 0, "Counter sign-in required.");
    if (action == "board") return Kitchen().board(staffCounter);
    StorageLock lock;
    require(lock.acquired(), "Kitchen busy. Try again.");
    Kitchen kitchen;
    if (action == "advance") {
        kitchen.advance(staffCounter, a, b);
    } else {
        const auto& item = menu.items.at(positive(a) - 1);
        require(counterFor(item) == staffCounter, "This item belongs to another counter.");
        ItemPlan& plan = kitchen.plans[item.name];
        if (action == "configure") {
            plan.limit = positive(b);
            plan.minutes = positive(c);
            require(plan.minutes <= 1440, "Enter 1 to 1440 minutes.");
        } else if (action == "decision") {
            if (b == "stop" || b == "resume") plan.stopped = b == "stop";
            else {
                require(b == "more" && !plan.stopped && plan.remaining() == 0,
                        "Resume sales before increasing the limit.");
                plan.extra = std::max(plan.extra, plan.sold - plan.limit) + 10;
                require(plan.extra <= 2147483647, "Daily capacity exceeded.");
            }
        } else throw std::runtime_error("Unknown kitchen action.");
        kitchen.save();
    }
    return "";
}
