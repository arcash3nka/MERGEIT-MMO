#pragma once
#include <sstream>   // std::ostringstream
#include <streambuf> // std::streambuf
#include <string>
#include <vector>

class ActionResult;
class GameMediator;
class GameField;
class Unit;

// вывод в консоль: цвета, карта, разметка экрана
// цвета — escape-последовательности ANSI: "\033[...m" меняет цвет, "\033[0m" сбрасывает
// работают в терминалах macOS / Linux и в Windows Terminal
// функции, а не класс: состояния нет, это просто набор правил отрисовки
namespace ui {
    constexpr int kScreenWidth = 100; // ширина экрана сценариев и журнала, в символах

    void clearScreen();

    // ширина строки на экране: без ANSI-кодов и с учётом UTF-8
    // (буква кириллицы занимает 2 байта, но на экране это 1 символ)
    int visibleWidth(const std::string& text);
    std::string padRight(const std::string& text, int width);

    // обернуть текст в цвет; codes — номера ANSI через ';', например "1;91"
    std::string paint(const std::string& text, const std::string& codes);

    // разбить текст на строки не шире width по словам; '\n' — принудительный перенос
    std::vector<std::string> wrap(const std::string& text, int width);
    // серая линия-разделитель с подписью: "── title ─────"
    std::string rule(const std::string& title, int width);
    // две колонки рядом: левую добиваем пробелами до одной ширины
    std::vector<std::string> sideBySide(const std::vector<std::string>& left,
                                        const std::vector<std::string>& right, int gap);
    // строка проверки в сценарии: зелёная ✓ или красная ✗
    std::string check(bool ok, const std::string& text);

    // буква юнита цветом его категории
    std::string unitSymbol(const Unit& unit);

    // ЛР1: поле без ландшафта и список юнитов
    std::vector<std::string> fieldLines(const GameField& field);
    std::vector<std::string> unitLines(const GameField& field);

    // ЛР2: карта с ландшафтом, объектами и базой
    std::vector<std::string> mapLines(const GameMediator& world);
    std::vector<std::string> legendLines(); // полная легенда — для главного экрана
    std::vector<std::string> shortLegendLines(); // короткая — под картой в сценариях
    std::string baseLine(const GameMediator& world); // состояние базы одной строкой
    std::vector<std::string> unitLines(const GameMediator& world); // юниты с клеткой ландшафта
    // ЛР3
    std::vector<std::string> buildingLines(const GameMediator& world); // здания базы; пусто — зданий нет
    // итог команды: первая строка с ✓ / ✗, остальные строки сообщения — с отступом
    std::vector<std::string> resultLines(const ActionResult& result);
    std::string colorLogLine(const std::string& line); // подсветка строк журнала

    // главный экран: слева left, справа right, снизу журнал
    void drawScreen(const std::vector<std::string>& left, const std::vector<std::string>& right,
                    const std::vector<std::string>& journal);
}

// перехват std::cout (RAII): пока объект жив, всё, что печатают классы, попадает в буфер
// деструктор всегда возвращает поток на место — даже если внутри было исключение
class OutputCapture {
private:
    std::ostringstream buffer_;
    std::streambuf* old_; // куда std::cout писал до перехвата

public:
    OutputCapture();
    ~OutputCapture();

    // копия вернула бы поток дважды — запрещаем
    OutputCapture(const OutputCapture&) = delete;
    OutputCapture& operator=(const OutputCapture&) = delete;

    std::vector<std::string> lines() const; // перехваченный текст построчно
};
