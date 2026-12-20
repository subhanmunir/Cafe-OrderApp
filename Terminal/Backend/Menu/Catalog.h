// Defines the menu and cart data and loads the active café from the menu file.

#pragma once

const long long startingBalance = 10000;
const char* const menusFile = "menus.txt";
const char* const rechargeFile = "recharges.txt";
const char* const favouriteFile = "favourites.txt";
const std::string refundedPayment = "Refunded (demo wallet)";
const char* const demoPayment = "Paid (demo wallet)";
const int preparingAfterSeconds = 10;
const int defaultPickupSeconds = 60;
const std::string totalLabel = "Total: PKR ";
struct MenuItem {
    std::string name;
    int price;
    int prepMinutes = 0;
    std::string category;
};
struct Cafe {
    std::string name;
    std::vector<MenuItem> items;
};

struct CartSummary {
    std::string items;
    long long total = 0;
    long long pickupMinutes = 0;
    bool hasPickupEstimate = true;
};

bool parsePositiveInteger(const std::string& text, int& value) {
    std::istringstream input(text);
    char extra;
    return (input >> value) && value > 0 && !(input >> extra);
}

// Parse a pipe-delimited menu row and fill any optional fields supplied by the menu.
bool parseMenuItem(const std::string& line, MenuItem& item) {
    std::istringstream fields(line);
    std::string price;
    std::string prepMinutes;
    if (!std::getline(fields, item.name, '|') ||
        item.name.find_first_not_of(" \t\r") == std::string::npos ||
        !std::getline(fields, price, '|') || !parsePositiveInteger(price, item.price) ||
        !std::getline(fields, prepMinutes, '|')) {
        return false;
    }
    if (!prepMinutes.empty() && !parsePositiveInteger(prepMinutes, item.prepMinutes)) {
        return false;
    }
    if (!fields.eof()) {
        return std::getline(fields, item.category) &&
               item.category.find_first_not_of(" \t\r") != std::string::npos &&
               item.category.find('|') == std::string::npos;
    }
    return true;
}

bool loadMenu(Cafe& cafe) {
    std::ifstream menuFile(menusFile);
    if (!menuFile) {
        std::cerr << "Could not open " << menusFile
            << ". Run the app from the folder that contains the data files.\n";
        return false;
    }

    if (!std::getline(menuFile, cafe.name) ||
        cafe.name.find_first_not_of(" \t\r") == std::string::npos) {
        std::cerr << "Invalid " << menusFile << " at line 1. Expected a cafe name.\n";
        return false;
    }

    // The first café is active. A blank line or the next café name ends its menu.
    // Item fields are name, price, optional prep minutes, and optional category.
    int lineNumber = 1;
    std::string line;
    while (std::getline(menuFile, line)) {
        ++lineNumber;
        if (line.find('|') == std::string::npos) {
            break;
        }
        MenuItem item;
        if (!parseMenuItem(line, item)) {
            std::cerr << "Invalid " << menusFile << " at line " << lineNumber
                      << ". Expected name|price|minutes with an optional category.\n";
            return false;
        }
        cafe.items.push_back(item);
    }

    if (menuFile.bad() || cafe.items.empty()) {
        std::cerr << "Could not read a menu for " << cafe.name << ".\n";
        return false;
    }

    // Bound menu values so sums of quantity times price or prep time fit in a long long.
    const auto maxMenuValue =
        std::numeric_limits<long long>::max() / std::numeric_limits<int>::max() /
        static_cast<long long>(cafe.items.size());
    for (const MenuItem& item : cafe.items) {
        if (item.price > maxMenuValue || item.prepMinutes > maxMenuValue) {
            std::cerr << "Menu price or prep time is too large for " << item.name << ".\n";
            return false;
        }
    }
    return true;
}
