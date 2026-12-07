#pragma once
#include <stdexcept>

// когда файл сохранения нельзя записать или загрузить
// не открылся, испорчен, чужая сигнатура и тд
class SaveError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
