#pragma once
#include <optional> // std::optional
#include <string>
#include <vector>

// изучение технологии дает бонус ВСЕМ юнитам базы
// и живым, и тем, которые будут
enum class Technology {
    AttackUpgrade,
    ArmorUpgrade,
};

struct TechnologyInfo {
    Technology technology;
    std::string id; // как пишется в команды: attack_upgrade
    std::string name; // для вывода
    int cost; // цена в ресурсах базы
    int attackBonus;
    int armorBonus;
};

// все технологии по порядку - для вывода и просмотра
const std::vector<TechnologyInfo>& allTechnologies();

// инфа по технологиям
const TechnologyInfo& technologyInfo(Technology technology);

// ищет технологию по слову из команды ("attack_upgrade")
// optional: слова может не быть в таблице — тогда вернётся std::nullopt (пусто),
std::optional<Technology> technologyFromId(const std::string& id);
