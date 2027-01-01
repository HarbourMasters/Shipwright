#include "randomizerEnumStrings.h"

#include <cassert>
#include <unordered_map>

static std::string NameOrValue(std::string_view name, std::string_view enumName, long long value) {
    if (!name.empty()) {
        return std::string(name);
    }
    return std::string(enumName) + '(' + std::to_string(value) + ')';
}

#define RANDO_ENUM_BEGIN(EnumName)                  \
    std::string_view EnumToString(EnumName value) { \
        switch (value) {

#define RANDO_ENUM_ITEM(prefix, name, ...) \
    case prefix##_##name:                  \
        return #prefix "_" #name;

#define RANDO_ENUM_END(EnumName)                                              \
    }                                                                         \
    return {};                                                                \
    }                                                                         \
    std::string format_as(EnumName value) {                                   \
        return NameOrValue(EnumToString(value), #EnumName, (long long)value); \
    }

#include "randomizerEnumList.h"

#undef RANDO_ENUM_BEGIN
#undef RANDO_ENUM_ITEM
#undef RANDO_ENUM_END

#define RANDO_ENUM_BEGIN(EnumName)                                                          \
    template <> std::optional<EnumName> StringToEnum<EnumName>(std::string_view valueStr) { \
        static std::unordered_map<std::string_view, EnumName> nameMap {

#define RANDO_ENUM_ITEM(prefix, name, ...) { #prefix "_" #name, prefix##_##name },

#define RANDO_ENUM_END(...)           \
    }                                 \
    ;                                 \
    auto it = nameMap.find(valueStr); \
    if (it != nameMap.end()) {        \
        return it->second;            \
    } else {                          \
        return std::nullopt;          \
    }                                 \
    }

#include "randomizerEnumList.h"

#undef RANDO_ENUM_BEGIN
#undef RANDO_ENUM_ITEM
#undef RANDO_ENUM_END
