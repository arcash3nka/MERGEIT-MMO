#pragma once
#include <istream>
#include <string>
#include <string_view>

// проверка файла сохранения ДО разбора Json
// методы читают поток по порядку: сигнатура -> версия контрольная -> сумма
class FileValidator {
public:
    // открыть файл и проверить его целиком
    static bool validate(const std::string& fileName);

    // проверить уже открытый поток целиком и вернуть проверенное тело
    static std::string validateStream(std::istream& in);

    static void validateSignature(std::istream& in); // строка 1: GAME_SAVE_V1
    static void validateVersion(std::istream& in); // строка 2: version <N>, N == поддерживаемой

    static std::string validateChecksum(std::istream& in); // строка 3: crc32 <hex>; читает тело, сверяет, возвращает его

private:
    // одна строка заголовка
    static std::string readHeaderLine(std::istream& in, std::string_view what);
    // строка вида "<key> <value>" -> value
    static std::string valueAfterKey(const std::string& line, std::string_view key);
};
