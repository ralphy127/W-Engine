#pragma once

#include <map>
#include <string>
#include <variant>
#include <vector>

namespace utils {

/// @brief Lightweight, dependency-free JSON parser and value container for level configs.
class JsonValue {
public:
    using Object = std::map<std::string, JsonValue>;
    using Array  = std::vector<JsonValue>;

    JsonValue() : _data(nullptr) {}
    JsonValue(std::nullptr_t) : _data(nullptr) {}
    JsonValue(bool b) : _data(b) {}
    JsonValue(int num) : _data(static_cast<double>(num)) {}
    JsonValue(float num) : _data(static_cast<double>(num)) {}
    JsonValue(double num) : _data(num) {}
    JsonValue(std::string str) : _data(std::move(str)) {}
    JsonValue(const char* str) : _data(std::string(str)) {}
    JsonValue(Array arr) : _data(std::move(arr)) {}
    JsonValue(Object obj) : _data(std::move(obj)) {}

    bool isNull() const   { return std::holds_alternative<std::nullptr_t>(_data); }
    bool isBool() const   { return std::holds_alternative<bool>(_data); }
    bool isNumber() const { return std::holds_alternative<double>(_data); }
    bool isString() const { return std::holds_alternative<std::string>(_data); }
    bool isArray() const  { return std::holds_alternative<Array>(_data); }
    bool isObject() const { return std::holds_alternative<Object>(_data); }

    bool asBool(bool defaultVal = false) const;
    double asDouble(double defaultVal = 0.0) const;
    float asFloat(float defaultVal = 0.0f) const;
    int asInt(int defaultVal = 0) const { return static_cast<int>(asDouble(defaultVal)); }
    const std::string& asString() const;
    std::string asStringOr(const std::string& defaultVal) const;

    const Array& asArray() const;
    const Object& asObject() const;
    Array& asArrayMutable();
    Object& asObjectMutable();

    bool contains(const std::string& key) const;
    const JsonValue& operator[](const std::string& key) const;
    JsonValue& operator[](const std::string& key);

    /// @brief Serializes this JSON value into a formatted JSON string.
    std::string dump(int indent = 2) const;

    /// @brief Loads and parses a JSON file from disk.
    static JsonValue parseFile(const std::string& filePath);

    /// @brief Parses a JSON string.
    static JsonValue parse(const std::string& jsonText);

    /// @brief Writes a formatted JSON value to disk.
    static void writeFile(const std::string& filePath, const JsonValue& root, int indent = 2);

private:
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> _data;
};

} // namespace utils
