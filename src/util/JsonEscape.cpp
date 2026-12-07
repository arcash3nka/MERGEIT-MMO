#include "util/JsonEscape.h"
#include <cstdio> // std::snprintf

std::string jsonString(const std::string& text) {
    std::string result = "\"";
    for (char c : text) {
        switch (c) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: {
                // unsigned char: у char может быть знак, и байты UTF-8 (>= 0x80) стали бы отрицательными
                if (static_cast<unsigned char>(c) < 0x20) {
                    char code[8];
                    std::snprintf(code, sizeof(code), "\\u%04x", static_cast<unsigned char>(c));
                    result += code;
                } else {
                    result += c;
                }
                break;
            }
        }
    }
    result += "\"";
    return result;
}
