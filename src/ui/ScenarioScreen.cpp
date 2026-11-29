#include "ui/ScenarioScreen.h"
#include <algorithm> // std::max
#include <exception>
#include <iostream>
#include <utility> // std::move
#include "ui/Console.h"

namespace {
    constexpr int kGap = 4;            // отступ между картинкой и правой колонкой
    constexpr int kMinRightWidth = 34; // правая колонка не уже этого
}

ScenarioScreen::ScenarioScreen(const std::string& heading)
    : heading_(heading), picture_(), details_(), steps_() {}

void ScenarioScreen::setView(View picture, View details) {
    picture_ = std::move(picture);
    details_ = std::move(details);
}

void ScenarioScreen::addStep(const std::string& name, const std::string& goal, Action action) {
    steps_.push_back({name, goal, std::move(action)});
}

// пройденные шаги — с галочкой, текущий — выделен, будущие — серые
ScenarioScreen::Lines ScenarioScreen::stepList(std::size_t current) const {
    Lines lines = {ui::paint("ШАГИ", "1")};
    for (std::size_t i = 0; i < steps_.size(); ++i) {
        std::string number = std::to_string(i + 1) + "  " + steps_[i].name;
        if (i < current) {
            lines.push_back(ui::paint(" ✓ ", "92") + number);
        } else if (i == current) {
            lines.push_back(ui::paint(" ▶ " + number, "1;96"));
        } else {
            lines.push_back(ui::paint("   " + number, "90"));
        }
    }
    return lines;
}

void ScenarioScreen::draw(std::size_t current, const Lines& log) const {
    ui::clearScreen();
    const int width = ui::kScreenWidth;

    // полоса заголовка во всю ширину
    std::string counter = "шаг " + std::to_string(current + 1) + " из " + std::to_string(steps_.size()) + " ";
    std::string bar = ui::padRight(" " + heading_, width - ui::visibleWidth(counter)) + counter;
    std::cout << ui::paint(bar, "1;97;44") << "\n\n";

    Lines picture = picture_ ? picture_() : Lines();
    int pictureWidth = 0;
    for (const std::string& line : picture) {
        pictureWidth = std::max(pictureWidth, ui::visibleWidth(line));
    }
    int rightWidth = std::max(kMinRightWidth, width - pictureWidth - kGap);

    // правая колонка: шаги + что проверяем
    Lines right = stepList(current);
    right.push_back("");
    right.push_back(ui::paint("ЧТО ПРОВЕРЯЕМ", "1"));
    for (const std::string& line : ui::wrap(steps_[current].goal, rightWidth)) {
        right.push_back(line);
    }

    for (const std::string& line : ui::sideBySide(picture, right, kGap)) {
        std::cout << line << "\n";
    }

    if (details_) {
        std::cout << "\n";
        for (const std::string& line : details_()) {
            std::cout << line << "\n";
        }
    }

    std::cout << "\n" << ui::rule("ЧТО ПРОИЗОШЛО", width) << "\n";
    if (log.empty()) {
        std::cout << ui::paint("  (классы ничего не напечатали)", "90") << "\n";
    }
    for (const std::string& line : log) {
        std::cout << ui::colorLogLine(line) << "\n";
    }
    std::cout << ui::rule("", width) << "\n";
}

void ScenarioScreen::run() {
    for (std::size_t i = 0; i < steps_.size(); ++i) {
        Lines log;
        {
            // всё, что напечатают классы во время шага, собираем в лог шага
            OutputCapture capture;
            try {
                steps_[i].action();
            } catch (const std::exception& e) {
                std::cout << "Ошибка: " << e.what() << "\n";
            }
            log = capture.lines();
        }
        draw(i, log);

        bool last = i + 1 == steps_.size();
        std::cout << ui::paint(last ? "Enter — назад в меню" : "Enter — следующий шаг    q + Enter — в меню", "90")
                  << " ";
        std::string answer;
        if (!std::getline(std::cin, answer) || answer == "q" || answer == "Q") {
            return; // ввод закончился или пользователь вышел — оставшиеся шаги не выполняем
        }
    }
}
