// Validates customer credentials and contact profiles, then associates the account with the current session.

#pragma once

void authenticate(Session& session, bool signup, bool student, std::string id, const std::string& password) {
    require(!id.empty() && password.find_first_not_of(' ') != std::string::npos,
            "Fill in both fields.");
    std::string legacy;
    if (student) {
        require(id.size() >= 6 && id.find_first_not_of("0123456789") == std::string::npos,
                "Your CMS ID needs at least 6 digits.");
    } else {
        require(hasEmailFormat(id), "Enter a valid email address.");
        legacy = "non-student " + id;
        id = lowerCase(id);
    }
    std::string key = (student ? "student " : "non-student email ") + id;
    StorageLock lock(true);
    require(lock.acquired(), "Accounts are busy. Try again.");
    std::string saved, old;
    bool exists = findAccount(key, saved);
    // Look up the original visitor key so accounts created before email normalization can still sign in.
    bool hasLegacy = !legacy.empty() && findAccount(legacy, old);
    if (signup) {
        require(!exists && !hasLegacy, "This account already exists. Sign in instead.");
        require(storePassword(key, password), "Could not save your account.");
    } else if (!exists || password != saved) {
        require(hasLegacy && old == password, "Check your sign-in details and try again.");
        key = legacy;
    }
    session.user = key;
}

// Normalize phone numbers for storage and lookup by removing accepted formatting characters.
std::string phoneDigits(const std::string& input) {
    std::string digits;
    for (std::size_t i = 0; i < input.size(); ++i) {
        const char ch = input[i];
        if (i == 0 && ch == '+') continue;
        if (ch >= '0' && ch <= '9') digits += ch;
        else if (ch != '-' && ch != ' ' && ch != '(' && ch != ')') return "";
    }
    return digits.size() >= 7 && digits.size() <= 15 ? digits : "";
}

std::vector<std::string> fieldsOf(const std::string& data) {
    std::vector<std::string> fields;
    std::istringstream stream(data);
    std::string field;
    while (std::getline(stream, field, '\t')) fields.push_back(field);
    return fields;
}

std::string customerContact(Session& session, const std::string& action, const std::string& role,
                            const std::string& input, const std::string& password) {
    StorageLock lock(true);
    std::vector<std::string> records;
    require(lock.acquired() && readLines(accountsFile, records) && records.size() % 2 == 0,
            "Could not open accounts. Please try again.");
    const bool registering = action == "registerprofile";
    const auto fields = fieldsOf(input);
    std::string email, phone, name, cms;
    if (registering) {
        require(role == "student" || role == "visitor", "Choose Student or Non-student.");
        require(fields.size() == (role == "student" ? 4u : 3u) && input.find_first_of("\r\n") == std::string::npos,
                "Enter your contact and account details.");
        email = lowerCase(fields[0]);
        phone = phoneDigits(fields[1]);
        name = fields[2];
        require(hasEmailFormat(email) && email.substr(email.find('@')) == "@gmail.com",
                "Enter a Gmail address.");
        require(!phone.empty() && name.find_first_not_of(' ') != std::string::npos,
                "Enter your phone number and name.");
        if (role == "student") {
            cms = fields[3];
            require(cms.size() >= 6 && cms.find_first_not_of("0123456789") == std::string::npos,
                    "Your CMS ID needs at least 6 digits.");
        }
    } else {
        email = lowerCase(input);
        phone = phoneDigits(input);
    }
    std::string requested = role == "student" ? "student " + cms : "non-student email " + email;
    std::string account;
    bool hasProfile = false;
    for (std::size_t i = 0; i < records.size(); i += 2) {
        const auto& key = records[i];
        if (key.compare(0, 8, "profile ") == 0) {
            const auto profile = fieldsOf(records[i + 1]);
            if (profile.size() < 2) continue;
            if (key.substr(8) == requested) hasProfile = true;
            if (profile[0] == email || (!phone.empty() && profile[1] == phone)) {
                require(!registering, "That Gmail address or phone number is already registered.");
                account = key.substr(8);
                break;
            }
        } else if ((key.compare(0, 18, "non-student email ") == 0 && lowerCase(key.substr(18)) == email) ||
                   (key.compare(0, 12, "non-student ") == 0 && lowerCase(key.substr(12)) == email)) {
            require(!registering || role != "student", "That Gmail address is already registered.");
            account = key;
        }
    }
    if (registering) {
        require(!hasProfile && requested != demoStudentKey, "This account already exists. Sign in instead.");
        if (account.empty()) account = requested;
        std::string saved;
        require(password.find_first_not_of(' ') != std::string::npos &&
                password.find_first_of("\r\n") == std::string::npos, "Enter a password.");
        if (findAccount(account, saved)) {
            require(saved == password, "Use your existing password to add contact details to this account.");
        } else {
            records.push_back(account);
            records.push_back(password);
        }
        // Store contact data as a separate record tied to the existing account key.
        records.push_back("profile " + account);
        records.push_back(email + '\t' + phone + '\t' + name);
        require(saveLines(accountsFile, records), "Could not save your account.");
    } else {
        if (account.empty() && email == "student@demo.invalid") account = demoStudentKey;
        std::string saved;
        require(!account.empty() && findAccount(account, saved) && saved == password,
                "Check your email or phone number and password.");
    }
    session.user = account;
    session.counter = 0;
    return account.compare(0, 8, "student ") == 0 ? "student" : "visitor";
}
