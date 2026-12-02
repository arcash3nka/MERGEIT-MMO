#pragma once

// что показать командой stats
enum class StatsSection {
    Summary,            // stats                      коротко обо всем
    Units,              // stats units                юниты, позиции, статы
    Buildings,          // stats buildings            здания и их склады
    Resources,          // stats resources            свободные ресурсы и склады
    Research,           // stats research             изученые и доступные технологии
    Objects,            // stats objects              нейтральные объекты и их ID
};
