#pragma once
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace lac {
inline const Arr& array(const Json& j, const std::string& path, size_t lo, size_t hi) {
    auto a = j.as<Arr>();
    if (!a)
        throw Error("type", path, "Expected an array");
    if (a->size() < lo || a->size() > hi)
        throw Error("size", path,
                    "Expected " + std::to_string(lo) + ".." + std::to_string(hi) + " elements");
    return *a;
}
inline const std::string& string(const Json& j, const std::string& path) {
    auto s = j.as<std::string>();
    if (!s)
        throw Error("type", path, "Expected a string");
    return *s;
}
inline double number(const Json& j, const std::string& path, double lo, double hi,
                     bool integer = false) {
    auto n = j.as<double>();
    if (!n)
        throw Error("type", path, "Expected a number");
    if (*n < lo || *n > hi || (integer && *n != std::floor(*n)))
        throw Error("range", path,
                    std::string(integer ? "Expected integer in " : "Expected value in ") +
                        Json(lo).dump() + ".." + Json(hi).dump());
    return *n;
}

struct Fields {
    const Obj* members;
    std::string path;
    Fields(const Json& j, std::string p, std::initializer_list<std::string_view> names)
        : members(j.as<Obj>()), path(std::move(p)) {
        if (!members)
            throw Error("type", path, "Expected an object");
        for (auto& [k, v] : *members)
            if (std::find(names.begin(), names.end(), k) == names.end())
                throw Error("unknown", path + "/" + pointer_key(k), "Unknown field");
    }
    bool has(const std::string& key) const { return members->count(key) != 0; }
    const Json& get(const std::string& key) const {
        auto it = members->find(key);
        if (it == members->end())
            throw Error("required", path + "/" + key, "Missing field");
        return it->second;
    }
    std::string str(const std::string& k) const { return string(get(k), path + "/" + k); }
    double num(const std::string& k, double def, double lo, double hi, bool whole = false) const {
        return has(k) ? number(get(k), path + "/" + k, lo, hi, whole) : def;
    }
    void forbid(const std::string& k, const std::string& why) const {
        if (has(k))
            throw Error("conflict", path + "/" + k, why);
    }
};

} // namespace lac
