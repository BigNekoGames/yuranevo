#pragma once
#include "json.hpp"
namespace lac {
Json compose(const Json& brief, Obj& info);
Obj composer_catalog();
} // namespace lac
