#include "logging/JsonFormatter.h"
#include <sstream> // std::ostringstream
#include "util/JsonEscape.h"

std::string JsonFormatter::format(const LogEvent& event) const {
    std::ostringstream out;
    out << "{\"timestamp\":" << jsonString(event.timestamp())
        << ",\"level\":" << jsonString(toString(event.level()))
        << ",\"source\":" << jsonString(event.source())
        << ",\"message\":" << jsonString(event.message()) << "}";
    return out.str();
}
