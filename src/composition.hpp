#pragma once
#include "json.hpp"
namespace lac {
Json compose(const Json& brief, Obj& info);
Obj composer_catalog();
Obj similarity(const Json& left, const Json& right);
Obj candidates(const Json& brief, int count, const std::string& vary);
} // namespace lac
