#include "json/JsonWriter.h"
#include <cstddef>   // std::size_t
#include <stdexcept> // std::logic_error
#include "util/JsonEscape.h"

namespace {
    constexpr std::size_t kIndentStep = 2; // отступ одного уровня вложенности, в пробелах

    bool isContainer(const JsonValue& value) {
        return value.is(JsonType::Array) || value.is(JsonType::Object);
    }

    // плоский — внутри нет массивов и объектов: такой контейнер печатаем в одну строку
    // строка карты [0, 0, 1, ...] и юнит {"id": 1, "x": 10, ...} — по одной строке текста
    bool isFlat(const JsonValue& value) {
        if (value.is(JsonType::Array)) {
            for (const JsonValue& item : value.asArray()) {
                if (isContainer(item)) {
                    return false;
                }
            }
        } else if (value.is(JsonType::Object)) {
            for (const auto& member : value.asObject()) {
                if (isContainer(member.second)) {
                    return false;
                }
            }
        }
        return true;
    }

    void newLine(std::string& out, std::size_t indent) {
        out += '\n';
        out.append(indent, ' ');
    }

    // объявление заранее: writeArray / writeObject и writeValue вызывают друг друга (рекурсия по дереву)
    void writeValue(std::string& out, const JsonValue& value, std::size_t indent);

    void writeArray(std::string& out, const JsonValue& value, std::size_t indent) {
        const JsonValue::Array& items = value.asArray();
        if (items.empty()) {
            out += "[]";
            return;
        }

        bool flat = isFlat(value);
        out += '[';
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (i > 0) {
                out += flat ? ", " : ",";
            }
            if (!flat) {
                newLine(out, indent + kIndentStep);
            }
            writeValue(out, items[i], indent + kIndentStep);
        }
        if (!flat) {
            newLine(out, indent); // закрывающая скобка — на уровне открывающей
        }
        out += ']';
    }

    void writeObject(std::string& out, const JsonValue& value, std::size_t indent) {
        const JsonValue::Object& members = value.asObject();
        if (members.empty()) {
            out += "{}";
            return;
        }

        bool flat = isFlat(value);
        out += '{';
        // ключи — в том порядке, в котором их добавили: порядок часть формата
        for (std::size_t i = 0; i < members.size(); ++i) {
            if (i > 0) {
                out += flat ? ", " : ",";
            }
            if (!flat) {
                newLine(out, indent + kIndentStep);
            }
            out += jsonString(members[i].first);
            out += ": ";
            writeValue(out, members[i].second, indent + kIndentStep);
        }
        if (!flat) {
            newLine(out, indent);
        }
        out += '}';
    }

    void writeValue(std::string& out, const JsonValue& value, std::size_t indent) {
        switch (value.type()) {
            case JsonType::Null: {
                out += "null";
                return;
            }
            case JsonType::Bool: {
                out += value.asBool() ? "true" : "false";
                return;
            }
            case JsonType::Integer: {
                // целое печатается всегда одинаково: без разделителей разрядов, без «+», без ведущих нулей
                out += std::to_string(value.asInteger());
                return;
            }
            case JsonType::String: {
                out += jsonString(value.asString()); // то же экранирование, что и в журнале ЛР4
                return;
            }
            case JsonType::Array: {
                writeArray(out, value, indent);
                return;
            }
            case JsonType::Object: {
                writeObject(out, value, indent);
                return;
            }
        }
        throw std::logic_error("JsonWriter: unknown JsonType");
    }
}

std::string JsonWriter::write(const JsonValue& value) {
    // один буфер на весь текст: каждая функция дописывает в конец, без промежуточных строк
    std::string out;
    writeValue(out, value, 0);
    return out;
}
