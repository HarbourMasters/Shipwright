#include "UIWidgetOptions.hpp"

#include "soh/Enhancements/Lang/Lang.h"

#include <spdlog/spdlog.h>

const static std::string tooltipPostfix = ".tooltip";

const static std::string settingPrefix = "options.";

const static std::string empty = "";
const static std::string error = "[ERROR]";

// TODO: Make the translation keys lower_snake_case

static const std::string& MakeWidgetTooltipFromCVar(const char* cVar) {
    SPDLOG_INFO("[MakeWidgetTooltipFromCVar] Start with cVar = {}", cVar);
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

const std::string& UIWidgets::WidgetOptions::GetTooltip() const {
    if (this->fromCvar) {
        return MakeWidgetTooltipFromCVar(this->tooltip.c_str());
    }

    return this->tooltip;
}