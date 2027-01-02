#ifdef USE_RETROACHIEVEMENTS

#include "Menu.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <SDL2/SDL.h>
#include <libultraship/libultraship.h>
#include <fast/Fast3dGui.h>
#include <imgui_internal.h>

#include "Badges.h"
#include "Library.h"
#include "Port/UI.h"
#include "RetroAchievements.h"
#include "Sounds.h"

namespace RetroAchievements::Menu {

namespace {

class IndicatorWindow : public Ship::GuiWindow {
  public:
    using GuiWindow::GuiWindow;

    void InitElement() override {
    }
    void DrawElement() override {
    }
    void UpdateElement() override {
    }
    void Draw() override;
};

std::string sUsername;
std::string sPassword;
bool sAddingAccount = false;
bool sForgetPressed = false;
std::string sSelectedAccount;
uint32_t sOpenGame = 0;
bool sDownloadAllAsked = false;
size_t sQueuedBefore = 0;

void DrawTexture(const char* texture, float size) {
    if (texture == nullptr) {
        ImGui::Dummy(ImVec2(size, size));
        return;
    }
    auto gui = std::static_pointer_cast<Fast::Fast3dGui>(Ship::Context::GetRawInstance()->GetWindow()->GetGui());
    ImGui::Image(gui->GetTextureByName(texture), ImVec2(size, size));
}

void TextWrappedColored(const ImVec4& color, const std::string& text) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextColored(color, "%s", text.c_str());
    ImGui::PopTextWrapPos();
}

void TextWrappedDisabled(const std::string& text) {
    TextWrappedColored(ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), text);
}

void LoginError() {
    const std::string error = GetLoginError();
    if (error.empty()) {
        return;
    }
    TextWrappedColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Yellow), error);
    if (UIWidgets::Button("Dismiss##LoginError", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
        DismissLoginError();
    }
}

bool LoadError(const std::string& error) {
    TextWrappedColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), error);
    return UIWidgets::Button("Retry", UIWidgets::ButtonOptions().Size(UIWidgets::Sizes::Inline));
}

void LoginForm(LoginState state) {
    ImGui::SeparatorText("Log In");
    ImGui::TextWrapped("%s plays in casual mode and never stores your password.", Port::Name().c_str());
    ImGui::Spacing();

    ImGui::BeginDisabled(state == LoginState::LoggingIn);
    ImGui::Text("Username");
    UIWidgets::InputString("##RAUsername", &sUsername, UIWidgets::InputOptions().Color(THEME_COLOR));
    ImGui::Text("Password");
    UIWidgets::InputString("##RAPassword", &sPassword, UIWidgets::InputOptions().IsSecret(true).Color(THEME_COLOR));
    ImGui::Spacing();

    ImGui::BeginDisabled(sUsername.empty() || sPassword.empty());
    if (UIWidgets::Button(state == LoginState::LoggingIn ? "Logging In..." : "Log In",
                          UIWidgets::ButtonOptions().Color(UIWidgets::Colors::Green))) {
        Login(sUsername, sPassword);
        sPassword.clear();
        sAddingAccount = false;
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    LoginError();
}

ImVec2 HalfRow() {
    return ImVec2((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2, 0);
}

float IconSize() {
    return ImGui::GetFontSize() * 3.0f;
}

void SavedAccounts(const std::string& current) {
    std::vector<std::string> others;
    for (const std::string& name : GetAccounts()) {
        if (name != current) {
            others.push_back(name);
        }
    }
    if (others.empty()) {
        return;
    }
    if (std::find(others.begin(), others.end(), sSelectedAccount) == others.end()) {
        sSelectedAccount = others.front();
    }

    ImGui::SeparatorText("Saved Accounts");
    ImGui::BeginDisabled(GetLoginState() == LoginState::LoggingIn);
    UIWidgets::PushStyleCombobox(THEME_COLOR);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (ImGui::BeginCombo("##SavedAccount", sSelectedAccount.c_str())) {
        for (const std::string& name : others) {
            if (ImGui::Selectable(name.c_str(), name == sSelectedAccount)) {
                sSelectedAccount = name;
            }
        }
        ImGui::EndCombo();
    }
    UIWidgets::PopStyleCombobox();

    const ImVec2 half = HalfRow();
    if (UIWidgets::Button(current.empty() ? "Log In##SavedAccount" : "Switch##SavedAccount",
                          UIWidgets::ButtonOptions().Size(half).Color(THEME_COLOR))) {
        SwitchAccount(sSelectedAccount);
    }
    ImGui::SameLine();
    if (UIWidgets::Button("Forget##SavedAccount",
                          UIWidgets::ButtonOptions().Size(half).Color(UIWidgets::Colors::Red))) {
        ForgetAccount(sSelectedAccount);
    }
    ImGui::EndDisabled();
}

void ForgetAllButton() {
    if (GetAccounts().empty()) {
        return;
    }
    ImGui::Spacing();
    ImGui::BeginDisabled(GetLoginState() == LoginState::LoggingIn);
    if (UIWidgets::Button(sForgetPressed ? "Press Again to Forget All Accounts" : "Forget All Accounts",
                          UIWidgets::ButtonOptions()
                              .Color(UIWidgets::Colors::Red)
                              .Tooltip("Deletes every saved login and avatar on this computer. Changing your "
                                       "RetroAchievements password revokes the login everywhere."))) {
        if (sForgetPressed) {
            ForgetAllAccounts();
        }
        sForgetPressed = !sForgetPressed;
    }
    if (!ImGui::IsItemHovered()) {
        sForgetPressed = false;
    }
    ImGui::EndDisabled();
}

void DeviceLogin(LoginState state) {
    ImGui::SeparatorText("Account");
    const std::vector<std::string> accounts = GetAccounts();
    if (accounts.empty()) {
        TextWrappedDisabled("Log in to RetroAchievements in your device's settings.");
    } else {
        ImGui::BeginDisabled(state == LoginState::LoggingIn);
        if (UIWidgets::Button(state == LoginState::LoggingIn ? "Logging In..."
                                                             : ("Log In as " + accounts.front()).c_str(),
                              UIWidgets::ButtonOptions().Color(UIWidgets::Colors::Green))) {
            SwitchAccount(accounts.front());
        }
        ImGui::EndDisabled();
    }
    LoginError();
}

std::string Date(time_t time) {
    char date[32] = {};
    std::strftime(date, sizeof(date), "%b %d, %Y", std::localtime(&time));
    return date;
}

std::string WithoutMissingGlyphs(const std::string& text) {
    ImFont* font = ImGui::GetFont();
    std::string kept;
    const char* end = text.c_str() + text.size();
    for (const char* at = text.c_str(); at < end;) {
        unsigned int c = 0;
        const int length = ImTextCharFromUtf8(&c, at, end);
        if (font->FindGlyphNoFallback((ImWchar)c) != nullptr) {
            kept.append(at, length);
        }
        at += length;
    }
    return kept;
}

void TypeTag(uint8_t type) {
    switch (type) {
        case RC_CLIENT_ACHIEVEMENT_TYPE_MISSABLE: {
            ImGui::SameLine();
            ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), "Missable");
        } break;
        case RC_CLIENT_ACHIEVEMENT_TYPE_PROGRESSION: {
            ImGui::SameLine();
            ImGui::TextDisabled("Progression");
        } break;
        case RC_CLIENT_ACHIEVEMENT_TYPE_WIN: {
            ImGui::SameLine();
            ImGui::TextDisabled("Win Condition");
        } break;
        default: {
            break;
        }
    }
}

void Achievement(const Library::Achievement& achievement) {
    ImGui::PushID((int)achievement.id);
    DrawTexture(Badges::Texture(achievement.unlocked ? achievement.badge : achievement.badge + "_lock"), IconSize());
    ImGui::SameLine();
    ImGui::BeginGroup();
    if (ImGui::TextLink(achievement.title.c_str())) {
        SDL_OpenURL(("https://retroachievements.org/achievement/" + std::to_string(achievement.id)).c_str());
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(%u)", achievement.points);
    TypeTag(achievement.type);
    ImGui::TextWrapped("%s", achievement.description.c_str());
    if (achievement.unsupported) {
        ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), "Not supported yet");
    } else if (!achievement.unlocked && !achievement.measuredProgress.empty()) {
        ImGui::ProgressBar(achievement.measuredPercent / 100.0f, ImVec2(-1.0f, 0.0f),
                           achievement.measuredProgress.c_str());
    }
    if (!achievement.unlocked) {
        ImGui::TextDisabled("%.1f%% unlock rate", achievement.rarity);
    } else if (achievement.unlockTime == 0) {
        ImGui::TextDisabled("Unlocked - %.1f%% unlock rate", achievement.rarity);
    } else {
        ImGui::TextDisabled("Unlocked %s - %.1f%% unlock rate", Date(achievement.unlockTime).c_str(),
                            achievement.rarity);
    }
    ImGui::EndGroup();
    ImGui::PopID();
}

void OpenSet(const Library::Set& set) {
    DrawTexture(Badges::Texture(set.badge), IconSize());
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextUnformatted(set.title.c_str());
    ImGui::Text("%u of %u achievements, %u of %u points", set.unlocked, set.total, set.pointsUnlocked, set.points);
    ImGui::ProgressBar(set.total ? (float)set.unlocked / set.total : 0.0f, ImVec2(-1.0f, 0.0f));
    if (set.unsupported > 0) {
        ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), "%u not supported by %s yet",
                           set.unsupported, Port::Name().c_str());
    }
    if (set.beatenTime != 0) {
        ImGui::Text("Beaten %s", Date(set.beatenTime).c_str());
    }
    if (!set.installed) {
        ImGui::TextDisabled("Not installed");
    }
    if (UIWidgets::Button("View Game", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
        SDL_OpenURL(("https://retroachievements.org/game/" + std::to_string(set.id)).c_str());
    }
    if (const std::string issues = Port::IssuesUrl(); !issues.empty()) {
        ImGui::TextDisabled("Achievement not working? Report it on");
        ImGui::SameLine();
        if (ImGui::TextLink((Port::Name() + "'s issue tracker").c_str())) {
            SDL_OpenURL(issues.c_str());
        }
    }
    ImGui::EndGroup();

    if (set.loading) {
        ImGui::TextDisabled("Loading...");
        return;
    }
    if (!set.error.empty()) {
        if (LoadError("Couldn't load the set: " + set.error)) {
            Library::RetrySet(set.id);
        }
        return;
    }
    if (set.achievements.empty()) {
        ImGui::TextDisabled("This set doesn't have any achievements yet.");
        return;
    }
    const std::string* group = nullptr;
    for (const Library::Achievement& achievement : set.achievements) {
        if (group == nullptr || *group != achievement.group) {
            group = &achievement.group;
            ImGui::SeparatorText(group->c_str());
        }
        Achievement(achievement);
    }
}

void SetList(const Library::Set& loaded) {
    std::vector<Library::Game> games = Library::GetGames();
    std::stable_sort(games.begin(), games.end(), [&loaded](const Library::Game& a, const Library::Game& b) {
        return std::make_pair(a.id != loaded.id, !a.installed) < std::make_pair(b.id != loaded.id, !b.installed);
    });
    UIWidgets::CVarCheckbox("Hide Sets Without Achievements", CVAR_RA("HideEmptySets"),
                            UIWidgets::CheckboxOptions().Color(THEME_COLOR).DefaultValue(true));
    const bool hideEmpty = CVarGetInteger(CVAR_RA("HideEmptySets"), 1);
    if (const std::string error = Library::GetGamesError(); games.empty() && !error.empty()) {
        if (LoadError("Couldn't load the sets: " + error)) {
            Library::RetryGames();
        }
    } else if (games.empty()) {
        ImGui::TextDisabled("Loading...");
    }
    for (const Library::Game& game : games) {
        if (hideEmpty && game.counted && game.total == 0 && game.id != loaded.id) {
            continue;
        }
        uint32_t unlocked = game.unlocked;
        uint32_t total = game.total;
        if (game.id == loaded.id) {
            unlocked = loaded.unlocked;
            total = loaded.total;
        }
        ImGui::PushID((int)game.id);
        if (!game.installed) {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
        }
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##set", false, ImGuiSelectableFlags_AllowOverlap, ImVec2(0.0f, IconSize()))) {
            sOpenGame = game.id;
        }
        ImGui::SetCursorPos(start);
        DrawTexture(Badges::Texture(game.badge), IconSize());
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextUnformatted(game.title.empty() ? "Loading..." : game.title.c_str());
        if (game.id == loaded.id) {
            ImGui::SameLine();
            ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Green), "Playing");
        } else if (!game.installed) {
            ImGui::SameLine();
            ImGui::TextDisabled("Not installed");
        }
        if (total > 0) {
            const std::string progress = std::to_string(unlocked) + " of " + std::to_string(total);
            ImGui::ProgressBar((float)unlocked / total, ImVec2(-1.0f, 0.0f), progress.c_str());
        }
        ImGui::EndGroup();
        if (!game.installed) {
            ImGui::PopStyleVar();
        }
        ImGui::PopID();
    }
}

void AccountPage(WidgetInfo&) {
    const LoginState state = GetLoginState();
    if (state != LoginState::LoggedIn && IsDeviceAccount()) {
        DeviceLogin(state);
        return;
    }
    const bool unlocksPending = AreUnlocksPending();
    if (unlocksPending) {
        TextWrappedColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange),
                           "Unlocks are waiting to be sent. The account can't change until they are.");
    }
    if (state != LoginState::LoggedIn) {
        ImGui::BeginDisabled(unlocksPending);
        LoginForm(state);
        SavedAccounts("");
        ForgetAllButton();
        ImGui::EndDisabled();
        return;
    }

    const User user = GetUser();
    if (user.username.empty()) {
        return;
    }
    ImGui::SeparatorText("Account");
    DrawTexture(Badges::AvatarTexture(user.username), ImGui::GetFontSize() * 4.0f);
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::Text("%s", user.displayName.c_str());
    ImGui::Text("%u casual points", user.casualPoints);
    ImGui::TextDisabled("%u hardcore points", user.hardcorePoints);
    if (user.unreadMessages > 0) {
        ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), "%u unread message%s",
                           user.unreadMessages, user.unreadMessages == 1 ? "" : "s");
    }
    ImGui::EndGroup();

    const ImVec2 half = HalfRow();
    if (UIWidgets::Button("View Profile", UIWidgets::ButtonOptions().Size(half).Color(THEME_COLOR))) {
        SDL_OpenURL(("https://retroachievements.org/user/" + user.username).c_str());
    }
    if (IsDeviceAccount()) {
        TextWrappedDisabled("Your device manages this login.");
        return;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(unlocksPending);
    if (UIWidgets::Button("Log Out", UIWidgets::ButtonOptions()
                                         .Size(half)
                                         .Color(UIWidgets::Colors::Red)
                                         .Tooltip("Also forgets this account's saved login."))) {
        Logout();
    }

    if (sAddingAccount) {
        LoginForm(state);
        if (UIWidgets::Button("Cancel", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
            sPassword.clear();
            sAddingAccount = false;
        }
    } else {
        LoginError();
        if (UIWidgets::Button("Add Account", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
            DismissLoginError();
            sAddingAccount = true;
        }
    }
    SavedAccounts(user.username);
    ForgetAllButton();
    ImGui::EndDisabled();
}

void ConfigPage(WidgetInfo&) {
    ImGui::SeparatorText("RetroAchievements Mode");
    ImGui::TextWrapped("New files started with the mode on play for achievements, and keep doing so with it off. While "
                       "one of those files is selected or in play, settings that could affect an achievement are "
                       "turned off and locked.");
    const bool modeOn = CVarGetInteger(CVAR_RA("Mode"), 0) != 0;
    const bool loggedIn = GetLoginState() == LoginState::LoggedIn;
    const std::string blocker = Port::ModeBlocker();
    ImGui::BeginDisabled(modeOn ? IsRetroAchievementsFileInPlay() : !loggedIn || !blocker.empty());
    UIWidgets::CVarCheckbox("RetroAchievements Mode", CVAR_RA("Mode"), UIWidgets::CheckboxOptions().Color(THEME_COLOR));
    ImGui::EndDisabled();
    if (!modeOn && !loggedIn) {
        ImGui::TextDisabled("Log in under Account first.");
    } else if (!modeOn && !blocker.empty()) {
        ImGui::TextColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange), "%s", blocker.c_str());
    } else if (modeOn && IsRetroAchievementsFileInPlay()) {
        ImGui::TextDisabled("Return to the file select to turn it off.");
    }
    const std::string changes = GetLockChanges();
    if (!changes.empty()) {
        TextWrappedDisabled("Turned off for this file: " + changes);
    }

    ImGui::SeparatorText("Notifications");
    UIWidgets::CVarCheckbox("Show Progress", CVAR_RA("ProgressNotifications"),
                            UIWidgets::CheckboxOptions().Color(THEME_COLOR).DefaultValue(true));
    ImGui::TextDisabled("Shows the count toward an achievement each time it goes up.");

    ImGui::SeparatorText("Unlock Sound");
    const std::string current = Sounds::Selected();
    UIWidgets::PushStyleCombobox(THEME_COLOR);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (ImGui::BeginCombo("##UnlockSound", current.c_str())) {
        if (ImGui::IsWindowAppearing()) {
            Sounds::Refresh();
        }
        for (const std::string& name : Sounds::List()) {
            if (ImGui::Selectable(name.c_str(), name == current)) {
                CVarSetString(CVAR_RA("UnlockSoundName"), name.c_str());
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
            }
        }
        ImGui::EndCombo();
    }
    UIWidgets::PopStyleCombobox();
    if (UIWidgets::Button("Preview", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
        Sounds::Play();
    }

    ImGui::Text("Sound Folder");
    UIWidgets::CVarInputString("##RASoundFolder", CVAR_RA("SoundFolder"),
                               UIWidgets::InputOptions().PlaceholderText(Sounds::DefaultFolder()).Color(THEME_COLOR));
    if (UIWidgets::Button("Open Sound Folder", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
        const std::filesystem::path folder = Sounds::CustomFolder();
        std::error_code error;
        std::filesystem::create_directories(folder, error);
        const std::u8string url = u8"file:///" + std::filesystem::absolute(folder, error).u8string();
        SDL_OpenURL((const char*)url.c_str());
    }
    ImGui::TextDisabled("Put .ogg or .wav files there.");

    ImGui::SeparatorText("Badges");
    ImGui::Text("Badge Folder");
    UIWidgets::CVarInputString("##RABadgeFolder", CVAR_RA("BadgeFolder"),
                               UIWidgets::InputOptions().PlaceholderText(Badges::DefaultFolder()).Color(THEME_COLOR));
    TextWrappedDisabled(
        "Set it to RetroArch's thumbnails/cheevos/badges folder to share new downloads with RetroArch.");
    if (loggedIn) {
        if (const Badges::DownloadProgress downloads = Badges::Downloads(); downloads.total > 0) {
            const std::string progress =
                "Downloading " + std::to_string(downloads.done) + " of " + std::to_string(downloads.total);
            ImGui::ProgressBar((float)downloads.done / downloads.total, ImVec2(-1.0f, 0.0f), progress.c_str());
        } else if (UIWidgets::Button("Download All Badges", UIWidgets::ButtonOptions().Color(THEME_COLOR))) {
            sQueuedBefore = Badges::QueuedCount();
            sDownloadAllAsked = true;
            Library::PreloadBadges();
        } else if (sDownloadAllAsked && !Library::IsLoading()) {
            sDownloadAllAsked = false;
            if (Badges::QueuedCount() == sQueuedBefore) {
                Port::Popup("Download Badges Again?", "There was nothing new to download. Download every badge again?",
                            "Download Again", "Cancel", [] { Library::RedownloadBadges(); });
            }
        }
    }

#if 0
    ImGui::SeparatorText("Testing");
    bool testMode = IsTestMode();
    if (UIWidgets::Checkbox("Test Mode", &testMode, UIWidgets::CheckboxOptions().Color(THEME_COLOR))) {
        SetTestMode(testMode);
    }
    TextWrappedDisabled(
        "Triggers every achievement, unlocked ones included, without sending anything to RetroAchievements. It "
        "turns off when " +
        Port::Name() + " closes.");
    const ImVec2 half = HalfRow();
    if (UIWidgets::Button("Test Unlock", UIWidgets::ButtonOptions().Size(half).Color(THEME_COLOR))) {
        TestUnlockToast();
    }
    ImGui::SameLine();
    if (UIWidgets::Button("Test Mastery", UIWidgets::ButtonOptions().Size(half).Color(THEME_COLOR))) {
        TestMasteryToast();
    }
#endif
}

void AchievementsPage(WidgetInfo&) {
    ImGui::TextWrapped("%s", GetSessionStatus().c_str());
    if (const std::string presence = WithoutMissingGlyphs(GetRichPresence()); !presence.empty()) {
        TextWrappedDisabled(presence);
    }
    if (GetLoginState() != LoginState::LoggedIn) {
        sOpenGame = 0;
        return;
    }
    ImGui::Spacing();
    const Library::Set loaded = Library::GetLoadedSet();
    if (sOpenGame == 0) {
        SetList(loaded);
        return;
    }
    if (UIWidgets::Button("< All Sets", UIWidgets::ButtonOptions().Size(UIWidgets::Sizes::Inline))) {
        sOpenGame = 0;
        return;
    }
    if (sOpenGame != loaded.id) {
        OpenSet(Library::GetSet(sOpenGame));
        return;
    }
    if (!IsClientRecognized()) {
        TextWrappedColored(UIWidgets::ColorValues.at(UIWidgets::Colors::Orange),
                           "RetroAchievements doesn't recognize this " + Port::Name() +
                               " build yet. Unlocks still count.");
    }
    OpenSet(loaded);
}

void IndicatorWindow::Draw() {
    OnRenderFrame();
    const std::vector<std::string> challenges = GetChallengeBadges();
    const ProgressIndicator progress = GetProgressIndicator();
    const Badges::DownloadProgress downloads = Badges::Downloads();
    if (challenges.empty() && progress.progress.empty() && downloads.total == 0) {
        return;
    }
    float iconSize = 0.0f;
    if (!Port::BeginIndicators(iconSize)) {
        return;
    }
    for (size_t i = 0; i < challenges.size(); i++) {
        if (i > 0) {
            ImGui::SameLine();
        }
        DrawTexture(Badges::Texture(challenges[i]), iconSize);
    }
    if (!progress.progress.empty()) {
        DrawTexture(Badges::Texture(progress.badge), iconSize);
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%s", progress.progress.c_str());
    }
    if (downloads.total > 0) {
        const std::string count = std::to_string(downloads.done) + "/" + std::to_string(downloads.total);
        ImGui::Text("Downloading badges");
        ImGui::ProgressBar((float)downloads.done / downloads.total, ImVec2(ImGui::GetFontSize() * 10.0f, 0.0f),
                           count.c_str());
    }
    Port::EndIndicators();
}

} // namespace

void Register() {
    auto& menu = Port::MainMenu();
    menu.AddMenuEntry("RetroAchievements", CVAR_RA("SidebarSection"));
    menu.AddSidebarEntry("RetroAchievements", "Account", 2);
    menu.AddSidebarEntry("RetroAchievements", "Config", 1);
    menu.AddSidebarEntry("RetroAchievements", "Achievements", 1);

    WidgetPath path = { "RetroAchievements", "Account", SECTION_COLUMN_1 };
    menu.AddWidget(path, "RetroAchievementsAccount", WIDGET_CUSTOM).CustomFunction(AccountPage).HideInSearch(true);
    path.sidebarName = "Config";
    menu.AddWidget(path, "RetroAchievementsConfig", WIDGET_CUSTOM).CustomFunction(ConfigPage).HideInSearch(true);
    path.sidebarName = "Achievements";
    menu.AddWidget(path, "RetroAchievementsList", WIDGET_CUSTOM).CustomFunction(AchievementsPage).HideInSearch(true);

    Ship::Context::GetRawInstance()->GetWindow()->GetGui()->AddGuiWindow(
        std::make_shared<IndicatorWindow>("", true, "RetroAchievements Indicators"));
}

} // namespace RetroAchievements::Menu

#endif
