#pragma once
#include <cstddef> // std::size_t
#include <cstdint> // std::uint32_t
#include <stdexcept>
#include <string>
#include "json/JsonValue.h"

class JsonParseError : public std::runtime_error {
private:
    std::size_t line_;
    std::size_t column_;

public:
    JsonParseError(const std::string& message, std::size_t line, std::size_t column);

    std::size_t line() const;
    std::size_t column() const;
};


// парсер Json
class JsonParser {
public:
    // static constexptr: чтобы сразу вычислить значения на этапе компиляции
    // проверка уровня вложенности
    static constexpr std::size_t kMaxDepth = 64;
    // проверка количества ключей
    static constexpr std::size_t kMaxObjectMembers = 1024;

    static JsonValue parse(const std::string& text);

private:
    // состояние разбора: текст и позиция «курсора» в нём
    // объект живёт только внутри parse(), поэтому хранить ссылку на текст безопасно
    const std::string& text_;
    std::size_t pos_;

    explicit JsonParser(const std::string& text);

    // depth: текущая глубина
    JsonValue parseValue(std::size_t depth);
    JsonValue parseObject(std::size_t depth);
    JsonValue parseArray(std::size_t depth);
    std::string parseString();
    std::uint32_t parseUnicodeEscape(std::size_t escapeStart); // \uXXXX (и суррогатная пара) -> код символа
    std::uint32_t parseHex4();
    JsonValue parseNumber();
    JsonValue parseLiteral(); // true / false / null

    bool atEnd() const;
    char peek() const; // текущий символ; в конце текста — '\0'
    void skipWhitespace();
    void expect(char symbol); // текущий символ обязан быть symbol — съедаем его, иначе ошибка
    bool matchWord(const std::string& word); // текст с курсора начинается с word — съедаем его
    std::string describeCurrent() const; // «что здесь» для сообщения об ошибке

    // [[noreturn]]: функция всегда бросает исключение
    // не требует return после вызова fail в конце функции
    [[noreturn]] void fail(const std::string& message) const; // ошибка в текущей позиции
    [[noreturn]] void fail(const std::string& message, std::size_t at) const; // ошибка в позиции at
};
