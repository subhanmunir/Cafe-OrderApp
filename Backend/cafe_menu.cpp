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
