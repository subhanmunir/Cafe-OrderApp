// Displays and edits the terminal basket and provides pickup estimate and confirmation prompts.

#pragma once

bool showCart(const Cafe& cafe, const std::vector<int>& cart) {
    const CartSummary summary = summarizeCart(cafe, cart, true);
    std::cout << '\n' << cafe.name << " cart\n" << summary.items;
    if (summary.total == 0) {
        std::cout << "Your cart is empty.\n";
    }
    std::cout << "Total: PKR " << summary.total << '\n';
    return summary.total != 0;
}

// Use menu item numbers to edit quantities already in the cart.
void editCart(const Cafe& cafe, std::vector<int>& cart) {
    if (!showCart(cafe, cart)) {
        return;
    }
    while (true) {
        std::cout << "Enter an item number to edit, A to clear all, or 0 to go back: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0" || choice.empty()) {
            return;
        }
        if (choice == "A" || choice == "a") {
            std::cout << "Clear the entire cart? (Y/N): ";
            if (std::getline(std::cin, choice) && (choice == "Y" || choice == "y")) {
                cart.assign(cart.size(), 0);
                std::cout << "Cart cleared.\n";
            }
            return;
        }

        int number;
        if (!parsePositiveInteger(choice, number) ||
            static_cast<std::size_t>(number) > cart.size() || cart[number - 1] == 0) {
            std::cout << "Choose a number shown in your cart.\n";
            continue;
        }
        const std::size_t index = number - 1;
        std::cout << cafe.items[index].name << " (currently " << cart[index] << ")\n";
        while (true) {
            std::cout << "New quantity (0 to remove, blank to cancel): ";
            std::string text;
            if (!std::getline(std::cin, text) || text.empty()) {
                return;
            }
            int quantity = 0;
            if (text != "0" && !parsePositiveInteger(text, quantity)) {
                std::cout << "Enter a whole number of 0 or more.\n";
                continue;
            }
            cart[index] = quantity;
            showCart(cafe, cart);
            return;
        }
    }
}

void showPickupEstimate(std::ostream& output, const CartSummary& summary) {
    output << "Estimated pickup: ";
    if (summary.hasPickupEstimate) {
        output << summary.pickupMinutes << " minutes\n";
    } else {
        output << defaultPickupSeconds << " seconds (demo)\n";
    }
}

bool confirm(const std::string& prompt) {
    std::cout << prompt << " (Y/N): ";
    std::string answer;
    return std::getline(std::cin, answer) && (answer == "Y" || answer == "y");
}
