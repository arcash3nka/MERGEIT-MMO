#pragma once
#include <string>
#include "json/JsonValue.h"

// дерево JsonValue -> Json
class JsonWriter {
public:
    static std::string write(const JsonValue& value);
};
