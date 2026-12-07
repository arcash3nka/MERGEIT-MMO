#pragma once
#include <cstddef> // std::size_t
#include <cstdint> // std::uint32_t
#include <optional>
#include <string>
#include <string_view>

// формат файла сохранения — единственное место, где он описан
// контрольная сумма — CRC-32 (save/Crc32.h) по байтам тела ровно в том виде, как они лежат в файле
namespace SaveFormat {
    // inline constexpr (C++17): одна константа на всю программу, а не копия в каждом .cpp
    inline constexpr std::string_view kSignature = "GAME_SAVE_V1";
    inline constexpr int kVersion = 1;
    inline constexpr std::string_view kVersionKey = "version";
    inline constexpr std::string_view kChecksumKey = "crc32";
    inline constexpr std::size_t kHeaderLines = 3; // строк заголовка до тела

    // лимиты: файл недоверенный, огромный или «раздутый» файл не должен положить программу
    inline constexpr std::size_t kMaxHeaderLine = 64; // длиннее — это не наш заголовок
    inline constexpr std::size_t kMaxBodySize = 8 * 1024 * 1024; // 8 МиБ; карта 256x256 — около 200 КиБ
    inline constexpr int kMaxMapSide = 256; // ширина и высота карты

    // CRC-32 <-> ровно 8 шестнадцатеричных цифр в нижнем регистре
    // nullopt — запись не по формату (не 8 символов, заглавные буквы, не цифры)
    std::string checksumToHex(std::uint32_t checksum);
    std::optional<std::uint32_t> checksumFromHex(const std::string& text);

    // код ландшафта в MapData: 0 — равнина '.', 1 — лес '^', 2 — болото '~'
    // символы — те же, что в раскладке TerrainMap; nullopt — такого символа или кода нет
    std::optional<int> terrainCode(char symbol);
    std::optional<char> terrainSymbol(int code);
}
