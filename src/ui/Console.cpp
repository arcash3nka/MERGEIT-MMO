#include "ui/Console.h"
#include <algorithm> // std::max
#include <iostream>
#include "game/GameMediator.h"
#include "game/ActionResult.h"

namespace {
    // ===== цвета ANSI =====
    // текст: 30–37 обычные, 90–97 яркие; фон: 40–47; 1 — жирный
    const std::string kGray = "90";
    const std::string kInfantry = "1;91"; // ярко-красный
    const std::string kArcher = "1;93";   // ярко-жёлтый
    const std::string kCavalry = "1;96";  // ярко-голубой

    const std::string kForestBg = "42";   // зелёный фон
    const std::string kSwampBg = "44";    // синий фон
    const std::string kObjectBg = "100";  // серый фон — у всех объектов
    const std::string kBase = "1;97;45";  // белый на фиолетовом
    const std::string kBuilding = "1;30;43"; // чёрный на жёлтом — здания базы (ЛР3)

    std::string categoryColor(const Unit& unit) {
        switch (unit.category()) {
            case UnitCategory::Infantry: return kInfantry;
            case UnitCategory::Archer: return kArcher;
            case UnitCategory::Cavalry: return kCavalry;
        }
        return kGray;
    }

    // фон клетки — по ландшафту: так видно, на чём стоит юнит
    std::string terrainBackground(char terrain) {
        if (terrain == '^') {
            return kForestBg;
        }
        if (terrain == '~') {
            return kSwampBg;
        }
        return "";
    }

    std::string objectColor(char symbol) {
        switch (symbol) {
            case '$': return "1;93"; // сундук — жёлтый
            case 'x': return "1;91"; // ловушка — красный
            case 'A': return "1;95"; // алтарь — фиолетовый
            case '+': return "1;92"; // источник — зелёный
        }
        return "1;97";
    }

    // одна клетка — 3 символа: пробел, значок, пробел
    std::string cell(char symbol, const std::string& codes) {
        return ui::paint(std::string(" ") + symbol + " ", codes);
    }

    std::string withBackground(const std::string& background, const std::string& codes) {
        return background.empty() ? codes : background + ";" + codes;
    }

    std::string cellAt(const GameMediator& world, int x, int y) {
        const Base& base = world.base();
        const Unit* unit = world.field().getUnit(x, y);
        const NeutralObject* object = world.map().getNeutralObjectAt(x, y);
        char terrain = world.map().terrainAt(x, y).symbol();
        std::string background = terrainBackground(terrain);

        if (x == base.x() && y == base.y()) {
            return cell('#', kBase);
        }
        for (const Building& building : base.buildings()) {
            if (building.x() == x && building.y() == y) {
                return cell(building.info().symbol, kBuilding);
            }
        }
        if (unit) {
            return cell(unit->getType()[0], withBackground(background, categoryColor(*unit)));
        }
        if (object && object->isActive()) {
            return cell(object->symbol(), kObjectBg + ";" + objectColor(object->symbol()));
        }
        if (terrain == '^') {
            return cell(terrain, withBackground(background, "30")); // чёрный на зелёном
        }
        if (terrain == '~') {
            return cell(terrain, withBackground(background, "96")); // голубой на синем
        }
        return cell(terrain, kGray);
    }

    // номер колонки шириной ровно в одну клетку (3 символа)
    std::string columnLabel(int x) {
        std::string number = std::to_string(x);
        return (number.size() == 1 ? " " : "") + number + " ";
    }

    // строка с номерами колонок над картой
    std::string gridHeader(int width) {
        std::string header = "    ";
        for (int x = 0; x < width; ++x) {
            header += columnLabel(x);
        }
        return ui::paint(header, kGray);
    }

    // номер строки слева от карты
    std::string rowLabel(int y) {
        return ui::paint(columnLabel(y) + " ", kGray);
    }

    // одна строка списка юнитов; place — где стоит (координаты, для ЛР2 ещё и клетка)
    // колонки выравниваем padRight, чтобы числа стояли друг под другом
    std::string unitLine(const Unit& unit, const std::string& place) {
        std::string line = "  " + ui::padRight("#" + std::to_string(unit.id()), 4) + ui::unitSymbol(unit) + " "
                         + ui::padRight(unit.getType(), 13) + ui::padRight(place, 17)
                         + "hp " + ui::padRight(std::to_string(unit.health()) + "/" + std::to_string(unit.maxHealth()), 9)
                         + "броня " + std::to_string(unit.armor());
                // в скобках — всё, что сверху базового значения: алтарь + исследования
        int armorBonus = unit.armorBonus() + unit.upgradeArmor();
        if (armorBonus > 0) {
            line += " (+" + std::to_string(armorBonus) + ")";
        }
        line += "  атака " + std::to_string(unit.attackPower());
        int attackBonus = unit.attackBonus() + unit.upgradeAttack();
        if (attackBonus > 0) {
            line += " (+" + std::to_string(attackBonus) + ")";
        }
        line += "  скорость " + std::to_string(unit.speed());
        if (!unit.isAlive()) {
            line += "  " + ui::paint("погиб", "1;91");
        }
        return line;
    }

    std::string point(int x, int y) {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }

    // строка цветов категорий: буква юнита — первая буква вида, цвет — категория
    std::string categoryLegend() {
        return ui::paint("пехота", kInfantry) + "  " + ui::paint("лучники", kArcher) + "  "
             + ui::paint("конница", kCavalry);
    }
}

namespace ui {

void clearScreen() {
    // 2J — очистить экран, H — курсор в начало
    std::cout << "\033[2J\033[H";
}

int visibleWidth(const std::string& text) {
    int width = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        // ANSI-код: от ESC до буквы 'm' на экране не виден
        if (c == '\033') {
            while (i < text.size() && text[i] != 'm') {
                ++i;
            }
            continue;
        }
        // байты вида 10xxxxxx — продолжение символа UTF-8, их не считаем
        if ((c & 0xC0) != 0x80) {
            ++width;
        }
    }
    return width;
}

std::string padRight(const std::string& text, int width) {
    int spaces = std::max(0, width - visibleWidth(text));
    return text + std::string(spaces, ' ');
}

std::string paint(const std::string& text, const std::string& codes) {
    return "\033[" + codes + "m" + text + "\033[0m";
}

std::vector<std::string> wrap(const std::string& text, int width) {
    std::vector<std::string> lines;
    std::istringstream paragraphs(text);
    std::string paragraph;
    // сначала режем по '\n', потом каждый абзац — по словам
    while (std::getline(paragraphs, paragraph)) {
        std::istringstream words(paragraph);
        std::string word;
        std::string line;
        while (words >> word) {
            if (!line.empty() && visibleWidth(line) + 1 + visibleWidth(word) > width) {
                lines.push_back(line);
                line.clear();
            }
            line += (line.empty() ? "" : " ") + word;
        }
        lines.push_back(line); // пустой абзац даёт пустую строку — это отступ
    }
    return lines;
}

std::string rule(const std::string& title, int width) {
    std::string line = title.empty() ? "" : "── " + title + " ";
    // "─" занимает 3 байта, поэтому добавляем по одному, считая видимую ширину
    while (visibleWidth(line) < width) {
        line += "─";
    }
    return paint(line, kGray);
}

std::vector<std::string> sideBySide(const std::vector<std::string>& left,
                                    const std::vector<std::string>& right, int gap) {
    int leftWidth = 0;
    for (const std::string& line : left) {
        leftWidth = std::max(leftWidth, visibleWidth(line));
    }
    std::vector<std::string> lines;
    std::size_t rows = std::max(left.size(), right.size());
    for (std::size_t i = 0; i < rows; ++i) {
        std::string leftPart = i < left.size() ? left[i] : "";
        std::string rightPart = i < right.size() ? right[i] : "";
        lines.push_back(padRight(leftPart, leftWidth + gap) + rightPart);
    }
    return lines;
}

std::string check(bool ok, const std::string& text) {
    return "  " + (ok ? paint("✓", "1;92") : paint("✗", "1;91")) + " " + text;
}

std::string unitSymbol(const Unit& unit) {
    return paint(std::string(1, unit.getType()[0]), categoryColor(unit));
}

std::vector<std::string> fieldLines(const GameField& field) {
    std::vector<std::string> lines = {gridHeader(field.width())};
    for (int y = 0; y < field.height(); ++y) {
        std::string row = rowLabel(y);
        for (int x = 0; x < field.width(); ++x) {
            const Unit* unit = field.getUnit(x, y);
            row += unit ? cell(unit->getType()[0], categoryColor(*unit)) : cell('.', kGray);
        }
        lines.push_back(row);
    }
    lines.push_back("");
    lines.push_back(categoryLegend());
    return lines;
}

std::vector<std::string> unitLines(const GameField& field) {
    std::vector<std::string> lines;
    // const-поле: обход идёт через ConstIterator
    for (const Unit& unit : field) {
        lines.push_back(unitLine(unit, point(unit.x(), unit.y())));
    }
    if (lines.empty()) {
        lines.push_back("  юнитов нет");
    }
    return lines;
}

std::vector<std::string> mapLines(const GameMediator& world) {
    const GameField& field = world.field();
    std::vector<std::string> lines = {gridHeader(field.width())};
    for (int y = 0; y < field.height(); ++y) {
        std::string row = rowLabel(y);
        for (int x = 0; x < field.width(); ++x) {
            row += cellAt(world, x, y);
        }
        lines.push_back(row);
    }
    return lines;
}

std::vector<std::string> legendLines() {
    return {
        paint("ЛЕГЕНДА", "1"),
        cell('#', kBase) + " база",
        cell('S', kInfantry) + " пехота  " + cell('B', kArcher) + " лучники  " + cell('L', kCavalry) + " конница",
        cell('.', kGray) + " равнина  " + cell('^', kForestBg + ";30") + " лес  " + cell('~', kSwampBg + ";96") + " болото",
        cell('$', kObjectBg + ";" + objectColor('$')) + " сундук  " + cell('x', kObjectBg + ";" + objectColor('x')) + " ловушка",
        cell('A', kObjectBg + ";" + objectColor('A')) + " алтарь  " + cell('+', kObjectBg + ";" + objectColor('+')) + " источник",
        cell('k', kBuilding) + " казарма  " + cell('r', kBuilding) + " стрельбище",
        cell('s', kBuilding) + " конюшня  " + cell('f', kBuilding) + " кузница",
    };
}

std::vector<std::string> shortLegendLines() {
    return {
        categoryLegend(),
        cell('#', kBase) + "база " + cell('^', kForestBg + ";30") + "лес " + cell('~', kSwampBg + ";96") + "болото",
        cell('A', kObjectBg + ";" + objectColor('A')) + "алтарь " + cell('$', kObjectBg + ";" + objectColor('$')) + "сундук",
        cell('x', kObjectBg + ";" + objectColor('x')) + "ловушка " + cell('+', kObjectBg + ";" + objectColor('+')) + "источник",
        cell('k', kBuilding) + "казарма " + cell('f', kBuilding) + "кузница",
    };
}

std::string baseLine(const GameMediator& world) {
    const Base& base = world.base();
    return paint("База", "1") + " " + point(base.x(), base.y()) + "   юнитов "
         + std::to_string(base.unitCount()) + "/" + std::to_string(base.maxUnits())
         + "   ресурсы " + std::to_string(base.resources())
         + (base.totalResources() > base.resources()
                ? " (+" + std::to_string(base.totalResources() - base.resources()) + " на складах)"
                : "")
         + "   hp " + std::to_string(base.health()) + "/" + std::to_string(base.maxHealth())
         + "   защита " + std::to_string(base.defenseLevel());
}

std::vector<std::string> unitLines(const GameMediator& world) {
    std::vector<std::string> lines;
    for (const Unit& unit : world.field()) {
        std::string place = point(unit.x(), unit.y()) + " " + world.map().terrainAt(unit.x(), unit.y()).name();
        lines.push_back(unitLine(unit, place));
    }
    if (lines.empty()) {
        lines.push_back("  юнитов нет");
    }
    return lines;
}

std::vector<std::string> buildingLines(const GameMediator& world) {
    std::vector<std::string> lines;
    for (const Building& building : world.base().buildings()) {
        lines.push_back("  " + paint(std::string(1, building.info().symbol), kBuilding) + " #"
                        + std::to_string(building.id()) + " " + padRight(building.info().name, 11)
                        + padRight(point(building.x(), building.y()), 9) + "склад " + std::to_string(building.stock()));
    }
    return lines;
}

std::vector<std::string> resultLines(const ActionResult& result) {
    std::vector<std::string> lines;
    std::istringstream text(result.message());
    std::string line;
    bool first = true;
    while (std::getline(text, line)) {
        lines.push_back(first ? check(result.ok(), line) : "    " + line);
        first = false;
    }
    return lines;
}

std::string colorLogLine(const std::string& line) {
    if (line.find('\033') != std::string::npos) { // строка уже раскрашена (например, check)
        return line;
    }
    // ЛР4: уровень записи журнала узнаём в любом из трёх форматов: text, csv, json
    auto hasLevel = [&line](const std::string& level) {
        return line.find("[" + level + "]") != std::string::npos
            || line.find(";" + level + ";") != std::string::npos
            || line.find("\"level\":\"" + level + "\"") != std::string::npos;
    };
    if (hasLevel("ALERT")) {
        return paint(line, "1;91");
    }
    if (hasLevel("ERROR")) {
        return paint(line, "91");
    }
    if (hasLevel("WARNING")) {
        return paint(line, "33");
    }
    if (line.find("[ENV]") != std::string::npos || line.find(";ENV;") != std::string::npos) {
        return paint(line, "36");
    }
    if (line.find("Ошибка") != std::string::npos || line.find("отказ") != std::string::npos) {
        return paint(line, "91");
    }
    if (line.rfind("> ", 0) == 0) { // строка начинается с "> " — заголовок действия
        return paint(line, "1");
    }
    return line;
}

void drawScreen(const std::vector<std::string>& left, const std::vector<std::string>& right,
                const std::vector<std::string>& journal) {
    clearScreen();
    for (const std::string& line : sideBySide(left, right, 4)) {
        std::cout << line << "\n";
    }
    std::cout << "\n" << rule("ЖУРНАЛ", kScreenWidth) << "\n";
    for (const std::string& line : journal) {
        std::cout << colorLogLine(line) << "\n";
    }
}

} // namespace ui

// ===================== OutputCapture =====================
OutputCapture::OutputCapture() : buffer_(), old_(std::cout.rdbuf()) {
    // rdbuf — «куда поток реально пишет»; подменяем на свой буфер
    std::cout.rdbuf(buffer_.rdbuf());
}

OutputCapture::~OutputCapture() {
    std::cout.rdbuf(old_);
}

std::vector<std::string> OutputCapture::lines() const {
    std::vector<std::string> result;
    std::istringstream input(buffer_.str());
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty()) {
            result.push_back(line);
        }
    }
    return result;
}
