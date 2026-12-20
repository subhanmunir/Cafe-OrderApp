// Build the existing account and menu modules together for the desktop DLL.
#include "Authentication/accounts.cpp"
#include "cafe_menu.cpp"
#include <stdexcept>
#include <set>

namespace {
Cafe menu;
// Keep identity, counter selection, and the returned response buffer together for each client session.
struct Session {
    std::string user;
    int counter = 0;
    std::string response;
};

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

int positive(const std::string& text) {
    int value;
    require(parsePositiveInteger(text, value), "Enter a positive whole number.");
    return value;
}

#include "Authentication/Login.h"
#include "Inventory/kitchen.h"
#include "Ratings/ItemRatings.h"

#include "Ratings/FrequentItems.h"
#include "Menu/Favourites.h"
#include "Payments/History.h"
#include "Payments/Payment.h"
// Dispatch commands and format the responses shared by the local app and remote host.
std::string run(Session& session, const std::string& action, const std::string& a,
                const std::string& b, const std::string& c) {
    auto& user = session.user;
    auto& staffCounter = session.counter;
    std::ostringstream out;
    if (action == "menu") {
        if (menu.items.empty()) {
            Cafe loaded;
            require(loadMenu(loaded), "Could not load menus.txt.");
            menu = loaded;
        }
        out << menu.name << '\n';
        for (const auto& item : menu.items)
            out << item.name << '\t' << item.price << '\t' << item.category << '\t' << counterFor(item) << '\n';
        return out.str();
    }
    if (action == "logincontact" || action == "registerprofile")
        return customerContact(session, action, a, b, c);
    if (action == "login" || action == "register") {
        if (a == "staff") {
            int counter = 0;
            for (int candidate = 1; candidate <= 4; ++candidate)
                if (b == "counter" + std::to_string(candidate)) counter = candidate;
            std::string password;
            require(action == "login" && counter && findAccount(counterKey(counter), password) &&
                    password == c, "Check the password for this counter.");
            user = counterKey(counter);
            staffCounter = counter;
            return "";
        }
        authenticate(session, action == "register", a == "student", b, c);
        staffCounter = 0;
        return "";
    }
    // Menu and ratings are public reads. The remaining commands require a signed-in account.
    if (action == "itemratings") return itemRatings();
    require(!user.empty(), "Sign in first.");
    if (action == "logout") {
        user.clear();
        staffCounter = 0;
    } else if (action == "password") {
        StorageLock lock(true);
        std::string saved;
        require(lock.acquired() && findAccount(user, saved) && saved == a, "Check the current password.");
        require(b != a && b.find_first_not_of(' ') != std::string::npos, "Choose a different, nonblank password.");
        require(storePassword(user, b), "Could not update password.");
    } else if (staffCounter || action == "board" || action == "configure" ||
               action == "decision" || action == "advance") {
        return staffAction(staffCounter, action, a, b, c);
    } else if (action == "availability") {
        return Kitchen().board(false);
    } else if (action == "frequentitems") {
        return frequentItems(user);
    } else if (action == "favourites" || action == "star") {
        return favouriteItems(user, action, a, b);
    } else if (action == "wallet") {
        return walletHistory(user);
    } else if (action == "pay") {
        return payForCart(user, a);
    } else {
        std::vector<SavedOrder> orders;
        require(loadAccountOrders(user, orders), "Some order records could not be read.");
        std::sort(orders.begin(), orders.end(), [](const SavedOrder& x, const SavedOrder& y) {
            return x.timestamp == y.timestamp ? x.suffix > y.suffix : x.timestamp > y.timestamp;
        });
        for (const auto& order : orders) {
            // Emit each order header before its item rows so the frontend can group them into a receipt.
            if (action == "orders") {
                out << "O\t" << order.number << '\t' << order.cafe << '\t' << localDate(order.timestamp)
                    << '\t' << currentStatus(order) << '\t' << pickupStatus(order) << '\t'
                    << order.amount << '\t' << (order.payment.empty() ? "Not recorded" : order.payment)
                    << '\t' << (order.itemMinutes.empty() ? "self" : "staff") << '\n';
                int index = 0;
                for (const auto& item : order.items) {
                    ++index;
                    const auto rating = order.ratings.find(index);
                    out << "I\t" << item.name << '\t' << item.quantity << '\t' << item.line
                        << '\t' << (rating == order.ratings.end() ? 0 : rating->second) << '\t';
                    if (order.itemMinutes.size() >= static_cast<std::size_t>(index))
                        out << order.itemMinutes[index - 1] + itemDelay(order, item);
                    out << '\n';
                }
            } else if (order.number == a) {
                std::string error;
                if (action == "cancel") error = updateOrder(order, OrderAction::Cancel);
                else if (action == "collect") error = updateOrder(order, OrderAction::Collect);
                else if (action == "rate") error = updateOrder(order, OrderAction::Rate, positive(b), positive(c));
                else throw std::runtime_error("Unknown action.");
                require(error.empty(), error);
                return "";
            }
        }
        require(action == "orders", "Order unavailable.");
    }
    return out.str();
}
}

const char* request(Session& session, const char* action, const char* first,
                    const char* second, const char* third) {
    try {
        require(std::string(first).find_first_of("\r\n\t") == std::string::npos &&
                std::string(third).find_first_of("\r\n\t") == std::string::npos &&
                std::string(second).find_first_of(std::string(action) == "registerprofile" ? "\r\n" : "\r\n\t") == std::string::npos,
                "Use a single line.");
        session.response = run(session, action, first, second, third);
    } catch (const std::exception& e) {
        // Use the leading exclamation mark to tell the frontend to display a command error.
        session.response = std::string("!") + e.what();
    }
    return session.response.c_str();
}

// callers serialize requests and copy each response before calling again.
extern "C" __declspec(dllexport) const char* cafeRequest(const char* action,
        const char* first, const char* second, const char* third) {
    static Session local;
    return request(local, action, first, second, third);
}

extern "C" __declspec(dllexport) void* cafeOpenSession() {
    try { return new Session; } catch (...) { return nullptr; }
}

extern "C" __declspec(dllexport) void cafeCloseSession(void* session) {
    delete static_cast<Session*>(session);
}

extern "C" __declspec(dllexport) const char* cafeSessionRequest(void* session,
        const char* action, const char* first, const char* second, const char* third) {
    return session ? request(*static_cast<Session*>(session), action, first, second, third)
                   : "!Session unavailable.";
}
