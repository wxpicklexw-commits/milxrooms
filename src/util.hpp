#pragma once
#include <algorithm>
#include <cstdio>
#include <string>

// Shared hh:mm:ss formatter for the HUD, the menu clock and the win screen.
inline std::string clockString(float seconds) {
    char buf[32];
    int t = std::max(0, (int)seconds);
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t / 3600, (t / 60) % 60, t % 60);
    return std::string(buf);
}
