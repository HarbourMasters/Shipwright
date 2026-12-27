#include "randomizer_logic_tracker.h"

#include "location_access.h"
#include "entrance.h"
#include "../../OTRGlobals.h"
#include "logic_expression.h"
#include "randomizerEnumStrings.h"

#include <algorithm>
#include <array>
#include <deque>
#include <stack>
#include <ranges>
#include <stdexcept>
#include <utility>

#include "logic_tracker.gen.h"

class LogicStateGuard {
  public:
    LogicStateGuard() : isChild(logic->IsChild), isAdult(logic->IsAdult), atDay(logic->AtDay), atNight(logic->AtNight) {
    }

    ~LogicStateGuard() {
        logic->IsChild = isChild;
        logic->IsAdult = isAdult;
        logic->AtDay = atDay;
        logic->AtNight = atNight;
    }

  private:
    bool isChild;
    bool isAdult;
    bool atDay;
    bool atNight;
};

static std::string ToString(const value_t& value) {
    return std::visit(
        [](auto v) -> std::string {
            using V = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<V, bool>) {
                return v ? "true" : "false";
            } else if constexpr (std::is_same_v<V, condition_t>) {
                return "";
            } else if constexpr (std::is_same_v<V, EnumValue>) {
                return std::string(v.Name);
            } else {
                return std::to_string(v);
            }
        },
        value);
}

static std::string ToString(const std::optional<value_t>& value) {
    if (!value.has_value()) {
        return "";
    }
    return ToString(value.value());
}

struct ExpressionTable {
    struct ExpressionRow {
        const LogicExpression* Expression = nullptr;
        std::optional<std::vector<std::pair<ImVec4, std::string>>> DrawingSegments;
        std::vector<ExpressionRow> Children;
        std::vector<ExpressionRow> ConditionBodies;
        std::optional<value_t> ChildDay;
        std::optional<value_t> ChildNight;
        std::optional<value_t> AdultDay;
        std::optional<value_t> AdultNight;
        bool ChildrenInitialized = false;
        bool Expanded = false;
        std::string ErrorMessage;
    };

    ExpressionRow Root;
    bool CombineAll = false;
    bool CombineChild = false;
    bool CombineAdult = false;
};

struct LogicTrackerNode {
    struct Connection {
        std::string ParentName;
        RandomizerRegion ParentRandomizerRegion = RR_NONE;
        ExpressionTable ExpressionTable;

        bool ChildDayAccess = false;
        bool ChildNightAccess = false;
        bool AdultDayAccess = false;
        bool AdultNightAccess = false;
        bool IsDiscovered = true;
    };

    std::string NodeName;
    std::vector<Connection> Connections;
    size_t NodeId = -1;
    RandomizerRegion RandomizerRegion = RR_NONE;
    bool IsExample = false;
};

struct RandomizerEventInfo {
    std::string ConditionStr;
    RandomizerRegion RandomizerRegion = RR_NONE;
};

struct RegionAccessFlags {
    bool ChildDay = false;
    bool ChildNight = false;
    bool AdultDay = false;
    bool AdultNight = false;
};

static bool ApplyTimePassAccess(const Region* region, RegionAccessFlags& access) {
    if (!region->TimePass()) {
        return false;
    }

    bool updated = false;
    if ((access.ChildDay || access.ChildNight) && !(access.ChildDay && access.ChildNight)) {
        access.ChildDay = true;
        access.ChildNight = true;
        updated = true;
    }

    if ((access.AdultDay || access.AdultNight) && !(access.AdultDay && access.AdultNight)) {
        access.AdultDay = true;
        access.AdultNight = true;
        updated = true;
    }

    return updated;
}

static std::vector<RegionAccessFlags> CalculateAccessFromRoot(RandomizerRegion excludedRegion) {
    std::vector<RegionAccessFlags> access(RR_MAX);
    if (excludedRegion == RR_ROOT) {
        return access;
    }

    LogicStateGuard logicStateGuard;

    std::deque<RandomizerRegion> queue;
    const Region* root = RegionTable(RR_ROOT);
    access[RR_ROOT] = { root->childDay, root->childNight, root->adultDay, root->adultNight };
    queue.push_back(RR_ROOT);

    while (!queue.empty()) {
        RandomizerRegion regionKey = queue.front();
        queue.pop_front();

        Region* region = RegionTable(regionKey);
        logic->CurrentRegionKey = regionKey;
        const RegionAccessFlags currentAccess = access[regionKey];

        for (auto& exit : region->exits) {
            RandomizerRegion connectedKey = exit.GetConnectedRegionKey();
            if (connectedKey == RR_NONE || connectedKey == excludedRegion) {
                continue;
            }

            Region* connectedRegion = RegionTable(connectedKey);
            RegionAccessFlags& targetAccess = access[connectedKey];
            bool updated = false;

            if (currentAccess.ChildDay && exit.CheckConditionAtAgeTime(logic->IsChild, logic->AtDay) &&
                !targetAccess.ChildDay) {
                targetAccess.ChildDay = true;
                updated = true;
            }
            if (currentAccess.ChildNight && exit.CheckConditionAtAgeTime(logic->IsChild, logic->AtNight) &&
                !targetAccess.ChildNight) {
                targetAccess.ChildNight = true;
                updated = true;
            }
            if (currentAccess.AdultDay && exit.CheckConditionAtAgeTime(logic->IsAdult, logic->AtDay) &&
                !targetAccess.AdultDay) {
                targetAccess.AdultDay = true;
                updated = true;
            }
            if (currentAccess.AdultNight && exit.CheckConditionAtAgeTime(logic->IsAdult, logic->AtNight) &&
                !targetAccess.AdultNight) {
                targetAccess.AdultNight = true;
                updated = true;
            }

            updated |= ApplyTimePassAccess(connectedRegion, targetAccess);

            if (updated) {
                queue.push_back(connectedKey);
            }
        }
    }

    logic->CurrentRegionKey = RR_NONE;
    return access;
}

std::unordered_map<std::string, std::vector<RandomizerEventInfo>> randomizerEventMap;

bool expandingNode = false;
size_t expandNodeId = -1;
size_t clearNodesAfterNodeID = -1;
std::vector<LogicTrackerNode> nodes;

static ExpressionTable::ExpressionRow CreateExpressionRows(const LogicExpression* expression) {
    expression = expression->GetDisplayExpression();
    ExpressionTable::ExpressionRow row;
    row.Expression = expression;
    row.Expanded = false;
    return row;
}

static void EnsureExpressionChildren(ExpressionTable::ExpressionRow& row) {
    if (row.ChildrenInitialized || !row.Expression) {
        return;
    }
    if (!dynamic_cast<const ConditionExpression*>(row.Expression)) {
        const auto children = row.Expression->GetChildren();
        std::vector<ExpressionTable::ExpressionRow> rows;
        rows.reserve(children.size());
        for (const auto* child : children) {
            rows.emplace_back(CreateExpressionRows(child));
        }
        row.Children = std::move(rows);
    }
    row.ChildrenInitialized = true;
}

enum class AgeTime { ChildDay, ChildNight, AdultDay, AdultNight };

static void PopulateExpressionValues(ExpressionTable::ExpressionRow& row, const EvalResult& eval, AgeTime ageTime) {
    EnsureExpressionChildren(row);
    const auto& invocation = eval.Invocation;
    const auto& displayed = std::holds_alternative<condition_t>(eval.Result) && invocation ? *invocation : eval;
    std::optional<value_t> value;
    if (!std::holds_alternative<condition_t>(displayed.Result)) {
        value = displayed.Result;
    }
    if (ageTime == AgeTime::ChildDay) {
        row.ChildDay = value;
    } else if (ageTime == AgeTime::ChildNight) {
        row.ChildNight = value;
    } else if (ageTime == AgeTime::AdultDay) {
        row.AdultDay = value;
    } else if (ageTime == AgeTime::AdultNight) {
        row.AdultNight = value;
    }

    for (const auto& child : eval.Children) {
        assert(child.ChildIndex < row.Children.size());
        auto& rowChild = row.Children.at(child.ChildIndex);
        assert(rowChild.Expression == child.Expression->GetDisplayExpression());
        PopulateExpressionValues(rowChild, child, ageTime);
    }

    if (invocation) {
        auto it = std::find_if(row.ConditionBodies.begin(), row.ConditionBodies.end(), [&](const auto& existing) {
            return existing.Expression == invocation->Expression->GetDisplayExpression();
        });
        if (it == row.ConditionBodies.end()) {
            row.ConditionBodies.push_back(CreateExpressionRows(invocation->Expression));
            it = std::prev(row.ConditionBodies.end());
        }
        PopulateExpressionValues(*it, *invocation, ageTime);
    }
}

static std::tuple<bool, bool, bool> CalculateCombines(const ExpressionTable::ExpressionRow& row) {
    bool combineChild = row.ChildDay == row.ChildNight;
    bool combineAdult = row.AdultDay == row.AdultNight;
    bool combineAll = combineChild && combineAdult && row.ChildDay == row.AdultDay;
    for (const auto& child : row.Children) {
        auto [childCombineAll, childCombineChild, childCombineAdult] = CalculateCombines(child);
        combineAll &= childCombineAll;
        combineChild &= childCombineChild;
        combineAdult &= childCombineAdult;
    }
    for (const auto& body : row.ConditionBodies) {
        auto [bodyCombineAll, bodyCombineChild, bodyCombineAdult] = CalculateCombines(body);
        combineAll &= bodyCombineAll;
        combineChild &= bodyCombineChild;
        combineAdult &= bodyCombineAdult;
    }
    return { combineAll, combineChild, combineAdult };
}

static void PopulateConnectionExpression(LogicTrackerNode::Connection& connection, const LogicRootKey& key) {
    LogicStateGuard logicStateGuard;

    try {
        static const LogicRootRegistry roots(GetLogicRoots(), GetExpressionCount());
        const auto* expression = roots.GetExpression(key);
        if (!expression) {
            throw std::runtime_error("No tracker root registered for " + std::string(key.OwnerRegion) + " / " +
                                     std::string(key.Entry));
        }
        logic->IsChild = false;
        logic->IsAdult = false;
        logic->AtDay = false;
        logic->AtNight = false;

        connection.ExpressionTable.Root = CreateExpressionRows(expression);

        if (connection.ChildDayAccess) {
            logic->IsChild = true;
            logic->AtDay = true;

            VariableScope scope;
            const auto& eval = expression->Evaluate(scope);
            PopulateExpressionValues(connection.ExpressionTable.Root, eval, AgeTime::ChildDay);

            logic->IsChild = false;
            logic->AtDay = false;
        }
        if (connection.ChildNightAccess) {
            logic->IsChild = true;
            logic->AtNight = true;

            VariableScope scope;
            const auto& eval = expression->Evaluate(scope);
            PopulateExpressionValues(connection.ExpressionTable.Root, eval, AgeTime::ChildNight);

            logic->IsChild = false;
            logic->AtNight = false;
        }
        if (connection.AdultDayAccess) {
            logic->IsAdult = true;
            logic->AtDay = true;

            VariableScope scope;
            const auto& eval = expression->Evaluate(scope);
            PopulateExpressionValues(connection.ExpressionTable.Root, eval, AgeTime::AdultDay);

            logic->IsAdult = false;
            logic->AtDay = false;
        }
        if (connection.AdultNightAccess) {
            logic->IsAdult = true;
            logic->AtNight = true;

            VariableScope scope;
            const auto& eval = expression->Evaluate(scope);
            PopulateExpressionValues(connection.ExpressionTable.Root, eval, AgeTime::AdultNight);

            logic->IsAdult = false;
            logic->AtNight = false;
        }
    } catch (const std::exception& e) {
        connection.ExpressionTable.Root.ErrorMessage = std::string("Eval Error: ") + e.what();
        connection.ExpressionTable.Root.Children.clear();
        connection.ExpressionTable.Root.ConditionBodies.clear();
        connection.ExpressionTable.CombineAll = true;
        return;
    }

    auto [combineAll, combineChild, combineAdult] = CalculateCombines(connection.ExpressionTable.Root);
    connection.ExpressionTable.CombineAll = combineAll;
    connection.ExpressionTable.CombineChild = combineChild;
    connection.ExpressionTable.CombineAdult = combineAdult;
}

RandomizerCheck showRandomizerCheck = RC_UNKNOWN_CHECK;

void LogicTrackerWindow::ShowRandomizerCheck(RandomizerCheck randomizerCheck) {
    showRandomizerCheck = randomizerCheck;

    auto window = Ship::Context::GetRawInstance()->GetWindow()->GetGui()->GetGuiWindow("Logic Tracker");
    window->Show();
    ImGui::SetWindowFocus(window->GetName().c_str());
}

static void CalculateShowRandomizerCheck() {
    if (showRandomizerCheck == RC_UNKNOWN_CHECK) {
        return;
    }
    logic->CurrentCheckKey = showRandomizerCheck;

    const auto& location = Rando::StaticData::GetLocation(showRandomizerCheck);
    nodes.clear();

    LogicTrackerNode node;
    node.NodeName = "Check: " + location->GetName();
    node.NodeId = nodes.size();

    for (int randomizerRegion = RR_NONE; randomizerRegion < RR_MAX; ++randomizerRegion) {
        const auto& region = areaTable[randomizerRegion];
        for (const auto& locationAccess : region.locations) {
            if (locationAccess.GetLocation() == showRandomizerCheck) {
                logic->CurrentRegionKey = RandomizerRegion(randomizerRegion);

                LogicTrackerNode::Connection connection;
                connection.ParentName = "Region: " + region.regionName;
                connection.ParentRandomizerRegion = RandomizerRegion(randomizerRegion);
                connection.ChildDayAccess = region.childDay;
                connection.ChildNightAccess = region.childNight;
                connection.AdultDayAccess = region.adultDay;
                connection.AdultNightAccess = region.adultNight;

                PopulateConnectionExpression(connection, { LogicRootKind::Location,
                                                           EnumToString(RandomizerRegion(randomizerRegion)),
                                                           EnumToString(showRandomizerCheck) });

                node.Connections.emplace_back(std::move(connection));
                logic->CurrentRegionKey = RR_NONE;
            }
        }
    }

    nodes.emplace_back(std::move(node));

    expandNodeId = node.NodeId;

    logic->CurrentCheckKey = RC_UNKNOWN_CHECK;
    showRandomizerCheck = RC_UNKNOWN_CHECK;
}

RandomizerRegion showToRandomizerRegion = RR_NONE;
RandomizerRegion showFromRandomizerRegion = RR_NONE;

void LogicTrackerWindow::ShowRandomizerRegion(RandomizerRegion toRandomizerRegion,
                                              RandomizerRegion fromRandomizerRegion) {
    showToRandomizerRegion = toRandomizerRegion;
    showFromRandomizerRegion = fromRandomizerRegion;
}

static void CalculateShowRandomizerRegion() {
    if (showToRandomizerRegion == RR_NONE) {
        return;
    }
    logic->CurrentCheckKey = RC_UNKNOWN_CHECK;

    const auto& region = RegionTable(showToRandomizerRegion);

    LogicTrackerNode node;
    node.NodeName = "Region: " + region->regionName;
    node.NodeId = nodes.size();
    node.RandomizerRegion = showToRandomizerRegion;

    const auto accessFromRoot = CalculateAccessFromRoot(showToRandomizerRegion);

    for (const auto& entrance : region->entrances) {
        if (entrance->GetParentRegionKey() == showFromRandomizerRegion) {
            continue;
        }
        logic->CurrentRegionKey = entrance->GetParentRegionKey();

        const auto& parentRegion = entrance->GetParentRegion();

        LogicTrackerNode::Connection connection;
        connection.ParentName = "Region: " + parentRegion->regionName;
        if (entrance->IsShuffled()) {
            const auto& originalConnectedRegion = RegionTable(entrance->GetOriginalConnectedRegionKey());
            connection.ParentName += ",    Originally to: " + originalConnectedRegion->regionName;
            connection.IsDiscovered =
                Entrance_GetIsEntranceDiscovered(entrance->GetIndex()) || logic->ACProcessUndiscoveredExits;
        }
        connection.ParentRandomizerRegion = entrance->GetParentRegionKey();

        const auto& parentAccess = accessFromRoot[connection.ParentRandomizerRegion];
        connection.ChildDayAccess = parentAccess.ChildDay;
        connection.ChildNightAccess = parentAccess.ChildNight;
        connection.AdultDayAccess = parentAccess.AdultDay;
        connection.AdultNightAccess = parentAccess.AdultNight;

        PopulateConnectionExpression(connection, { LogicRootKind::Exit, EnumToString(entrance->GetParentRegionKey()),
                                                   EnumToString(entrance->GetOriginalConnectedRegionKey()) });

        node.Connections.emplace_back(std::move(connection));
        logic->CurrentRegionKey = RR_NONE;
    }

    nodes.emplace_back(std::move(node));

    expandNodeId = node.NodeId;

    showToRandomizerRegion = RR_NONE;
    showFromRandomizerRegion = RR_NONE;
}

std::string showEvent = "";

void LogicTrackerWindow::ShowRandomizerEvent(const std::string& event) {
    showEvent = event;
}

static void CalculateShowRandomizerEvent() {
    if (showEvent.empty()) {
        return;
    }

    const auto& events = randomizerEventMap.find(showEvent);
    if (events == randomizerEventMap.end()) {
        return;
    }
    logic->CurrentCheckKey = RC_UNKNOWN_CHECK;

    LogicTrackerNode node;
    node.NodeName = "Event: " + showEvent;
    node.NodeId = nodes.size();

    for (const auto& eventInfo : events->second) {
        logic->CurrentRegionKey = eventInfo.RandomizerRegion;
        const auto& region = areaTable[eventInfo.RandomizerRegion];

        LogicTrackerNode::Connection connection;
        connection.ParentName = "Region: " + region.regionName;
        connection.ParentRandomizerRegion = eventInfo.RandomizerRegion;
        connection.ChildDayAccess = region.childDay;
        connection.ChildNightAccess = region.childNight;
        connection.AdultDayAccess = region.adultDay;
        connection.AdultNightAccess = region.adultNight;

        PopulateConnectionExpression(connection,
                                     { LogicRootKind::Event, EnumToString(eventInfo.RandomizerRegion), showEvent });

        node.Connections.emplace_back(std::move(connection));
        logic->CurrentRegionKey = RR_NONE;
    }

    nodes.emplace_back(std::move(node));

    expandNodeId = node.NodeId;

    showEvent.clear();
}

static bool HasExpressionChildren(ExpressionTable::ExpressionRow& row) {
    if (dynamic_cast<const ParameterExpression*>(row.Expression)) {
        EnsureExpressionChildren(row);
        for (auto& child : row.Children) {
            if (HasExpressionChildren(child)) {
                return true;
            }
        }
    } else if (row.Expression && !dynamic_cast<const ConditionExpression*>(row.Expression) &&
               !dynamic_cast<const InvokeExpression*>(row.Expression) && !row.Expression->GetChildren().empty()) {
        return true;
    }
    return !row.ConditionBodies.empty();
}

static void DrawExpressionText(ExpressionTable::ExpressionRow& row, size_t startColorIndex) {
    if (!row.DrawingSegments) {
        row.DrawingSegments = row.Expression->GetDrawingSegments(startColorIndex);
    }
    LogicExpression::DrawSegments(*row.DrawingSegments);
}

static void DrawExpressionRow(const LogicTrackerNode& node, const ExpressionTable& table,
                              ExpressionTable::ExpressionRow& row, int level, size_t startColorIndex = 0);

static void DrawExpressionChildren(const LogicTrackerNode& node, const ExpressionTable& table,
                                   ExpressionTable::ExpressionRow& row, int level, size_t startColorIndex) {
    EnsureExpressionChildren(row);
    if (!dynamic_cast<const InvokeExpression*>(row.Expression)) {
        for (size_t i = 0; i < row.Children.size(); ++i) {
            auto& child = row.Children[i];
            const auto childColorIndex = row.Expression->GetChildColorIndex(i, startColorIndex);
            if (dynamic_cast<const ParameterExpression*>(row.Expression)) {
                DrawExpressionChildren(node, table, child, level, childColorIndex);
            } else {
                DrawExpressionRow(node, table, child, level, childColorIndex);
            }
        }
    }
    for (auto& body : row.ConditionBodies) {
        DrawExpressionRow(node, table, body, level, startColorIndex);
    }
}

static void DrawExpressionRow(const LogicTrackerNode& node, const ExpressionTable& table,
                              ExpressionTable::ExpressionRow& row, int level, size_t startColorIndex) {
    if (dynamic_cast<const MatchArmPatterns*>(row.Expression) && row.Expression->GetChildren().empty()) {
        return;
    }

    bool hasChildren = false;
    const ValueExpression* eventValue = nullptr;
    if (row.Expression && row.ErrorMessage.empty()) {
        try {
            hasChildren = HasExpressionChildren(row);
            const LogicExpression* operand = row.Expression;
            if (const auto* call = dynamic_cast<const ExternFunctionCallExpression*>(operand);
                call && call->GetFunctionName() == "flag") {
                operand = call->GetChildren()[0]->GetDisplayExpression();
            }
            while (dynamic_cast<const ParameterExpression*>(operand)) {
                operand = operand->GetChildren()[0]->GetDisplayExpression();
            }
            const auto* value = dynamic_cast<const ValueExpression*>(operand);
            if (value && value->IsEvent()) {
                eventValue = value;
            }
        } catch (const std::exception& e) {
            row.ErrorMessage = std::string("Expression Error: ") + e.what();
            row.Expanded = false;
        }
    }

    ImGui::TableNextRow();
    ImGui::PushID(&row);
    ImGui::PushFont(OTRGlobals::Instance->fontMono);
    if (level > 0) {
        ImGui::Indent(20.0f);
    }

    ImGui::TableNextColumn();
    if (!row.Expression) {
        ImGui::BeginDisabled();
        ImGui::Button("- ");
        ImGui::EndDisabled();

        ImGui::TableNextColumn();
        ImGui::TextWrapped("%s", row.ErrorMessage.c_str());

        ImGui::TableNextColumn();
        ImGui::TextUnformatted("");

        if (level > 0) {
            ImGui::Unindent(20.0f);
        }
        ImGui::PopFont();
        ImGui::PopID();
        return;
    }

    if (hasChildren) {
        if (ImGui::Button(std::to_string(level).c_str())) {
            row.Expanded = !row.Expanded;
        }
    } else {
        ImGui::BeginDisabled();
        ImGui::Button(std::to_string(level).c_str());
        ImGui::EndDisabled();
    }

    if (eventValue) {
        std::string identifier = eventValue->ToString();
        auto it = randomizerEventMap.find(identifier);
        if (it != randomizerEventMap.end()) {
            ImGui::SameLine();
            ImGui::BeginDisabled(node.IsExample);
            if (ImGui::Button(ICON_FA_COGS)) {
                LogicTrackerWindow::ShowRandomizerEvent(identifier);
                clearNodesAfterNodeID = node.NodeId;
            }
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                ImGui::SetTooltip("Show Event Logic");
            }
        }
    }

    ImGui::TableNextColumn();
    if (row.ErrorMessage.empty()) {
        try {
            DrawExpressionText(row, startColorIndex);
        } catch (const std::exception& e) {
            row.ErrorMessage = std::string("Expression Error: ") + e.what();
            row.Expanded = false;
        }
    }
    if (!row.ErrorMessage.empty()) {
        ImGui::TextWrapped("%s", row.ErrorMessage.c_str());
    }

    ImGui::TableNextColumn();
    ImGui::TextUnformatted(ToString(row.ChildDay).c_str());

    if (!table.CombineAll) {
        if (!table.CombineChild) {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(ToString(row.ChildNight).c_str());
        }

        ImGui::TableNextColumn();
        ImGui::TextUnformatted(ToString(row.AdultDay).c_str());

        if (!table.CombineAdult) {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(ToString(row.AdultNight).c_str());
        }
    }

    if (row.Expanded && row.ErrorMessage.empty()) {
        try {
            DrawExpressionChildren(node, table, row, level + 1, startColorIndex);
        } catch (const std::exception& e) {
            row.ErrorMessage = std::string("Expression Error: ") + e.what();
            row.Expanded = false;
        }
    }

    if (level > 0) {
        ImGui::Unindent(20.0f);
    }
    ImGui::PopFont();
    ImGui::PopID();
}

static void DrawExpressionTable(const LogicTrackerNode& node, ExpressionTable& table) {
    int columnCount = 3;
    if (!table.CombineAll) {
        if (!table.CombineChild) {
            columnCount += 1;
        }
        columnCount += 1;
        if (!table.CombineAdult) {
            columnCount += 1;
        }
    }

    ImGui::PushID(&table);
    if (ImGui::BeginTable("", columnCount,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_IndentEnable | ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Expression", ImGuiTableColumnFlags_WidthStretch);
        if (table.CombineAll) {
            ImGui::TableSetupColumn("All", ImGuiTableColumnFlags_WidthFixed);
        } else {
            if (table.CombineChild) {
                ImGui::TableSetupColumn("Child", ImGuiTableColumnFlags_WidthFixed);
            } else {
                ImGui::TableSetupColumn("Child Day", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Child Night", ImGuiTableColumnFlags_WidthFixed);
            }
            if (table.CombineAdult) {
                ImGui::TableSetupColumn("Adult", ImGuiTableColumnFlags_WidthFixed);
            } else {
                ImGui::TableSetupColumn("Adult Day", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Adult Night", ImGuiTableColumnFlags_WidthFixed);
            }
        }
        ImGui::TableHeadersRow();

        DrawExpressionRow(node, table, table.Root, 0);

        ImGui::EndTable();
    }
    ImGui::PopID();
}

static void DrawNodeConnection(const LogicTrackerNode& node, LogicTrackerNode::Connection& connection) {
    DrawExpressionTable(node, connection.ExpressionTable);
}

static std::string GetAccessString(const LogicTrackerNode::Connection& connection) {
    std::string access = "";
    if (connection.ChildDayAccess && connection.ChildNightAccess && connection.AdultDayAccess &&
        connection.AdultNightAccess) {
        access += "All";
    } else if (connection.ChildDayAccess || connection.ChildNightAccess || connection.AdultDayAccess ||
               connection.AdultNightAccess) {
        std::vector<std::string> accessParts;
        if (connection.ChildDayAccess && connection.ChildNightAccess) {
            accessParts.push_back("Child");
        } else {
            if (connection.ChildDayAccess) {
                accessParts.push_back("Child Day");
            }
            if (connection.ChildNightAccess) {
                accessParts.push_back("Child Night");
            }
        }
        if (connection.AdultDayAccess && connection.AdultNightAccess) {
            accessParts.push_back("Adult");
        } else {
            if (connection.AdultDayAccess) {
                accessParts.push_back("Adult Day");
            }
            if (connection.AdultNightAccess) {
                accessParts.push_back("Adult Night");
            }
        }
        if (!accessParts.empty()) {
            for (size_t i = 0; i < accessParts.size(); ++i) {
                if (i > 0) {
                    access += ", ";
                }
                access += accessParts[i];
            }
        }
    } else {
        access = "None";
    }
    return access;
}

static std::string GetAvailableString(const LogicTrackerNode::Connection& connection) {
    const auto& expressionRow = connection.ExpressionTable.Root;

    bool childDay = ToBool(expressionRow.ChildDay);
    bool childNight = ToBool(expressionRow.ChildNight);
    bool adultDay = ToBool(expressionRow.AdultDay);
    bool adultNight = ToBool(expressionRow.AdultNight);

    std::string available = "";
    if (childDay && childNight && adultDay && adultNight) {
        available = "All";
    } else if (childDay || childNight || adultDay || adultNight) {
        std::vector<std::string> availableParts;
        if (childDay && childNight) {
            availableParts.push_back("Child");
        } else {
            if (childDay) {
                availableParts.push_back("Child Day");
            }
            if (childNight) {
                availableParts.push_back("Child Night");
            }
        }
        if (adultDay && adultNight) {
            availableParts.push_back("Adult");
        } else {
            if (adultDay) {
                availableParts.push_back("Adult Day");
            }
            if (adultNight) {
                availableParts.push_back("Adult Night");
            }
        }
        if (!availableParts.empty()) {
            for (size_t i = 0; i < availableParts.size(); ++i) {
                if (i > 0) {
                    available += ", ";
                }
                available += availableParts[i];
            }
        }
    } else {
        available = "None";
    }
    return available;
}

static void DrawNode(LogicTrackerNode& node) {
    ImGui::PushID(static_cast<int>(node.NodeId));

    if (node.IsExample) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    } else if (expandingNode) {
        ImGui::SetNextItemOpen(expandNodeId == node.NodeId, ImGuiCond_Always);
    }

    bool nodeOpen = ImGui::CollapsingHeader(("To " + node.NodeName).c_str(),
                                            ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAvailWidth);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show Connections");
    }

    if (nodeOpen) {
        ImGui::Indent(25.0f);

        for (int i = 0; i < node.Connections.size(); i++) {
            auto& connection = node.Connections[i];
            ImGui::PushID(connection.ParentName.c_str());

            if (!connection.IsDiscovered) {
                ImGui::BeginDisabled();
                ImGui::CollapsingHeader("Undiscovered Entrance",
                                        ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAvailWidth);
                ImGui::EndDisabled();
                ImGui::PopID();
                continue;
            }

            if (node.IsExample) {
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            } else if (expandingNode && node.Connections.size() == 1) {
                ImGui::SetNextItemOpen(expandNodeId == node.NodeId, ImGuiCond_Always);
            }

            const float connectionRight = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
            bool connectionOpen =
                ImGui::CollapsingHeader(("From " + connection.ParentName).c_str(),
                                        ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_SpanAvailWidth);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Show Connection Logic");
            }

            std::string accessString = GetAccessString(connection);
            std::string availableString = GetAvailableString(connection);

            std::string accessAvailable = accessString == availableString
                                              ? availableString
                                              : accessString + " " ICON_FA_ARROW_RIGHT " " + availableString;

            const float gearWidth = ImGui::CalcTextSize(ICON_FA_COGS).x + ImGui::GetStyle().FramePadding.x * 2.0f;
            const float accessX = connectionRight - ImGui::CalcTextSize(accessAvailable.c_str()).x -
                                  ImGui::GetStyle().ItemSpacing.x - gearWidth;
            ImGui::SameLine(std::max(ImGui::GetCursorPosX(), accessX));
            ImGui::TextUnformatted(accessAvailable.c_str());
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Connection Access " ICON_FA_ARROW_RIGHT " Available");
            }

            ImGui::SameLine();
            ImGui::BeginDisabled(node.IsExample);
            if (ImGui::Button(ICON_FA_COGS)) {
                LogicTrackerWindow::ShowRandomizerRegion(connection.ParentRandomizerRegion, node.RandomizerRegion);
                clearNodesAfterNodeID = node.NodeId;
            }
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                ImGui::SetTooltip("Show Region Logic");
            }

            if (connectionOpen) {
                DrawNodeConnection(node, connection);
            }

            ImGui::PopID();
        }

        ImGui::Unindent(25.0f);
    }

    ImGui::PopID();
}

static void PopulateRandomizerEventMap() {
    if (!randomizerEventMap.empty()) {
        return;
    }
    for (int i = RR_NONE; i < RR_MAX; i++) {
        for (const auto& event : areaTable[i].events) {
            const auto& eventStr = event.GetEventStr();
            auto it = randomizerEventMap.find(eventStr);
            auto eventInfo = RandomizerEventInfo{ event.GetConditionStr(), RandomizerRegion(i) };
            if (it != randomizerEventMap.end()) {
                it->second.emplace_back(std::move(eventInfo));
            } else {
                randomizerEventMap.emplace(eventStr, std::vector<RandomizerEventInfo>{ std::move(eventInfo) });
            }
        }
    }
}

void LogicTrackerWindow::DrawElement() {
    if (expandNodeId != -1) {
        expandingNode = true;
    }

    for (LogicTrackerNode& node : nodes) {
        DrawNode(node);
    }

    if (expandingNode) {
        expandNodeId = -1;
        expandingNode = false;
    }

    if (clearNodesAfterNodeID != -1) {
        while (nodes.back().NodeId > clearNodesAfterNodeID) {
            nodes.pop_back();
        }
        clearNodesAfterNodeID = -1;
    }
}

void LogicTrackerWindow::InitElement() {
}

void LogicTrackerWindow::UpdateElement() {
    PopulateRandomizerEventMap();
    CalculateShowRandomizerCheck();
    CalculateShowRandomizerRegion();
    CalculateShowRandomizerEvent();
}

static LogicExpression* GetExampleExpressions(index_t index) {
    static std::unordered_map<index_t, std::unique_ptr<LogicExpression>> cache;
    auto cacheResult = cache.find(index);
    if (cacheResult != cache.end()) {
        return cacheResult->second.get();
    }

    // clang-format off
    auto createExpression = [](index_t index) -> std::unique_ptr<LogicExpression> {
        auto empty = [](std::span<EvalResult>) -> value_t { throw std::logic_error("User guide results are supplied explicitly."); };
        switch (index) {
            case 0: return std::make_unique<AndExpression>(std::vector<index_t>{1, 2, 3});
            case 1: return std::make_unique<ExternFunctionCallExpression>(empty, "can_get_night_time_gs", std::vector<index_t>{});
            case 2: return std::make_unique<ExternFunctionCallExpression>(empty, "is_adult", std::vector<index_t>{});
            case 3: return std::make_unique<OrExpression>(std::vector<index_t>{4, 5, 6});
            case 4: return std::make_unique<AndExpression>(std::vector<index_t>{7, 8});
            case 5: return std::make_unique<ExternFunctionCallExpression>(empty, "can_use", std::vector<index_t>{9});
            case 6: return std::make_unique<AndExpression>(std::vector<index_t>{10, 11});
            case 7: return std::make_unique<ExternFunctionCallExpression>(empty, "bean_planted", std::vector<index_t>{12});
            case 8: return std::make_unique<ExternFunctionCallExpression>(empty, "can_attack", std::vector<index_t>{});
            case 9: return std::make_unique<ParameterExpression>(0, "item", 13);
            case 10: return std::make_unique<ExternFunctionCallExpression>(empty, "trick", std::vector<index_t>{14});
            case 11: return std::make_unique<ExternFunctionCallExpression>(empty, "can_use", std::vector<index_t>{15});
            case 12: return std::make_unique<ParameterExpression>(0, "event", 16);
            case 13: return std::make_unique<ValueExpression>([](VariableScope&) -> value_t { return EnumValue{RG_LONGSHOT, "RG_LONGSHOT"}; }, "RG_LONGSHOT", false);
            case 14: return std::make_unique<ParameterExpression>(0, "trick", 17);
            case 15: return std::make_unique<ParameterExpression>(0, "item", 18);
            case 16: return std::make_unique<ValueExpression>([](VariableScope&) -> value_t { return EnumValue{LOGIC_PLANT_DESERT_COLOSSUS_BEAN, "LOGIC_PLANT_DESERT_COLOSSUS_BEAN"}; }, "LOGIC_PLANT_DESERT_COLOSSUS_BEAN", false);
            case 17: return std::make_unique<ValueExpression>([](VariableScope&) -> value_t { return EnumValue{RT_COLOSSUS_GS, "RT_COLOSSUS_GS"}; }, "RT_COLOSSUS_GS", false);
            case 18: return std::make_unique<ValueExpression>([](VariableScope&) -> value_t { return EnumValue{RG_HOOKSHOT, "RG_HOOKSHOT"}; }, "RG_HOOKSHOT", false);

            default: throw std::out_of_range("Invalid tracker expression index.");
        }
    };
    // clang-format on

    std::unique_ptr<LogicExpression> e = createExpression(index);
    e->SetResolver(GetExampleExpressions);
    auto ptr = e.get();
    cache.emplace(index, std::move(e));
    return ptr;
}

static ExpressionTable::ExpressionRow CreateUserGuideRow(index_t index, bool expand, std::optional<value_t> childDay,
                                                         std::optional<value_t> childNight,
                                                         std::optional<value_t> adultDay,
                                                         std::optional<value_t> adultNight,
                                                         std::vector<ExpressionTable::ExpressionRow> children = {}) {
    ExpressionTable::ExpressionRow row;
    row.Expanded = expand;
    row.Expression = GetExampleExpressions(index);
    row.ChildDay = std::move(childDay);
    row.ChildNight = std::move(childNight);
    row.AdultDay = std::move(adultDay);
    row.AdultNight = std::move(adultNight);
    row.Children = std::move(children);
    row.ChildrenInitialized = true;
    return row;
}

static LogicTrackerNode CreateUserGuideNode(size_t id, const char* name, ExpressionTable::ExpressionRow root,
                                            RandomizerRegion sourceRegion = RR_KAKARIKO_VILLAGE,
                                            const char* sourceName = "Kakariko Village") {
    LogicTrackerNode node;
    node.NodeId = id;
    node.NodeName = name;
    node.IsExample = true;

    LogicTrackerNode::Connection connection;
    connection.ParentName = "Region: " + std::string(sourceName);
    connection.ParentRandomizerRegion = sourceRegion;
    connection.ChildDayAccess = true;
    connection.ChildNightAccess = true;
    connection.AdultDayAccess = true;
    connection.AdultNightAccess = true;

    connection.ExpressionTable.Root = std::move(root);
    auto [combineAll, combineChild, combineAdult] = CalculateCombines(connection.ExpressionTable.Root);
    connection.ExpressionTable.CombineAll = combineAll;
    connection.ExpressionTable.CombineChild = combineChild;
    connection.ExpressionTable.CombineAdult = combineAdult;

    node.Connections.emplace_back(std::move(connection));
    return node;
}

void LogicTrackerUserGuideWindow::DrawElement() {
    // clang-format off
    static auto examples = [] {
        return std::to_array({
            CreateUserGuideNode(0, "Check: Colossus GS Hill",
                CreateUserGuideRow(0, false, false, false, true, true, {
                    CreateUserGuideRow(1, false, false, false, true, true),
                    CreateUserGuideRow(2, false, false, false, true, true),
                    CreateUserGuideRow(3, false, false, false, true, true, {
                        CreateUserGuideRow(4, false, false, false, true, true, {
                            CreateUserGuideRow(7, false, false, false, true, true),
                            CreateUserGuideRow(8, false, false, false, true, true)
                        }),
                        CreateUserGuideRow(5, false, false, false, false, false, {
                            CreateUserGuideRow(9, false, false, false, false, false, {
                                CreateUserGuideRow(13, false, false, false, false, false)
                            })
                        }),
                        CreateUserGuideRow(6, false, false, false, true, true, {
                            CreateUserGuideRow(10, false, false, false, true, true, {
                                CreateUserGuideRow(14, false, false, false, true, true, {
                                    CreateUserGuideRow(17, false, false, false, true, true)
                                })
                            }),
                            CreateUserGuideRow(11, false, false, false, true, true, {
                                CreateUserGuideRow(15, false, false, false, true, true, {
                                    CreateUserGuideRow(18, false, false, false, true, true)
                                })
                            })
                        })
                    })
                }), RR_DESERT_COLOSSUS, "Desert Colossus"),
            CreateUserGuideNode(1, "Check: Colossus GS Hill",
                CreateUserGuideRow(0, true, false, false, true, true, {
                    CreateUserGuideRow(1, false, false, false, true, true),
                    CreateUserGuideRow(2, false, false, false, true, true),
                    CreateUserGuideRow(3, false, false, false, true, true, {
                        CreateUserGuideRow(4, false, false, false, true, true, {
                            CreateUserGuideRow(7, false, false, false, true, true),
                            CreateUserGuideRow(8, false, false, false, true, true)
                        }),
                        CreateUserGuideRow(5, false, false, false, false, false, {
                            CreateUserGuideRow(9, false, false, false, false, false, {
                                CreateUserGuideRow(13, false, false, false, false, false)
                            })
                        }),
                        CreateUserGuideRow(6, false, false, false, true, true, {
                            CreateUserGuideRow(10, false, false, false, true, true, {
                                CreateUserGuideRow(14, false, false, false, true, true, {
                                    CreateUserGuideRow(17, false, false, false, true, true)
                                })
                            }),
                            CreateUserGuideRow(11, false, false, false, true, true, {
                                CreateUserGuideRow(15, false, false, false, true, true, {
                                    CreateUserGuideRow(18, false, false, false, true, true)
                                })
                            })
                        })
                    })
                }), RR_DESERT_COLOSSUS, "Desert Colossus"),
            CreateUserGuideNode(2, "Check: Colossus GS Hill",
                CreateUserGuideRow(0, true, false, false, true, true, {
                    CreateUserGuideRow(1, false, false, false, true, true),
                    CreateUserGuideRow(2, false, false, false, true, true),
                    CreateUserGuideRow(3, true, false, false, true, true, {
                        CreateUserGuideRow(4, false, false, false, true, true, {
                            CreateUserGuideRow(7, false, false, false, true, true),
                            CreateUserGuideRow(8, false, false, false, true, true)
                        }),
                        CreateUserGuideRow(5, false, false, false, false, false, {
                            CreateUserGuideRow(9, false, false, false, false, false, {
                                CreateUserGuideRow(13, false, false, false, false, false)
                            })
                        }),
                        CreateUserGuideRow(6, false, false, false, true, true, {
                            CreateUserGuideRow(10, false, false, false, true, true, {
                                CreateUserGuideRow(14, false, false, false, true, true, {
                                    CreateUserGuideRow(17, false, false, false, true, true)
                                })
                            }),
                            CreateUserGuideRow(11, false, false, false, true, true, {
                                CreateUserGuideRow(15, false, false, false, true, true, {
                                    CreateUserGuideRow(18, false, false, false, true, true)
                                })
                            })
                        })
                    })
                }), RR_DESERT_COLOSSUS, "Desert Colossus"),
        });
    }();
    // clang-format on

    const auto drawBullet = [](const char* text) {
        ImGui::Bullet();
        ImGui::SameLine();
        ImGui::TextWrapped("%s", text);
    };

    ImGui::TextWrapped(
        "The Logic Tracker allows viewing of the logic statements used by the game to determine whether the player can "
        "access a specific check, region, or event. Due to the nature of OoT randomization, with many different ways "
        "to reach areas and obtain checks, logic statements can be quite complex. As an example, we'll start with a "
        "random check: the Gold Skulltula atop the hill in the center of Desert Colossus.");

    ImGui::Spacing();
    DrawNode(examples[0]);

    ImGui::TextWrapped("At the top is the name of the target check - \"Colossus GS Hill\". Below this, regions the "
                       "check is accessible from are shown. Checks will only show one region, but when viewing region "
                       "logic there may be multiple - more on that later.");
    ImGui::Spacing();
    ImGui::TextWrapped("For now, the check is accessible from one region - \"Desert Colossus\". Below the region "
                       "header is a table showing the logic evaluation.");
    ImGui::Spacing();
    ImGui::TextWrapped(
        "In the center of the table is the logic expression itself. This is the rule which the game evaluates to "
        "determine if a check is accessible. This statement is comprised of three smaller sub-statements which are "
        "evaluated together as AND statements - the check is only accessible if all three of the sub-statements are "
        "true. By clicking on the number 0 to the left - the level - this whole statement can be separated into these "
        "three individual \"level 1\" sub-statements:");

    ImGui::Spacing();
    DrawNode(examples[1]);

    ImGui::TextWrapped("Since these level 1 statements are separated by AND, the check is only accessible if all of "
                       "the following are true:");
    drawBullet("can_get_night_time_gs(): This statement tells the game that this Skulltula only spawns at night "
               "(important for optional settings and day/night availability, more on that later).");
    drawBullet("is_adult(): Link is currently Adult - this GS doesn't appear as Child.");
    drawBullet("(bean_planted(LOGIC_PLANT_DESERT_COLOSSUS_BEAN) and can_attack()) or can_use(RG_LONGSHOT) or "
               "(trick(RT_COLOSSUS_GS) and can_use(RG_HOOKSHOT))");
    ImGui::Spacing();
    ImGui::TextWrapped("This final statement is important, as it determines what items and abilities Link must have "
                       "obtained in order to get this check. Just like the level 0 statement, this statement can also "
                       "be broken down into its components by clicking on the level number to the left:");

    ImGui::Spacing();
    DrawNode(examples[2]);

    ImGui::TextWrapped("This can significantly improve the readability of complex statements (nested brackets are VERY "
                       "hard to parse properly). Additionally, to aid readability, each sub-statement uses a different "
                       "color. For example, in the level 0 statement, each level 1 statement is a different color.");
    ImGui::TextWrapped("An evaluated condition can also be expanded to show the expression it invoked. Conditions "
                       "that were not evaluated have no invoked expression to show.");
    ImGui::Spacing();
    ImGui::TextWrapped("To reach this check, we need one of the following:");
    drawBullet(
        "bean_planted(event: LOGIC_PLANT_DESERT_COLOSSUS_BEAN) and can_attack(): This GS can be obtained by planting "
        "the Colossus bean, riding it to the hill, jumping off, and killing the Skulltula. The can_attack() term "
        "determines whether you have a valid damage source with which to kill the Skulltula: since you're standing "
        "next to it, any damage source allowed by the game's logic will work.");
    drawBullet("can_use(item: RG_LONGSHOT): The GS can be killed from the ground with the Longshot, which can "
               "then be used to grab the item it drops.");
    drawBullet("trick(key: RT_COLOSSUS_GS) and can_use(item: RG_HOOKSHOT): With the trick \"Colossus Hill GS "
               "with Hookshot\" enabled, this Skulltula can be killed with only the Hookshot.");
    ImGui::Spacing();
    ImGui::TextWrapped(
        "These three statements describe the ways the game considers whether Link can collect the item with his "
        "current gear. Because they are joined by OR, the check is accessible if any one of them is true. The game "
        "does not prefer one valid method over another; it only determines whether at least one method is available.");
    ImGui::Spacing();
    ImGui::TextWrapped("Let's return to the table, keeping the current expanded statements. On the right side is the "
                       "game's evaluation of the check's accessibility.");
}

void LogicTrackerUserGuideWindow::InitElement() {
}

void LogicTrackerUserGuideWindow::UpdateElement() {
}
