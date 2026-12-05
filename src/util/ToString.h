#pragma once
#include <sstream>
#include <string>

// единовый строковый шаблон любого объекта, у которого есть "<<"
// одна функция вместо склейки строк вручную в каждом месте
template <typename T>
std::string toString(const T& value) {
    std::ostringstream out; // как std::cout
    out << value;
    return out.str();
}
