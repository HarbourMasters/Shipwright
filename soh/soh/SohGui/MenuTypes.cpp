#include "MenuTypes.h"

#include "soh/Enhancements/Lang/Lang.h"

#include <algorithm>

const static std::string namePostfix = ".name";
//const static std::string tooltipPostfix = ".tooltip";

const static std::string settingPrefix = "options.";

//const static std::string empty = "";
//const static std::string error = "[ERROR]";

// TODO: Make the translation keys lower_snake_case

static const std::string& MakeWidgetNameFromCVar(const char* cVar) {
    std::string settingNamePart(cVar);
    return Lang::Translate((settingPrefix + settingNamePart + namePostfix).c_str());
}

/*
static const std::string& MakeWidgetTooltipFromCVar(const char* cVar) {
    std::string settingNamePart(cVar);
    auto result = Lang::TryTranslate((settingPrefix + settingNamePart + tooltipPostfix).c_str());
    if (std::holds_alternative<std::reference_wrapper<const std::string>>(result)) {
        return std::get<std::reference_wrapper<const std::string>>(result);
    } else if (std::holds_alternative<Lang::Error>(result)) {
        return empty;
    } else {
        assert(false);
        return error;
    }
}
*/

const std::string& WidgetInfo::GetName() const {
    if (fromCVar) {
        return MakeWidgetNameFromCVar(this->cVar);
    }

    return name;
}