// Publishes a paid terminal receipt with the estimated pickup and timed demo settings.

#pragma once

bool saveOrder(const Cafe& cafe, const CartSummary& summary, const std::string& account,
               std::string& orderNumber, const std::vector<int>& times = {}) {
    const auto timestamp = currentMilliseconds();
    std::string orderDirectory;
    // Creating the directory reserves the order number across running copies of the app.
    for (unsigned int suffix = 1; ; ++suffix) {
        std::ostringstream number;
        number << timestamp << '-' << suffix;
        orderNumber = number.str();
        orderDirectory = std::string(ordersDirectory) + '/' + orderNumber;
        if (createDirectory(orderDirectory.c_str()) == 0) {
            break;
        }
        if (errno != EEXIST) {
            return false;
        }
    }

    const std::string temporaryPath = orderDirectory + "/order.tmp";
    const std::string orderPath = orderDirectory + "/order.txt";
    std::ofstream order(temporaryPath);
    order << "Order: " << orderNumber << '\n'
          << "Status: Pending\n"
          << "Cafe: " << cafe.name << '\n'
          << "Customer: " << account << '\n'
          << totalLabel << summary.total << '\n'
          << "Payment: " << demoPayment << '\n';
    if (times.empty()) {
        const long long demoSeconds = summary.hasPickupEstimate
            ? summary.pickupMinutes * 60 : defaultPickupSeconds;
        order << "Demo pickup seconds: " << demoSeconds << '\n';
        showPickupEstimate(order, summary);
    } else {
        order << "Item minutes:";
        for (int minutes : times) order << ' ' << minutes;
        order << "\nEstimated pickup: " << *std::max_element(times.begin(), times.end()) << " minutes\n";
    }
    order << "Items:\n" << summary.items;
    order.close();

    // The staff queue can read order.txt once the complete record has been published.
    if (order && std::rename(temporaryPath.c_str(), orderPath.c_str()) == 0) {
        return true;
    }
    std::remove(temporaryPath.c_str());
#ifdef _WIN32
    _rmdir(orderDirectory.c_str());
#else
    rmdir(orderDirectory.c_str());
#endif
    return false;
}
