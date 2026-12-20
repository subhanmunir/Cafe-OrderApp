// Assembles the terminal menu workflow from the native data and console modules.

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <cctype>
#include <map>
#include "Storage/storage.h"

void changePassword(const std::string& account);

namespace {
#include "Menu/Catalog.h"
#include "Menu/Cart.h"
#include "Console/Cart.h"
#include "Orders/Receipts.h"
#include "Shared/Clock.h"
#include "Payments/Wallet.h"
#include "Console/Wallet.h"
#include "Orders/Status.h"
#include "Orders/Actions.h"
#include "Console/Orders.h"
#include "Orders/Checkout.h"
#include "Console/Checkout.h"
#include "Menu/Search.h"
#include "Console/Browse.h"
}

// Load the active catalogue before passing control to the signed-in café menu.
bool browseCafeMenu(const std::string& signedInAccount, bool& logout) {
    Cafe cafe;
    if (!loadMenu(cafe)) {
        return false;
    }
    logout = browseCafe(cafe, signedInAccount);
    return true;
}
