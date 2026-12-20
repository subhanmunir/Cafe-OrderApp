// Assembles the native menu, wallet, and order modules for the desktop bridge.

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
#include <utility>

#include <cctype>
#include <map>
#include "Storage/storage.h"

// Include implementation headers in the order their dependencies are defined.
namespace {
#include "Menu/Catalog.h"
#include "Menu/Cart.h"
#include "Orders/Receipts.h"
#include "Shared/Clock.h"
#include "Payments/Wallet.h"
#include "Orders/Status.h"
#include "Orders/Actions.h"
#include "Orders/Checkout.h"
#include "Menu/Search.h"
}
