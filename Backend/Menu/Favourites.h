// Stores favourites by account, café, and dish name so changes in menu numbering preserve saved dishes.

#pragma once

std::string favouriteItems(const std::string& user, const std::string& action, const std::string& a, const std::string& b) {
    std::ostringstream out;
    StorageLock lock;
    std::vector<std::string> lines;
    require(lock.acquired() && readLines(favouriteFile, lines), "Could not open favourites.");
    const auto prefix = user + '\t' + menu.name + '\t';
    if (action == "star") {
        require(b == "yes" || b == "no", "Choose whether to save this favourite.");
        const auto key = prefix + menu.items.at(positive(a) - 1).name;
        lines.erase(std::remove(lines.begin(), lines.end(), key), lines.end());
        if (b == "yes") lines.push_back(key);
        require(saveLines(favouriteFile, lines), "Could not save favourites.");
    }
    for (const auto& line : lines)
        if (line.find(prefix) == 0) out << line.substr(prefix.size()) << '\n';
    return out.str();
}
