// Reviews the terminal cart and saves a paid order after confirmation and a wallet check.

#pragma once

void checkout(const Cafe& cafe, std::vector<int>& cart, const std::string& account) {
    const CartSummary summary = summarizeCart(cafe, cart);
    std::cout << '\n' << cafe.name << " checkout preview\n";
    if (summary.total == 0) {
        std::cout << "Your cart is empty.\nAdd an item before checking out.\n";
        return;
    }

    long long balance;
    if (!readWalletBalance(account, balance)) {
        std::cout << "Could not read the demo wallet. Your cart is still available.\n";
        return;
    }
    std::cout << summary.items << totalLabel << summary.total << '\n'
              << "Demo wallet balance: PKR " << balance << '\n';
    showPickupEstimate(std::cout, summary);
    while (true) {
        std::cout << "1. Pay with demo wallet and confirm order\n"
                  << "E. Edit cart\n0. Back to menu\nChoose an option: ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            return;
        }
        if (choice == "E" || choice == "e") {
            editCart(cafe, cart);
            return;
        }
        if (choice != "1") {
            std::cout << "Please enter 1, E, or 0.\n";
            continue;
        }

        const StorageLock lock;
        if (!lock.acquired() || !readWalletBalance(account, balance)) {
            std::cout << "Could not access the demo wallet. Your cart is still available.\n";
            return;
        }
        if (summary.total > balance) {
            std::cout << "Insufficient demo wallet balance (PKR " << balance
                      << "). Press W to recharge or E to edit your cart.\n";
            return;
        }
        // The paid order serves as the debit, so a failed save leaves the balance intact.
        std::string orderNumber;
        if (!saveOrder(cafe, summary, account, orderNumber)) {
            std::cout << "Could not save the order. Your cart is still available.\n";
            return;
        }
        cart.assign(cafe.items.size(), 0);
        std::cout << "Order confirmed. Order number: " << orderNumber << '\n'
                  << "Demo wallet balance: PKR " << balance - summary.total << '\n'
                  << "Press O to track pickup in My orders.\n";
        return;
    }
}
