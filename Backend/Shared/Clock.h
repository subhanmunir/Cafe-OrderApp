// Converts millisecond timestamps to local display times and reads the current clock.

#pragma once

std::string localDate(long long timestamp) {
    if (timestamp <= 0) {
        return "Date unavailable";
    }
    const std::time_t seconds = static_cast<std::time_t>(timestamp / 1000);
    const std::tm* local = std::localtime(&seconds);
    char text[32];
    if (!local || !std::strftime(text, sizeof(text), "%d %b %Y %H:%M", local)) {
        return "Date unavailable";
    }
    return text;
}

long long currentMilliseconds() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}
