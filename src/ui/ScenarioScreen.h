#pragma once
#include <cstddef>    // std::size_t
#include <functional> // std::function
#include <string>
#include <vector>

// экран сценария: сценарий разбит на шаги, каждый шаг — отдельный экран
//   сверху — полоса с названием и номером шага
//   слева  — картинка мира ПОСЛЕ шага (поле или карта)
//   справа — список шагов и что проверяет текущий
//   ниже   — состояние (база, юниты)
//   внизу  — что напечатали классы во время шага, и проверки ✓ / ✗
// сценарий только описывает шаги, а как их показать — решает этот класс
class ScenarioScreen {
public:
    using Lines = std::vector<std::string>;
    using View = std::function<Lines()>;  // «нарисуй сейчас» — вызывается после каждого шага
    using Action = std::function<void()>; // что делает шаг

private:
    struct Step {
        std::string name; // коротко, для списка шагов
        std::string goal; // что проверяем и чего ждём
        Action action;
    };

    std::string heading_;
    View picture_; // слева
    View details_; // под картинкой
    std::vector<Step> steps_;

    Lines stepList(std::size_t current) const;
    void draw(std::size_t current, const Lines& log) const;

public:
    explicit ScenarioScreen(const std::string& heading);

    void setView(View picture, View details);
    void addStep(const std::string& name, const std::string& goal, Action action);

    // показать шаги по очереди: Enter — дальше, q — сразу в меню
    // лямбды шагов ссылаются на переменные сценария, поэтому run() вызывают в конце сценария,
    // пока эти переменные ещё живы
    void run();
};
