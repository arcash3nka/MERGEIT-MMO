#include "save/FileValidator.h"
#include <charconv> // std::from_chars
#include <cstdint>
#include <fstream>
#include <optional>
#include <system_error> // std::errc
#include "save/Crc32.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"

bool FileValidator::validate(const std::string& fileName) {
    std::ifstream in(fileName, std::ios::binary); // RAII: закроется при выходе, в том числе по исключению
    if (!in) {
        return false;
    }
    try {
        validateStream(in);
        return true;
    } catch (const SaveError&) {
        return false;
    }
}

std::string FileValidator::validateStream(std::istream& in) {
    validateSignature(in);
    validateVersion(in);
    return validateChecksum(in);
}

void FileValidator::validateSignature(std::istream& in) {
    const std::string line = readHeaderLine(in, "сигнатура");
    if (line == SaveFormat::kSignature) {
        return;
    }
    // частая причина — файл пересохранён в Windows-редакторе с переводами строк CRLF
    if (!line.empty() && line.back() == '\r') {
        throw SaveError("переводы строк CRLF: файл сохранения должен быть с LF");
    }
    throw SaveError("это не файл сохранения: первая строка должна быть «" + std::string(SaveFormat::kSignature) + "»");
}

void FileValidator::validateVersion(std::istream& in) {
    const std::string value = valueAfterKey(readHeaderLine(in, "версия"), SaveFormat::kVersionKey);
    int version = 0;
    // from_chars: без исключений и без локали; ptr должен дойти до конца — «1abc» не число
    const char* end = value.data() + value.size();
    auto [ptr, error] = std::from_chars(value.data(), end, version);
    if (value.empty() || error != std::errc() || ptr != end) {
        throw SaveError("версия формата должна быть целым числом");
    }
    if (version != SaveFormat::kVersion) {
        throw SaveError("версия формата " + std::to_string(version) + " не поддерживается (поддерживается "
                        + std::to_string(SaveFormat::kVersion) + ")");
    }
}

std::string FileValidator::validateChecksum(std::istream& in) {
    const std::string value = valueAfterKey(readHeaderLine(in, "контрольная сумма"), SaveFormat::kChecksumKey);
    std::optional<std::uint32_t> expected = SaveFormat::checksumFromHex(value);
    if (!expected) {
        throw SaveError("контрольная сумма должна быть 8 шестнадцатеричными цифрами в нижнем регистре");
    }

    // тело — всё до конца файла, кусками и с лимитом: огромный файл не съест память
    std::string body;
    char buffer[4096];
    while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0) { // gcount — последний неполный кусок
        body.append(buffer, static_cast<std::size_t>(in.gcount()));
        if (body.size() > SaveFormat::kMaxBodySize) {
            throw SaveError("файл больше допустимого размера");
        }
    }
    if (in.bad()) {
        throw SaveError("ошибка чтения файла");
    }
    if (body.empty()) {
        throw SaveError("в файле нет данных после заголовка");
    }

    const std::uint32_t actual = crc32(body);
    if (actual != *expected) {
        throw SaveError("контрольная сумма не совпадает (в файле " + value + ", по данным "
                        + SaveFormat::checksumToHex(actual) + "): файл повреждён или изменён");
    }
    return body;
}

std::string FileValidator::readHeaderLine(std::istream& in, std::string_view what) {
    std::string line;
    char symbol = 0;
    while (in.get(symbol)) {
        if (symbol == '\n') {
            return line;
        }
        if (line.size() == SaveFormat::kMaxHeaderLine) {
            throw SaveError("заголовок («" + std::string(what) + "»): строка слишком длинная");
        }
        line += symbol;
    }
    if (in.bad()) {
        throw SaveError("ошибка чтения файла");
    }
    throw SaveError("файл оборвался: нет строки заголовка («" + std::string(what) + "»)");
}

std::string FileValidator::valueAfterKey(const std::string& line, std::string_view key) {
    // ровно «key», один пробел и значение: «version 1», «crc32 0a1b2c3d»
    const std::size_t prefix = key.size() + 1;
    if (line.size() <= prefix || line.compare(0, key.size(), key) != 0 || line[key.size()] != ' ') {
        throw SaveError("строка заголовка должна иметь вид «" + std::string(key) + " <значение>»");
    }
    return line.substr(prefix);
}
