#include "json/JsonParser.h"
#include <charconv> // std::from_chars — число без исключений и с контролем переполнения
#include <cstdio> // std::snprintf
#include <system_error> // std::errc
#include <utility> // std::move
#include "util/JsonEscape.h"

namespace {
    bool isDigit(char symbol) {
        return symbol >= '0' && symbol <= '9';
    }

    // код символа Unicode -> байты UTF-8 (1–4 байта)
    void appendUtf8(std::string& out, std::uint32_t codePoint) {
        if (codePoint < 0x80) {
            out += static_cast<char>(codePoint);
        } else if (codePoint < 0x800) {
            out += static_cast<char>(0xC0 | (codePoint >> 6));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        } else if (codePoint < 0x10000) {
            out += static_cast<char>(0xE0 | (codePoint >> 12));
            out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (codePoint >> 18));
            out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        }
    }
}

JsonParseError::JsonParseError(const std::string& message, std::size_t line, std::size_t column)
    : std::runtime_error("JSON, строка " + std::to_string(line) + ", столбец " + std::to_string(column) + ": " + message),
      line_(line),
      column_(column) {}

std::size_t JsonParseError::line() const {
    return line_;
}

std::size_t JsonParseError::column() const {
    return column_;
}

JsonValue JsonParser::parse(const std::string& text) {
    JsonParser parser(text);
    parser.skipWhitespace();
    if (parser.atEnd()) {
        parser.fail("пустой текст — ожидалось значение JSON");
    }
    JsonValue root = parser.parseValue(1);
    parser.skipWhitespace();
    // после значения — только пробелы: «{} abc» не JSON
    if (!parser.atEnd()) {
        parser.fail("лишние символы после значения JSON: " + parser.describeCurrent());
    }
    return root;
}

JsonParser::JsonParser(const std::string& text) : text_(text), pos_(0) {}

JsonValue JsonParser::parseValue(std::size_t depth) {
    if (depth > kMaxDepth) {
        fail("слишком глубокая вложенность (больше " + std::to_string(kMaxDepth) + " уровней)");
    }
    skipWhitespace();
    // по первому символу однозначно понятно, какое правило грамматики применять
    char symbol = peek();
    if (symbol == '{') {
        return parseObject(depth);
    }
    if (symbol == '[') {
        return parseArray(depth);
    }
    if (symbol == '"') {
        return JsonValue(parseString());
    }
    if (symbol == '-' || isDigit(symbol)) {
        return parseNumber();
    }
    if (symbol == 't' || symbol == 'f' || symbol == 'n') {
        return parseLiteral();
    }
    fail("ожидалось значение JSON, а здесь " + describeCurrent());
}

JsonValue JsonParser::parseObject(std::size_t depth) {
    expect('{');
    JsonValue object = JsonValue::object();
    skipWhitespace();
    if (peek() == '}') {
        ++pos_;
        return object; // пустой объект {}
    }

    while (true) {
        skipWhitespace();
        std::size_t keyStart = pos_; // запоминаем: об ошибке в ключе сообщаем с его начала
        if (peek() != '"') {
            fail("ожидался ключ в кавычках, а здесь " + describeCurrent());
        }
        std::string key = parseString();
        if (object.find(key)) {
            // jsonString: ключ из файла может содержать что угодно — показываем его экранированным
            fail("ключ " + jsonString(key) + " повторяется", keyStart);
        }
        if (object.asObject().size() >= kMaxObjectMembers) {
            fail("в объекте больше " + std::to_string(kMaxObjectMembers) + " ключей", keyStart);
        }

        skipWhitespace();
        expect(':');
        JsonValue value = parseValue(depth + 1);
        object.add(std::move(key), std::move(value));

        skipWhitespace();
        if (peek() == ',') {
            ++pos_;
            continue; // после запятой обязан идти ключ — поэтому «{"a":1,}» ошибка
        }
        if (peek() == '}') {
            ++pos_;
            return object;
        }
        fail("ожидалась «,» или «}», а здесь " + describeCurrent());
    }
}

JsonValue JsonParser::parseArray(std::size_t depth) {
    expect('[');
    JsonValue array = JsonValue::array();
    skipWhitespace();
    if (peek() == ']') {
        ++pos_;
        return array; // пустой массив []
    }

    while (true) {
        array.push(parseValue(depth + 1)); // «[1,]»: после запятой parseValue увидит «]» — ошибка
        skipWhitespace();
        if (peek() == ',') {
            ++pos_;
            continue;
        }
        if (peek() == ']') {
            ++pos_;
            return array;
        }
        fail("ожидалась «,» или «]», а здесь " + describeCurrent());
    }
}

std::string JsonParser::parseString() {
    expect('"');
    std::string result;
    while (true) {
        if (atEnd()) {
            fail("строка не закрыта кавычкой");
        }
        unsigned char symbol = static_cast<unsigned char>(text_[pos_]);
        if (symbol == '"') {
            ++pos_;
            return result;
        }
        // RFC 8259: символы < 0x20 (перевод строки, таб...) внутри строки только экранированными
        if (symbol < 0x20) {
            fail("управляющий символ внутри строки — его нужно экранировать");
        }
        if (symbol != '\\') {
            result += static_cast<char>(symbol); // обычный символ, в том числе байты UTF-8
            ++pos_;
            continue;
        }

        // escape-последовательность: \" \\ \/ \b \f \n \r \t \uXXXX
        std::size_t escapeStart = pos_;
        ++pos_;
        if (atEnd()) {
            fail("строка оборвалась после «\\»");
        }
        char escape = text_[pos_];
        ++pos_;
        switch (escape) {
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            case '/': result += '/'; break;
            case 'b': result += '\b'; break;
            case 'f': result += '\f'; break;
            case 'n': result += '\n'; break;
            case 'r': result += '\r'; break;
            case 't': result += '\t'; break;
            case 'u': appendUtf8(result, parseUnicodeEscape(escapeStart)); break;
            default: fail("неизвестная escape-последовательность", escapeStart);
        }
    }
}

std::uint32_t JsonParser::parseUnicodeEscape(std::size_t escapeStart) {
    // символы за пределами 0xFFFF (эмодзи) JSON пишет парой: \uD83D\uDE00
    // старшая половина D800–DBFF, младшая DC00–DFFF; по отдельности они не символы
    std::uint32_t first = parseHex4();
    if (first >= 0xDC00 && first <= 0xDFFF) {
        fail("младшая половина суррогатной пары без старшей", escapeStart);
    }
    if (first < 0xD800 || first > 0xDBFF) {
        return first; // обычный символ
    }
    if (text_.compare(pos_, 2, "\\u") != 0) {
        fail("после старшей половины суррогатной пары нет младшей", escapeStart);
    }
    pos_ += 2;
    std::uint32_t second = parseHex4();
    if (second < 0xDC00 || second > 0xDFFF) {
        fail("после старшей половины суррогатной пары нет младшей", escapeStart);
    }
    return 0x10000 + ((first - 0xD800) << 10) + (second - 0xDC00);
}

std::uint32_t JsonParser::parseHex4() {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        char symbol = peek();
        std::uint32_t digit = 0;
        if (symbol >= '0' && symbol <= '9') {
            digit = static_cast<std::uint32_t>(symbol - '0');
        } else if (symbol >= 'a' && symbol <= 'f') {
            digit = static_cast<std::uint32_t>(symbol - 'a' + 10);
        } else if (symbol >= 'A' && symbol <= 'F') {
            digit = static_cast<std::uint32_t>(symbol - 'A' + 10);
        } else {
            fail("после \\u нужны 4 шестнадцатеричные цифры");
        }
        value = value * 16 + digit;
        ++pos_;
    }
    return value;
}

JsonValue JsonParser::parseNumber() {
    // грамматика RFC 8259 для целой части: -? (0 | [1-9][0-9]*)
    std::size_t start = pos_;
    if (peek() == '-') {
        ++pos_;
    }
    if (!isDigit(peek())) {
        fail("после «-» нужна цифра");
    }
    if (peek() == '0' && pos_ + 1 < text_.size() && isDigit(text_[pos_ + 1])) {
        fail("ведущий ноль в числе", start); // «01» — не JSON
    }
    while (isDigit(peek())) {
        ++pos_;
    }
    if (peek() == '.' || peek() == 'e' || peek() == 'E') {
        fail("дробные числа и экспонента не поддерживаются — в сохранении только целые", start);
    }

    // сами цифры уже проверены; from_chars переводит их в число и сообщает о переполнении
    std::int64_t value = 0;
    const char* begin = text_.data() + start;
    const char* end = text_.data() + pos_;
    std::from_chars_result result = std::from_chars(begin, end, value);
    if (result.ec == std::errc::result_out_of_range) {
        fail("число не помещается в 64 бита", start);
    }
    if (result.ec != std::errc() || result.ptr != end) {
        fail("неверная запись числа", start);
    }
    return JsonValue(value);
}

JsonValue JsonParser::parseLiteral() {
    if (matchWord("true")) {
        return JsonValue(true);
    }
    if (matchWord("false")) {
        return JsonValue(false);
    }
    if (matchWord("null")) {
        return JsonValue(nullptr);
    }
    fail("ожидалось true, false или null");
}

// ===================== вспомогательное =====================

bool JsonParser::atEnd() const {
    return pos_ >= text_.size();
}

char JsonParser::peek() const {
    return atEnd() ? '\0' : text_[pos_];
}

void JsonParser::skipWhitespace() {
    // пробелы JSON — ровно эти четыре символа
    while (!atEnd()) {
        char symbol = text_[pos_];
        if (symbol != ' ' && symbol != '\t' && symbol != '\n' && symbol != '\r') {
            return;
        }
        ++pos_;
    }
}

void JsonParser::expect(char symbol) {
    if (atEnd() || text_[pos_] != symbol) {
        fail(std::string("ожидался символ «") + symbol + "», а здесь " + describeCurrent());
    }
    ++pos_;
}

bool JsonParser::matchWord(const std::string& word) {
    // compare с позицией pos_ <= size() безопасен: короткий хвост просто «не равен»
    if (text_.compare(pos_, word.size(), word) != 0) {
        return false;
    }
    pos_ += word.size();
    return true;
}

std::string JsonParser::describeCurrent() const {
    if (atEnd()) {
        return "конец текста";
    }
    unsigned char symbol = static_cast<unsigned char>(text_[pos_]);
    // невидимые и не-ASCII байты показываем кодом: в сообщение не попадёт мусор
    if (symbol < 0x20 || symbol >= 0x7F) {
        char code[16];
        std::snprintf(code, sizeof(code), "байт 0x%02x", symbol);
        return code;
    }
    return std::string("«") + static_cast<char>(symbol) + "»";
}

void JsonParser::fail(const std::string& message) const {
    fail(message, pos_);
}

void JsonParser::fail(const std::string& message, std::size_t at) const {
    // строку и столбец считаем только при ошибке — в обычном разборе это лишняя работа
    std::size_t line = 1;
    std::size_t column = 1;
    for (std::size_t i = 0; i < at && i < text_.size(); ++i) {
        unsigned char symbol = static_cast<unsigned char>(text_[i]);
        if (symbol == '\n') {
            ++line;
            column = 1;
        } else if ((symbol & 0xC0) != 0x80) {
            // байты-продолжения UTF-8 (10xxxxxx) не считаем: буква кириллицы — один столбец, а не два
            ++column;
        }
    }
    throw JsonParseError(message, line, column);
}
