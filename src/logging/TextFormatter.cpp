#include "logging/TextFormatter.h"
#include <algorithm> // std::replace
#include <sstream>   // std::ostringstream

namespace {
    std::string oneLine(std::string text) {
        std::replace(text.begin(), text.end(), '\n', ' ');
        std::replace(text.begin(), text.end(), '\r', ' ');
        return text;
    }
}

std::string TextFormatter::format(const LogEvent& event) const {
    std::string time = event.timestamp();
    std::replace(time.begin(), time.end(), 'T', ' ');

    std::ostringstream out;
    out << "[" << time << "] [" << toString(event.level()) << "] [" << oneLine(event.source()) << "] "
        << oneLine(event.message());
    return out.str();
}
