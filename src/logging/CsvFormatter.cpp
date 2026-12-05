#include "logging/CsvFormatter.h"
#include <algorithm> // std::replace
#include <sstream>   // std::ostringstream

namespace {
    // поле не должно содержать разделитель и переводы строк — иначе сломается разбор
    std::string csvField(std::string text) {
        std::replace(text.begin(), text.end(), CsvFormatter::kSeparator, ' ');
        std::replace(text.begin(), text.end(), '\n', ' ');
        std::replace(text.begin(), text.end(), '\r', ' ');
        return text;
    }
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::string time = event.timestamp();
    std::replace(time.begin(), time.end(), 'T', ' ');

    std::ostringstream out;
    out << csvField(time) << kSeparator << toString(event.level()) << kSeparator << csvField(event.source())
        << kSeparator << csvField(event.message());
    return out.str();
}
