#include "MenuTypes.h"

#include "soh/Enhancements/Lang/Lang.h"

#include <algorithm>

const static std::string namePostfix = ".name";

const static std::string settingPrefix = "options.";

// TODO: Make the translation keys lower_snake_case

static const std::string& MakeWidgetNameFromCVar(const char* cVar) {
    std::string settingNamePart(cVar);
    return Lang::Translate((settingPrefix + settingNamePart + namePostfix).c_str());
}

const std::string& WidgetInfo::GetName() const {
    if (fromCVar) {
        return MakeWidgetNameFromCVar(this->cVar);
    }

    return name;
}