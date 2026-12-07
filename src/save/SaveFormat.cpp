#include "save/SaveFormat.h"

namespace {
    constexpr char kHexDigits[] = "0123456789abcdef";

    // индекс в массиве — код ландшафта в файле; порядок — часть формата, менять нельзя
    constexpr char kTerrainSymbols[] = {'.', '^', '~'};
    constexpr int kTerrainCount = static_cast<int>(sizeof(kTerrainSymbols));
}

namespace SaveFormat {
    std::string checksumToHex(std::uint32_t checksum) {
        // вручную, а не printf: результат не зависит от локали и платформы
        std::string text(8, '0');
        for (int i = 7; i >= 0; --i) {
            text[static_cast<std::size_t>(i)] = kHexDigits[checksum & 0xFu]; // младшие 4 бита — одна цифра
            checksum >>= 4;
        }
        return text;
    }

    std::optional<std::uint32_t> checksumFromHex(const std::string& text) {
        if (text.size() != 8) {
            return std::nullopt;
        }
        std::uint32_t value = 0;
        for (char symbol : text) {
            std::uint32_t digit = 0;
            if (symbol >= '0' && symbol <= '9') {
                digit = static_cast<std::uint32_t>(symbol - '0');
            } else if (symbol >= 'a' && symbol <= 'f') {
                digit = static_cast<std::uint32_t>(symbol - 'a' + 10);
            } else {
                return std::nullopt; // заглавные тоже не принимаем: формат строгий
            }
            value = (value << 4) | digit;
        }
        return value;
    }

    std::optional<int> terrainCode(char symbol) {
        for (int code = 0; code < kTerrainCount; ++code) {
            if (kTerrainSymbols[code] == symbol) {
                return code;
            }
        }
        return std::nullopt;
    }

    std::optional<char> terrainSymbol(int code) {
        if (code < 0 || code >= kTerrainCount) {
            return std::nullopt;
        }
        return kTerrainSymbols[code];
    }
}
