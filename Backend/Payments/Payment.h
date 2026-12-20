// Validates and pays for the current cart with the customer's demo wallet.

#pragma once

std::string payForCart(const std::string& user, const std::string& a) {
    std::vector<int> cart(menu.items.size());
    std::istringstream input(a);
    for (int& n : cart) {
        require((input >> n) && n >= 0, "Invalid quantity.");
        require(input.eof() || input.peek() == ' ', "Separate quantities with spaces.");
    }
    input >> std::ws;
    require(input.eof(), "Cart does not match the menu. Reopen the app.");
    CartSummary summary = summarizeCart(menu, cart);
    require(summary.total > 0, "Add a dish before checking out.");
    // Check balance and stock under the same lock used to publish the paid receipt, which records the debit.
    StorageLock lock;
    require(lock.acquired(), "Wallet busy. Try again.");
    Kitchen kitchen;
    long long balance;
    require(calculateWalletBalance(user, kitchen.orders, balance), "Wallet unavailable. Try again.");
    require(summary.total <= balance, "Your wallet balance is too low. Adjust your cart.");
    std::string number;
    const auto times = kitchen.checkCart(cart);
    require(saveOrder(menu, summary, user, number, times), "Could not save your order.");
    return number;
}
