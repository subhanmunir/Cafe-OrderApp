// Calculates terminal cart totals, receipt lines, and pickup estimates from menu-aligned quantities.

#pragma once

CartSummary summarizeCart(const Cafe& cafe, const std::vector<int>& cart,
                          bool showItemNumbers = false) {
    CartSummary summary;
    std::ostringstream items;
    for (std::size_t index = 0; index < cart.size(); ++index) {
        const int quantity = cart[index];
        if (quantity == 0) {
            continue;
        }

        const MenuItem& item = cafe.items[index];
        const long long subtotal = static_cast<long long>(item.price) * quantity;
        if (showItemNumbers) {
            items << index + 1 << ". ";
        }
        items << item.name << " x " << quantity << " - PKR " << subtotal << '\n';
        summary.total += subtotal;
        // Add prep time for each portion and mark the estimate incomplete if a dish has no time.
        summary.pickupMinutes += static_cast<long long>(item.prepMinutes) * quantity;
        summary.hasPickupEstimate = summary.hasPickupEstimate && item.prepMinutes > 0;
    }
    summary.items = items.str();
    return summary;
}
