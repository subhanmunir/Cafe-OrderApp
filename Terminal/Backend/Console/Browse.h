// Provides the terminal menu, search and category views, favourites, and signed-in command loop.

#pragma once

// Show catalog numbers consistently so a dish keeps its number in filtered views.
void printMenuItem(const Cafe& cafe, std::size_t index) {
    const MenuItem& item = cafe.items[index];
    std::cout << index + 1 << ". " << item.name << " - PKR " << item.price << '\n';
}

void searchMenu(const Cafe& cafe) {
    std::cout << "Search by item name (blank to cancel): ";
    std::string query;
    if (!std::getline(std::cin, query) || query.find_first_not_of(" \t") == std::string::npos) {
        return;
    }
    query.erase(query.find_last_not_of(" \t") + 1);
    query = lowerCase(query.substr(query.find_first_not_of(" \t")));
    bool found = false;
    for (std::size_t i = 0; i < cafe.items.size(); ++i) {
        if (lowerCase(cafe.items[i].name).find(query) != std::string::npos) {
            printMenuItem(cafe, i);
            found = true;
        }
    }
    if (!found) {
        std::cout << "No matching items. Try a shorter name.\n";
    }
}

void browseCategory(const Cafe& cafe) {
    std::vector<std::string> categories;
    for (const MenuItem& item : cafe.items) {
        if (std::find(categories.begin(), categories.end(), item.category) == categories.end()) {
            categories.push_back(item.category);
        }
    }
    std::cout << "\nCategories\n";
    for (std::size_t i = 0; i < categories.size(); ++i) {
        std::cout << i + 1 << ". " << (categories[i].empty() ? "Other" : categories[i]) << '\n';
    }
    std::cout << "Category number (0 to go back): ";
    std::string choice;
    if (!std::getline(std::cin, choice) || choice == "0") {
        return;
    }
    int number;
    if (!parsePositiveInteger(choice, number) || static_cast<std::size_t>(number) > categories.size()) {
        std::cout << "Choose a category from the list.\n";
        return;
    }
    for (std::size_t i = 0; i < cafe.items.size(); ++i) {
        if (cafe.items[i].category == categories[number - 1]) {
            printMenuItem(cafe, i);
        }
    }
}

void favourites(const Cafe& cafe, const std::string& account) {
    const std::string prefix = account + '\t' + cafe.name + '\t';
    std::vector<std::string> lines;
    if (!readLines(favouriteFile, lines)) {
        std::cout << "Could not read favourites.\n";
        return;
    }
    std::cout << "\nMy favourites\n";
    bool found = false;
    for (std::size_t i = 0; i < cafe.items.size(); ++i) {
        const std::string key = prefix + cafe.items[i].name;
        if (std::find(lines.begin(), lines.end(), key) != lines.end()) {
            printMenuItem(cafe, i);
            found = true;
        }
    }
    if (!found) {
        std::cout << "No favourites on this menu yet.\n";
    }
    std::cout << "A. Add favourite   D. Delete favourite   0. Back to menu\n"
              << "To order, return to the menu and enter the item number.\nChoose an option: ";
    std::string choice;
    if (!std::getline(std::cin, choice) || choice == "0") {
        return;
    }
    const bool add = choice == "A" || choice == "a";
    if (!add && choice != "D" && choice != "d") {
        std::cout << "Choose A, D or 0.\n";
        return;
    }
    std::cout << "Menu item number (0 to cancel): ";
    if (!std::getline(std::cin, choice) || choice == "0") {
        return;
    }
    int number;
    if (!parsePositiveInteger(choice, number) || static_cast<std::size_t>(number) > cafe.items.size()) {
        std::cout << "Invalid menu item number.\n";
        return;
    }
    const StorageLock lock;
    lines.clear();
    // | !readLines(favouriteFile, lines))|Reload favourites under the write lock before applying the requested change.
    if (!lock.acquired() || !readLines(favouriteFile, lines)) {
        std::cout << "Could not access favourites. Try again.\n";
        return;
    }
    const std::string& name = cafe.items[number - 1].name;
    const std::string key = prefix + name;
    const auto match = std::find(lines.begin(), lines.end(), key);
    if (add && match != lines.end()) {
        std::cout << name << " is already a favourite.\n";
        return;
    }
    if (!add && match == lines.end()) {
        std::cout << name << " is missing from your favourites.\n";
        return;
    }
    if (add) {
        lines.push_back(key);
    } else {
        lines.erase(match);
    }
    if (!saveLines(favouriteFile, lines)) {
        std::cout << "Could not save favourites.\n";
        return;
    }
    std::cout << name << (add ? " added to favourites.\n" : " removed from favourites.\n");
}

void showMenu(const Cafe& cafe) {
    std::cout << '\n' << cafe.name << " menu (" << cafe.items.size() << " items)\n";
    std::string category;
    for (std::size_t index = 0; index < cafe.items.size(); ++index) {
        const MenuItem& item = cafe.items[index];
        if (!item.category.empty() && item.category != category) {
            category = item.category;
            std::cout << '\n' << category << '\n';
        }
        printMenuItem(cafe, index);
    }
}

// Return true for sign-out and false when the customer exits.
bool browseCafe(const Cafe& cafe, const std::string& account) {
    std::vector<int> cart(cafe.items.size(), 0);
    showMenu(cafe);
    while (true) {
        std::cout << "\nM. Menu       S. Search       B. Categories    F. Favourites\n"
                  << "C. Cart       E. Edit cart    X. Checkout      O. My orders and pickup\n"
                  << "W. Wallet     P. Password     L. Log out       0. Exit\n"
                  << "Choose an item number or option: ";

        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return false;
        }
        if (choice == "L" || choice == "l") {
            if (std::any_of(cart.begin(), cart.end(), [](int count) { return count > 0; }) &&
                !confirm("Log out and discard this cart?")) {
                continue;
            }
            return true;
        }
        if (choice == "P" || choice == "p") {
            changePassword(account);
            continue;
        }
        if (choice == "W" || choice == "w") {
            showWallet(account);
            continue;
        }
        if (choice == "S" || choice == "s") {
            searchMenu(cafe);
            continue;
        }
        if (choice == "B" || choice == "b") {
            browseCategory(cafe);
            continue;
        }
        if (choice == "F" || choice == "f") {
            favourites(cafe, account);
            continue;
        }
        if (choice == "M" || choice == "m") {
            showMenu(cafe);
            continue;
        }
        if (choice == "C" || choice == "c") {
            showCart(cafe, cart);
            continue;
        }
        if (choice == "E" || choice == "e") {
            editCart(cafe, cart);
            continue;
        }
        if (choice == "O" || choice == "o") {
            showMyOrders(account, cafe, cart);
            continue;
        }
        if (choice == "X" || choice == "x") {
            checkout(cafe, cart, account);
            continue;
        }
        int itemNumber;
        if (!parsePositiveInteger(choice, itemNumber) ||
            static_cast<std::size_t>(itemNumber) > cafe.items.size()) {
            std::cout << "Enter a listed item number or menu option.\n";
            continue;
        }

        const std::size_t itemIndex = itemNumber - 1;
        std::cout << "Quantity for " << cafe.items[itemIndex].name << ": ";
        std::string quantityText;
        if (!std::getline(std::cin, quantityText)) {
            return false;
        }

        int quantity;
        if (!parsePositiveInteger(quantityText, quantity)) {
            std::cout << "Enter a positive whole number for the quantity.\n";
            continue;
        }
        if (quantity > std::numeric_limits<int>::max() - cart[itemIndex]) {
            std::cout << "That quantity is too large for the cart.\n";
            continue;
        }

        cart[itemIndex] += quantity;
        showCart(cafe, cart);
    }
}
