#include "Utils/Json.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace utils {

namespace {

class Parser {
public:
    explicit Parser(const std::string& src) : _src(src) {}

    JsonValue parseRoot() {
        skipWhitespace();
        auto val = parseValue();
        skipWhitespace();
        if (_pos != _src.size()) {
            throw parseError("Unexpected trailing characters in JSON");
        }
        return val;
    }

private:
    std::runtime_error parseError(const std::string& msg) const {
        return std::runtime_error(msg + " at position " + std::to_string(_pos));
    }

    void skipLineComment() {
        _pos += 2;
        while (_pos < _src.size() && _src[_pos] != '\n') {
            ++_pos;
        }
    }

    void skipWhitespace() {
        while (_pos < _src.size()) {
            const auto c = static_cast<unsigned char>(_src[_pos]);
            if (std::isspace(c)) {
                ++_pos;
            } else if (c == '/' && _pos + 1 < _src.size() && _src[_pos + 1] == '/') {
                // Support single-line // comments in configuration files
                skipLineComment();
            } else {
                break;
            }
        }
    }

    char peek() const {
        if (_pos >= _src.size()) {
            throw std::runtime_error("Unexpected end of JSON input");
        }
        return _src[_pos];
    }

    char get() {
        const auto c = peek();
        ++_pos;
        return c;
    }

    void expect(char expected) {
        skipWhitespace();
        const auto c = get();
        if (c != expected) {
            throw parseError(std::string("Expected '") + expected + "' but got '" + c + "'");
        }
    }

    bool matchLiteral(std::string_view literal) {
        if (_src.compare(_pos, literal.size(), literal) == 0) {
            _pos += literal.size();
            return true;
        }
        return false;
    }

    JsonValue parseValue() {
        skipWhitespace();
        const auto c = peek();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return JsonValue(parseString());
        if (c == 't' || c == 'f') return parseBool();
        if (c == 'n') return parseNull();
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber();

        throw parseError(std::string("Invalid JSON value starting with '") + c + "'");
    }

    template <typename ParseElem>
    void parseCommaSeparated(char open, char close, ParseElem&& parseElem) {
        expect(open);
        skipWhitespace();
        if (peek() == close) {
            get();
            return;
        }

        while (true) {
            parseElem();
            skipWhitespace();
            const auto c = get();
            if (c == close) {
                break;
            }
            if (c != ',') {
                throw parseError(
                    std::string("Expected ',' or '") + close + "' in JSON container");
            }
        }
    }

    JsonValue parseObject() {
        JsonValue::Object obj;
        parseCommaSeparated('{', '}', [&]() {
            skipWhitespace();
            auto key = parseString();
            expect(':');
            obj.emplace(std::move(key), parseValue());
        });
        return JsonValue(std::move(obj));
    }

    JsonValue parseArray() {
        JsonValue::Array arr;
        parseCommaSeparated('[', ']', [&]() {
            arr.push_back(parseValue());
        });
        return JsonValue(std::move(arr));
    }

    char parseEscapeChar() {
        const auto esc = get();
        switch (esc) {
            case '"':  return '"';
            case '\\': return '\\';
            case '/':  return '/';
            case 'b':  return '\b';
            case 'f':  return '\f';
            case 'n':  return '\n';
            case 'r':  return '\r';
            case 't':  return '\t';
            default:   return esc;
        }
    }

    std::string parseString() {
        expect('"');
        std::string out;
        while (true) {
            const auto c = get();
            if (c == '"') {
                break;
            }
            out.push_back(c == '\\' ? parseEscapeChar() : c);
        }
        return out;
    }

    JsonValue parseNumber() {
        const auto start = _pos;
        if (_src[_pos] == '-') ++_pos;
        while (_pos < _src.size() &&
               (std::isdigit(static_cast<unsigned char>(_src[_pos])) ||
                _src[_pos] == '.' || _src[_pos] == 'e' || _src[_pos] == 'E' ||
                _src[_pos] == '+' || _src[_pos] == '-')) {
            ++_pos;
        }
        const auto token = _src.substr(start, _pos - start);
        char* endPtr = nullptr;
        const auto val = std::strtod(token.c_str(), &endPtr);
        if (endPtr == token.c_str()) {
            throw std::runtime_error("Invalid number in JSON: " + token);
        }
        return JsonValue(val);
    }

    JsonValue parseBool() {
        if (matchLiteral("true")) return JsonValue(true);
        if (matchLiteral("false")) return JsonValue(false);
        throw parseError("Invalid boolean literal in JSON");
    }

    JsonValue parseNull() {
        if (matchLiteral("null")) return JsonValue(nullptr);
        throw parseError("Invalid null literal in JSON");
    }

    const std::string& _src;
    std::size_t _pos{0};
};

const JsonValue kNullValue{};
const std::string kEmptyString{};
const JsonValue::Array kEmptyArray{};
const JsonValue::Object kEmptyObject{};

} // namespace

bool JsonValue::asBool(bool defaultVal) const {
    if (const auto* p = std::get_if<bool>(&_data)) return *p;
    return defaultVal;
}

double JsonValue::asDouble(double defaultVal) const {
    if (const auto* p = std::get_if<double>(&_data)) return *p;
    return defaultVal;
}

float JsonValue::asFloat(float defaultVal) const {
    return static_cast<float>(asDouble(defaultVal));
}

const std::string& JsonValue::asString() const {
    if (const auto* p = std::get_if<std::string>(&_data)) return *p;
    return kEmptyString;
}

std::string JsonValue::asStringOr(const std::string& defaultVal) const {
    if (const auto* p = std::get_if<std::string>(&_data)) return *p;
    return defaultVal;
}

const JsonValue::Array& JsonValue::asArray() const {
    if (const auto* p = std::get_if<Array>(&_data)) return *p;
    return kEmptyArray;
}

const JsonValue::Object& JsonValue::asObject() const {
    if (const auto* p = std::get_if<Object>(&_data)) return *p;
    return kEmptyObject;
}

JsonValue::Array& JsonValue::asArrayMutable() {
    if (!std::holds_alternative<Array>(_data)) {
        _data = Array{};
    }
    return std::get<Array>(_data);
}

JsonValue::Object& JsonValue::asObjectMutable() {
    if (!std::holds_alternative<Object>(_data)) {
        _data = Object{};
    }
    return std::get<Object>(_data);
}

bool JsonValue::contains(const std::string& key) const {
    if (const auto* obj = std::get_if<Object>(&_data)) {
        return obj->find(key) != obj->end();
    }
    return false;
}

const JsonValue& JsonValue::operator[](const std::string& key) const {
    if (const auto* obj = std::get_if<Object>(&_data)) {
        const auto it = obj->find(key);
        if (it != obj->end()) return it->second;
    }
    return kNullValue;
}

JsonValue& JsonValue::operator[](const std::string& key) {
    return asObjectMutable()[key];
}

namespace {

void writeEscapedString(std::ostringstream& os, const std::string& str) {
    os << '"';
    for (const char c : str) {
        switch (c) {
            case '"':  os << "\\\""; break;
            case '\\': os << "\\\\"; break;
            case '\b': os << "\\b"; break;
            case '\f': os << "\\f"; break;
            case '\n': os << "\\n"; break;
            case '\r': os << "\\r"; break;
            case '\t': os << "\\t"; break;
            default:   os << c; break;
        }
    }
    os << '"';
}

template <typename Range, typename EmitItem>
void dumpContainer(
    std::ostringstream& os,
    int indent,
    int depth,
    char open,
    char close,
    const Range& items,
    EmitItem&& emitItem) {

    if (items.empty()) {
        os << open << close;
        return;
    }
    os << open << '\n';
    const std::string childPad(static_cast<std::size_t>((depth + 1) * indent), ' ');
    std::size_t idx = 0;
    for (const auto& item : items) {
        os << childPad;
        emitItem(item);
        if (++idx < items.size()) {
            os << ',';
        }
        os << '\n';
    }
    os << std::string(static_cast<std::size_t>(depth * indent), ' ') << close;
}

void dumpRecursive(const JsonValue& val, std::ostringstream& os, int indent, int depth) {
    if (val.isNull()) {
        os << "null";
        return;
    }
    if (val.isBool()) {
        os << (val.asBool() ? "true" : "false");
        return;
    }
    if (val.isNumber()) {
        const double num = val.asDouble();
        if (std::isfinite(num) && std::floor(num) == num && std::abs(num) < 1e15) {
            os << static_cast<std::int64_t>(num);
        } else {
            os << std::setprecision(12) << num;
        }
        return;
    }
    if (val.isString()) {
        writeEscapedString(os, val.asString());
        return;
    }
    if (val.isArray()) {
        dumpContainer(os, indent, depth, '[', ']', val.asArray(), [&](const JsonValue& elem) {
            dumpRecursive(elem, os, indent, depth + 1);
        });
        return;
    }
    if (val.isObject()) {
        dumpContainer(os, indent, depth, '{', '}', val.asObject(), [&](const auto& entry) {
            writeEscapedString(os, entry.first);
            os << ": ";
            dumpRecursive(entry.second, os, indent, depth + 1);
        });
    }
}

} // namespace

std::string JsonValue::dump(int indent) const {
    std::ostringstream os;
    dumpRecursive(*this, os, indent, 0);
    os << '\n';
    return os.str();
}

JsonValue JsonValue::parse(const std::string& jsonText) {
    Parser parser(jsonText);
    return parser.parseRoot();
}

JsonValue JsonValue::parseFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file) {
        throw std::runtime_error("Failed to open JSON file: " + filePath);
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return parse(ss.str());
}

void JsonValue::writeFile(const std::string& filePath, const JsonValue& root, int indent) {
    std::ofstream file(filePath, std::ios::trunc);
    if (!file) {
        throw std::runtime_error("Failed to open JSON file for writing: " + filePath);
    }
    file << root.dump(indent);
    if (!file) {
        throw std::runtime_error("Failed while writing JSON file: " + filePath);
    }
}

} // namespace utils
