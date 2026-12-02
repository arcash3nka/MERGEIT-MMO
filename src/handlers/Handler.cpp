#include "handlers/Handler.h"
#include <charconv>     // std::from_chars — разбор числа без исключений и без «12abc» -> 12
#include <system_error> // std::errc
#include <utility>      // std::move
#include "handlers/CommandError.h"

Handler& Handler::setNext(std::unique_ptr<Handler> next) {
    next_ = std::move(next);
    return *next_;
}

std::unique_ptr<Command> Handler::handle(const Words& words) const {
    if (!words.empty() && words[0] == keyword()) {
        return parse(words); // моя команда: разбираю сам, дальше не передаю
    }
    if (next_) {
        return next_->handle(words); // не моя — следующему
    }
    return nullptr; // конец цепочки: команду не узнал никто
}

void Handler::collectUsage(std::vector<std::string>& lines) const {
    lines.push_back(usage());
    if (next_) {
        next_->collectUsage(lines);
    }
}

void Handler::expectSize(const Words& words, std::size_t size) const {
    if (words.size() != size) {
        throw CommandError("неверный формат, нужно: " + usage());
    }
}

void Handler::expectWord(const Words& words, std::size_t index, const std::string& word) const {
    if (index >= words.size() || words[index] != word) {
        throw CommandError("неверный формат, нужно: " + usage());
    }
}

int Handler::parseNumber(const std::string& text, const std::string& what) {
    int value = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    // from_chars разбирает сколько сможет; проверяем, что разобрана ВСЯ строка
    std::from_chars_result result = std::from_chars(begin, end, value);
    if (result.ec == std::errc::result_out_of_range) {
        throw CommandError(what + ": слишком большое число «" + text + "»");
    }
    if (result.ec != std::errc() || result.ptr != end) {
        throw CommandError(what + ": ожидалось целое число, а не «" + text + "»");
    }
    return value;
}

Cell Handler::parseCell(const std::string& text) {
    std::size_t comma = text.find(',');
    if (comma == std::string::npos || text.find(',', comma + 1) != std::string::npos) {
        throw CommandError("координаты пишутся как x,y — а не «" + text + "»");
    }
    int x = parseNumber(text.substr(0, comma), "x");
    int y = parseNumber(text.substr(comma + 1), "y");
    return Cell{x, y};
}

UnitType Handler::parseUnitType(const std::string& text) {
    std::optional<UnitType> type = unitTypeFromId(text);
    if (!type) {
        std::string known;
        for (const UnitTypeInfo& info : allUnitTypes()) {
            known += (known.empty() ? "" : ", ") + info.id;
        }
        throw CommandError("нет типа юнита «" + text + "»; есть: " + known);
    }
    return *type;
}

BuildingType Handler::parseBuildingType(const std::string& text) {
    std::optional<BuildingType> type = buildingTypeFromId(text);
    if (!type) {
        std::string known;
        for (const BuildingInfo& info : allBuildingTypes()) {
            known += (known.empty() ? "" : ", ") + info.id;
        }
        throw CommandError("нет здания «" + text + "»; есть: " + known);
    }
    return *type;
}

Technology Handler::parseTechnology(const std::string& text) {
    std::optional<Technology> technology = technologyFromId(text);
    if (!technology) {
        std::string known;
        for (const TechnologyInfo& info : allTechnologies()) {
            known += (known.empty() ? "" : ", ") + info.id;
        }
        throw CommandError("нет технологии «" + text + "»; есть: " + known);
    }
    return *technology;
}
