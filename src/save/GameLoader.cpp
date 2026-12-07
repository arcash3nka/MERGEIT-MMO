#include "save/GameLoader.h"
#include <fstream>
#include "json/JsonParser.h"
#include "save/FileValidator.h"
#include "save/MementoSerializer.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"

namespace {
    // проверенное тело -> файл закрыт уже здесь: дальше работаем только с байтами в памяти
    std::string readVerifiedBody(const std::string& fileName) {
        if (fileName.empty()) {
            throw SaveError("не указано имя файла");
        }
        std::ifstream in(fileName, std::ios::binary); // RAII: закроется и при исключении
        if (!in) {
            throw SaveError("не удалось открыть файл «" + fileName + "»");
        }
        return FileValidator::validateStream(in);
    }

    JsonValue parseBody(const std::string& body) {
        try {
            return JsonParser::parse(body);
        } catch (const JsonParseError& error) {
            // CRC сошёлся, а JSON битый — файл записан не нашей программой
            // номер строки парсер считает от начала тела; в файле перед телом ещё строки заголовка
            throw SaveError(std::string(error.what()) + " (в файле — строка "
                            + std::to_string(error.line() + SaveFormat::kHeaderLines) + ")");
        }
    }
}

GameMemento GameLoader::load(const std::string& fileName) {
    const std::string body = readVerifiedBody(fileName);
    const JsonValue json = parseBody(body);
    return MementoSerializer::mementoFromJson(json);
}
