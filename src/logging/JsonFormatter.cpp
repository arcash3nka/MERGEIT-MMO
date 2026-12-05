#include "logging/JsonFormatter.h"
#include <cstdio>  // std::snprintf
#include <sstream> // std::ostringstream

namespace {
    // сериализация строки в JSON (RFC 8259):
    // " и \ экранируются обратным слешем, управляющие символы (< 0x20) — \n, \t ... или \u00XX
    // байты UTF-8 (кириллица) остаются как есть: JSON-файл — это текст в UTF-8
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
}

std::string JsonFormatter::format(const LogEvent& event) const {
    std::ostringstream out;
    out << "{\"timestamp\":" << jsonString(event.timestamp())
        << ",\"level\":" << jsonString(toString(event.level()))
        << ",\"source\":" << jsonString(event.source())
        << ",\"message\":" << jsonString(event.message()) << "}";
    return out.str();
}
