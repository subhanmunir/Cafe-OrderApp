// Summarizes menu-aligned quantities as receipt lines and a total in rupees.

#pragma once

CartSummary summarizeCart(const Cafe& cafe, const std::vector<int>& cart) {
    CartSummary summary;
    std::ostringstream items;
    for (std::size_t index = 0; index < cart.size(); ++index) {
        const int quantity = cart[index];
        if (quantity == 0) {
            continue;
        }

        const MenuItem& item = cafe.items[index];
        const long long subtotal = static_cast<long long>(item.price) * quantity;
        items << item.name << " x " << quantity << " - PKR " << subtotal << '\n';
        summary.total += subtotal;
    }
    summary.items = items.str();
    return summary;
}
