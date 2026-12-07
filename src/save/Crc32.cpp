#include "save/Crc32.h"
#include <array>

namespace {
    constexpr std::uint32_t kPolynomial = 0xEDB88320u;

    // таблица: CRC для каждого из 256 возможных байтов
    // constexpr: таблицу считает компилятор при сборке — в программу она попадает готовой
    constexpr std::array<std::uint32_t, 256> makeTable() {
        std::array<std::uint32_t, 256> table{};
        for (std::uint32_t byte = 0; byte < 256; ++byte) {
            std::uint32_t crc = byte;
            // деление «в столбик» по одному биту: младший бит 1 — вычитаем (XOR) полином
            for (int bit = 0; bit < 8; ++bit) {
                crc = (crc & 1u) ? (crc >> 1) ^ kPolynomial : crc >> 1;
            }
            table[byte] = crc;
        }
        return table;
    }

    constexpr std::array<std::uint32_t, 256> kTable = makeTable();

    // проверка при компиляции: значения из стандартной таблицы CRC-32
    // ошибка в формуле выше — и проект просто не соберётся
    static_assert(kTable[1] == 0x77073096u, "CRC-32: неверная таблица");
    static_assert(kTable[255] == 0x2D02EF8Du, "CRC-32: неверная таблица");
}

std::uint32_t crc32(std::string_view bytes) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (char symbol : bytes) {
        // unsigned char: байт как число 0..255, без знака
        crc = kTable[(crc ^ static_cast<unsigned char>(symbol)) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}
