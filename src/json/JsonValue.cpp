#include "json/JsonValue.h"
#include <stdexcept>

std::string jsonTypeName(JsonType type) {
    switch (type) {
        case JsonType::Null: {
            return "null";
        }
        case JsonType::Bool: {
            return "true/false";
        }
        case JsonType::Integer: {
            return "целое число";
        }
        case JsonType::String: {
            return "строка";
        }
        case JsonType::Array: {
            return "массив";
        }
        case JsonType::Object: {
            return "объект";
        }
    }
    throw std::logic_error("jsonTypeName: unknown JsonType");
}

JsonValue::JsonValue() : value_(std::in_place_type<std::nullptr_t>, nullptr) {}

JsonValue::JsonValue(std::nullptr_t) : value_(std::in_place_type<std::nullptr_t>, nullptr) {}

JsonValue::JsonValue(bool value) : value_(std::in_place_type<bool>, value) {}

JsonValue::JsonValue(int value) : value_(std::in_place_type<std::int64_t>, value) {}

JsonValue::JsonValue(std::int64_t value) : value_(std::in_place_type<std::int64_t>, value) {}

JsonValue::JsonValue(const char* value) : value_(std::in_place_type<std::string>, value) {}

JsonValue::JsonValue(std::string value) : value_(std::in_place_type<std::string>, std::move(value)) {}

JsonValue::JsonValue(Array value) : value_(std::in_place_type<Array>, std::move(value)) {}

JsonValue::JsonValue(Object value) : value_(std::in_place_type<Object>, std::move(value)) {}

JsonValue JsonValue::array() {
    return JsonValue(Array());
}

JsonValue JsonValue::object() {
    return JsonValue(Object());
}

JsonType JsonValue::type() const {
    return static_cast<JsonType>(value_.index());
}

bool JsonValue::is(JsonType type) const {
    return this->type() == type;
}

void JsonValue::expect(JsonType type) const {
    if (!is(type)) {
        throw std::logic_error("JsonValue: ожидался тип «" + jsonTypeName(type) + "», а здесь «" + jsonTypeName(this->type()) + "»");
    }
}

bool JsonValue::asBool() const {
    expect(JsonType::Bool);
    return std::get<bool>(value_);
}

std::int64_t JsonValue::asInteger() const {
    expect(JsonType::Integer);
    return std::get<std::int64_t>(value_);
}

const std::string& JsonValue::asString() const {
    expect(JsonType::String);
    return std::get<std::string>(value_);
}

const JsonValue::Array& JsonValue::asArray() const {
    expect(JsonType::Array);
    return std::get<Array>(value_);
}

const JsonValue::Object& JsonValue::asObject() const {
    expect(JsonType::Object);
    return std::get<Object>(value_);
}

const JsonValue* JsonValue::find(const std::string& key) const {
    // get_if: указатель на значение, если variant хранит именно Object, иначе nullptr — без исключений
    const Object* members = std::get_if<Object>(&value_);
    if (!members) {
        return nullptr;
    }
    // ключей в объекте сохранения меньше десятка: линейный поиск быстрее и проще дерева
    for (const auto& member : *members) {
        if (member.first == key) {
            return &member.second;
        }
    }
    return nullptr;
}

JsonValue& JsonValue::add(std::string key, JsonValue value) {
    expect(JsonType::Object);
    // RFC 8259 не запрещает повтор ключа, но смысл у него неясен — какой из двух верный?
    // у нас повтор — ошибка программы
    if (find(key)) {
        throw std::logic_error("JsonValue::add: ключ «" + key + "» уже есть");
    }
    std::get<Object>(value_).emplace_back(std::move(key), std::move(value));
    return *this;
}

JsonValue& JsonValue::push(JsonValue value) {
    expect(JsonType::Array);
    std::get<Array>(value_).push_back(std::move(value));
    return *this;
}

bool JsonValue::operator==(const JsonValue& other) const {
    // variant сравнивает: та же альтернатива и равные значения; массивы и объекты — рекурсивно
    return value_ == other.value_;
}

bool JsonValue::operator!=(const JsonValue& other) const {
    return !(*this == other);
}
