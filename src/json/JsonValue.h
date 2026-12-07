#pragma once
#include <cstddef> // std::nullptr_t
#include <cstdint> // std::int64_t
#include <string>
#include <utility> // std::pair
#include <variant>
#include <vector>

/*
Перевести снимок игры в файл и обратно можно двумя путями
- через «строка ↔ объекты игры»
- через промежуточное дерево
*/

// какой тип лежит в JsonValue
enum class JsonType {
    Null,
    Bool,
    Integer,
    String,
    Array,
    Object,
};

// имя типа для сообщения в ошибках
std::string jsonTypeName(JsonType type);

class JsonValue {
public:
    // using: чтобы не писать std::vector<JsonValue>::Array
    using Array = std::vector<JsonValue>; // массив Json
    using Object = std::vector<std::pair<std::string, JsonValue>>; // вектор пар ключей

    JsonValue(); // null
    JsonValue(std::nullptr_t);
    JsonValue(bool value);
    JsonValue(int value);
    JsonValue(std::int64_t value);
    JsonValue(const char* value);
    JsonValue(std::string value);
    JsonValue(Array value);
    JsonValue(Object value);

    static JsonValue array(); // пустой массив
    static JsonValue object(); // пустой объект

    JsonType type() const;
    bool is(JsonType type) const;

    bool asBool() const;
    std::int64_t asInteger() const;
    const std::string& asString() const;
    const Array& asArray() const;
    const Object& asObject() const;

    const JsonValue* find(const std::string& key) const;

    JsonValue& add(std::string key, JsonValue value); // в объект; повтор ключа -> std::logic_error
    JsonValue& push(JsonValue value); // в массив

    bool operator==(const JsonValue& other) const;
    bool operator!=(const JsonValue& other) const;

private:
    // ровно одно из шести значений; variant сам помнит, какое именно
    std::variant<std::nullptr_t, bool, std::int64_t, std::string, Array, Object> value_;

    void expect(JsonType type) const; // тип не тот -> std::logic_error
};
