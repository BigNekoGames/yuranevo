#pragma once
#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace lac {
struct Error : std::runtime_error {
    std::string code, path;
    size_t byte;
    Error(std::string c, std::string p, const std::string& message, size_t b = std::string::npos)
        : std::runtime_error(message), code(std::move(c)), path(std::move(p)), byte(b) {}
};

struct Json {
    using Object = std::map<std::string, Json>;
    using Array = std::vector<Json>;
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value;
    Json() : value(nullptr) {}
    Json(std::nullptr_t) = delete;
    Json(bool x) : value(x) {}
    Json(double x) : value(x) {}
    Json(int x) : value(double(x)) {}
    Json(const char* s) : value(std::string(s)) {}
    Json(std::string s) : value(std::move(s)) {}
    Json(Array a) : value(std::move(a)) {}
    Json(Object o) : value(std::move(o)) {}
    template <class T> const T* as() const { return std::get_if<T>(&value); }
    bool operator==(const Json& other) const { return value == other.value; }
    std::string dump() const;
};
using Obj = Json::Object;
using Arr = Json::Array;
constexpr size_t max_input_bytes = 8u * 1024 * 1024;
Json parse(const std::string& text);
bool valid_utf8(const std::string& text);
std::string pointer_key(const std::string& key);
} // namespace lac
