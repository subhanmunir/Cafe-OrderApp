#pragma once

std::string payForCart(const std::string& user, const std::string& a) {
    StorageLock lock;
    long long balance;
    require(lock.acquired() && readWalletBalance(user, balance), "Wallet busy or unavailable. Try again.");
    std::vector<int> cart(menu.items.size());
    std::istringstream input(a);
    for (int& n : cart) require((input >> n) && n >= 0, "Invalid quantity.");
    CartSummary summary = summarizeCart(menu, cart);
    require(summary.total > 0 && summary.total <= balance, "Your wallet balance is too low. Adjust your cart.");
    std::string number;
    const auto times = Kitchen().checkCart(cart);
    require(saveOrder(menu, summary, user, number, times), "Could not save your order.");
    return number;
}
