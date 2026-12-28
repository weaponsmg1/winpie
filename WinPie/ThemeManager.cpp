#include "ThemeManager.h"
#include "ConfigManager.h"
#include "JsonUtil.h"
#include "sstream"
#include "chrono"

ThemeManager g_Themes;

void ThemeManager::Initialize(const fs::path& themesDir)
{
    m_themesDir = themesDir;
    std::error_code ec;
    fs::create_directories(m_themesDir, ec);
    InitBuiltInThemes();
    LoadCustomThemes();
}

const std::vector<PieTheme>& ThemeManager::GetThemes() const
{
    return m_themes;
}

void ThemeManager::InitBuiltInThemes()
{
    m_themes.clear();

    {
        PieTheme t;
        t.id = L"win11-fluent-auto";
        t.name = L"Windows 11 Fluent (Auto)";
        t.isBuiltIn = true;
        t.followSystemTheme = true;
        t.followSystemAccent = true;
        t.glowIntensity = 0.65f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"win11-dark-acrylic";
        t.name = L"Windows 11 Dark Acrylic";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = true;
        t.surfaceColor = ColorRGBA::FromRGBA(30, 32, 38, 232);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(46, 50, 60, 245);
        t.centerHubColor = ColorRGBA::FromRGBA(24, 26, 32, 245);
        t.borderColor = ColorRGBA::FromRGBA(255, 255, 255, 38);
        t.textColor = ColorRGBA::FromRGBA(248, 249, 252, 255);
        t.subtextColor = ColorRGBA::FromRGBA(175, 182, 198, 220);
        t.trailColor = ColorRGBA::FromRGBA(22, 24, 30, 220);
        t.wedgeColor = ColorRGBA::FromRGBA(255, 255, 255, 30);
        t.backdropColor = ColorRGBA::FromRGBA(8, 10, 16, 95);
        t.glowIntensity = 0.70f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"win11-light-mica";
        t.name = L"Windows 11 Light Mica";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = true;
        t.surfaceColor = ColorRGBA::FromRGBA(244, 246, 250, 236);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(255, 255, 255, 250);
        t.centerHubColor = ColorRGBA::FromRGBA(250, 251, 254, 246);
        t.borderColor = ColorRGBA::FromRGBA(0, 0, 0, 32);
        t.textColor = ColorRGBA::FromRGBA(24, 26, 32, 255);
        t.subtextColor = ColorRGBA::FromRGBA(92, 98, 112, 230);
        t.trailColor = ColorRGBA::FromRGBA(45, 50, 62, 185);
        t.wedgeColor = ColorRGBA::FromRGBA(255, 255, 255, 95);
        t.backdropColor = ColorRGBA::FromRGBA(220, 226, 236, 75);
        t.glowIntensity = 0.45f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"midnight-neon";
        t.name = L"Midnight Neon";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = false;
        t.accentColor = ColorRGBA::FromRGBA(56, 189, 248, 255);
        t.surfaceColor = ColorRGBA::FromRGBA(15, 18, 30, 235);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(26, 34, 58, 248);
        t.centerHubColor = ColorRGBA::FromRGBA(12, 14, 24, 248);
        t.borderColor = ColorRGBA::FromRGBA(56, 189, 248, 72);
        t.textColor = ColorRGBA::FromRGBA(240, 248, 255, 255);
        t.subtextColor = ColorRGBA::FromRGBA(148, 185, 220, 220);
        t.trailColor = ColorRGBA::FromRGBA(56, 189, 248, 175);
        t.wedgeColor = ColorRGBA::FromRGBA(56, 189, 248, 36);
        t.backdropColor = ColorRGBA::FromRGBA(5, 7, 16, 115);
        t.glowIntensity = 0.90f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"sunset-amber";
        t.name = L"Sunset Amber";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = false;
        t.accentColor = ColorRGBA::FromRGBA(249, 115, 22, 255);
        t.surfaceColor = ColorRGBA::FromRGBA(30, 24, 22, 236);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(52, 34, 24, 248);
        t.centerHubColor = ColorRGBA::FromRGBA(24, 20, 18, 246);
        t.borderColor = ColorRGBA::FromRGBA(255, 180, 110, 52);
        t.textColor = ColorRGBA::FromRGBA(255, 247, 237, 255);
        t.subtextColor = ColorRGBA::FromRGBA(218, 180, 152, 220);
        t.trailColor = ColorRGBA::FromRGBA(249, 115, 22, 185);
        t.wedgeColor = ColorRGBA::FromRGBA(251, 146, 60, 40);
        t.backdropColor = ColorRGBA::FromRGBA(16, 10, 8, 100);
        t.glowIntensity = 0.80f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"emerald-glass";
        t.name = L"Emerald Glass";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = false;
        t.accentColor = ColorRGBA::FromRGBA(16, 185, 129, 255);
        t.surfaceColor = ColorRGBA::FromRGBA(18, 28, 26, 234);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(24, 46, 40, 248);
        t.centerHubColor = ColorRGBA::FromRGBA(14, 24, 22, 246);
        t.borderColor = ColorRGBA::FromRGBA(52, 211, 153, 55);
        t.textColor = ColorRGBA::FromRGBA(236, 253, 245, 255);
        t.subtextColor = ColorRGBA::FromRGBA(167, 215, 198, 220);
        t.trailColor = ColorRGBA::FromRGBA(16, 185, 129, 180);
        t.wedgeColor = ColorRGBA::FromRGBA(52, 211, 153, 34);
        t.backdropColor = ColorRGBA::FromRGBA(6, 14, 12, 105);
        t.glowIntensity = 0.75f;
        m_themes.push_back(t);
    }

    {
        PieTheme t;
        t.id = L"nordic-frost";
        t.name = L"Nordic Frost";
        t.isBuiltIn = true;
        t.followSystemTheme = false;
        t.followSystemAccent = false;
        t.accentColor = ColorRGBA::FromRGBA(136, 192, 208, 255);
        t.surfaceColor = ColorRGBA::FromRGBA(46, 52, 64, 236);
        t.surfaceHoverColor = ColorRGBA::FromRGBA(59, 66, 82, 248);
        t.centerHubColor = ColorRGBA::FromRGBA(38, 43, 54, 246);
        t.borderColor = ColorRGBA::FromRGBA(216, 222, 233, 46);
        t.textColor = ColorRGBA::FromRGBA(236, 239, 244, 255);
        t.subtextColor = ColorRGBA::FromRGBA(180, 190, 206, 225);
        t.trailColor = ColorRGBA::FromRGBA(46, 52, 64, 220);
        t.wedgeColor = ColorRGBA::FromRGBA(136, 192, 208, 42);
        t.backdropColor = ColorRGBA::FromRGBA(20, 24, 32, 95);
        t.glowIntensity = 0.60f;
        m_themes.push_back(t);
    }
}

void ThemeManager::LoadCustomThemes()
{
    std::error_code ec;
    if (!fs::exists(m_themesDir, ec))
    {
        return;
    }
    for (const auto& entry : fs::directory_iterator(m_themesDir, ec))
    {
        if (entry.is_regular_file() && JsonUtil::ToLower(entry.path().extension().wstring()) == L".json")
        {
            auto txt = JsonUtil::ReadFileUtf8(entry.path());
            if (auto parsed = ParseThemeJson(txt, false))
            {
                if (parsed->id.empty())
                {
                    parsed->id = entry.path().stem().wstring();
                }
                m_themes.push_back(*parsed);
            }
        }
    }
}

PieTheme ThemeManager::GetActiveTheme() const
{
    const auto& activeId = g_Config.Settings().activeThemeId;
    for (const auto& t : m_themes)
    {
        if (t.id == activeId)
        {
            return t;
        }
    }
    return m_themes.empty() ? PieTheme{} : m_themes.front();
}

PieTheme ThemeManager::ResolveTheme(const PieTheme& base) const
{
    PieTheme t = base;
    if (t.followSystemTheme)
    {
        bool light = WinSystemInfo::IsSystemLightTheme();
        if (light)
        {
            t.surfaceColor = ColorRGBA::FromRGBA(244, 246, 250, 236);
            t.surfaceHoverColor = ColorRGBA::FromRGBA(255, 255, 255, 250);
            t.centerHubColor = ColorRGBA::FromRGBA(250, 251, 254, 246);
            t.borderColor = ColorRGBA::FromRGBA(0, 0, 0, 32);
            t.textColor = ColorRGBA::FromRGBA(24, 26, 32, 255);
            t.subtextColor = ColorRGBA::FromRGBA(92, 98, 112, 230);
            t.trailColor = ColorRGBA::FromRGBA(45, 50, 62, 185);
            t.wedgeColor = ColorRGBA::FromRGBA(255, 255, 255, 95);
            t.backdropColor = ColorRGBA::FromRGBA(220, 226, 236, 75);
        }
        else
        {
            t.surfaceColor = ColorRGBA::FromRGBA(30, 32, 38, 232);
            t.surfaceHoverColor = ColorRGBA::FromRGBA(46, 50, 60, 245);
            t.centerHubColor = ColorRGBA::FromRGBA(24, 26, 32, 245);
            t.borderColor = ColorRGBA::FromRGBA(255, 255, 255, 38);
            t.textColor = ColorRGBA::FromRGBA(248, 249, 252, 255);
            t.subtextColor = ColorRGBA::FromRGBA(175, 182, 198, 220);
            t.trailColor = ColorRGBA::FromRGBA(22, 24, 30, 220);
            t.wedgeColor = ColorRGBA::FromRGBA(255, 255, 255, 30);
            t.backdropColor = ColorRGBA::FromRGBA(8, 10, 16, 95);
        }
    }
    if (t.followSystemAccent)
    {
        t.accentColor = WinSystemInfo::GetSystemAccentColor();
    }
    return t;
}

PieTheme ThemeManager::GetResolvedActiveTheme() const
{
    return ResolveTheme(GetActiveTheme());
}

std::wstring ThemeManager::CreateCustomTheme(const std::wstring& baseName, const PieTheme& baseTheme)
{
    PieTheme t = ResolveTheme(baseTheme);
    t.isBuiltIn = false;
    t.followSystemTheme = false;
    t.name = baseName.empty() ? L"Custom Theme" : baseName;

    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    t.id = JsonUtil::SanitizeId(t.name) + L"-" + std::to_wstring(nowMs % 100000);

    m_themes.push_back(t);
    SaveCustomThemeFile(t);
    g_Config.Settings().activeThemeId = t.id;
    g_Config.SaveSettings();
    return t.id;
}

bool ThemeManager::UpdateCustomTheme(const PieTheme& theme)
{
    if (theme.isBuiltIn)
    {
        return false;
    }
    for (auto& t : m_themes)
    {
        if (t.id == theme.id && !t.isBuiltIn)
        {
            t = theme;
            t.isBuiltIn = false;
            return SaveCustomThemeFile(t);
        }
    }
    return false;
}

bool ThemeManager::DeleteCustomTheme(const std::wstring& id)
{
    for (auto it = m_themes.begin(); it != m_themes.end(); ++it)
    {
        if (it->id == id && !it->isBuiltIn)
        {
            std::error_code ec;
            fs::remove(m_themesDir / (id + L".json"), ec);
            m_themes.erase(it);
            if (g_Config.Settings().activeThemeId == id)
            {
                g_Config.Settings().activeThemeId = L"win11-fluent-auto";
                g_Config.SaveSettings();
            }
            return true;
        }
    }
    return false;
}

bool ThemeManager::ExportThemeToFile(const PieTheme& theme, const fs::path& filePath) const
{
    return JsonUtil::WriteFileUtf8(filePath, SerializeThemeJson(theme));
}

std::optional<PieTheme> ThemeManager::ImportThemeFromFile(const fs::path& filePath)
{
    auto txt = JsonUtil::ReadFileUtf8(filePath);
    if (txt.empty())
    {
        return std::nullopt;
    }
    auto parsed = ParseThemeJson(txt, false);
    if (!parsed)
    {
        return std::nullopt;
    }

    parsed->isBuiltIn = false;
    if (parsed->name.empty())
    {
        parsed->name = filePath.stem().wstring();
    }
    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    parsed->id = JsonUtil::SanitizeId(parsed->name) + L"-" + std::to_wstring(nowMs % 100000);

    m_themes.push_back(*parsed);
    SaveCustomThemeFile(*parsed);
    g_Config.Settings().activeThemeId = parsed->id;
    g_Config.SaveSettings();
    return parsed;
}

bool ThemeManager::SaveCustomThemeFile(const PieTheme& theme) const
{
    return JsonUtil::WriteFileUtf8(m_themesDir / (theme.id + L".json"), SerializeThemeJson(theme));
}

std::wstring ThemeManager::SerializeThemeJson(const PieTheme& t)
{
    std::wostringstream ss;
    ss << L"{\n";
    ss << L"  \"id\": \"" << JsonUtil::EscapeJson(t.id) << L"\",\n";
    ss << L"  \"name\": \"" << JsonUtil::EscapeJson(t.name) << L"\",\n";
    ss << L"  \"followSystemTheme\": " << (t.followSystemTheme ? L"true" : L"false") << L",\n";
    ss << L"  \"followSystemAccent\": " << (t.followSystemAccent ? L"true" : L"false") << L",\n";
    ss << L"  \"accentColor\": \"" << t.accentColor.ToHex() << L"\",\n";
    ss << L"  \"surfaceColor\": \"" << t.surfaceColor.ToHex() << L"\",\n";
    ss << L"  \"surfaceHoverColor\": \"" << t.surfaceHoverColor.ToHex() << L"\",\n";
    ss << L"  \"centerHubColor\": \"" << t.centerHubColor.ToHex() << L"\",\n";
    ss << L"  \"borderColor\": \"" << t.borderColor.ToHex() << L"\",\n";
    ss << L"  \"textColor\": \"" << t.textColor.ToHex() << L"\",\n";
    ss << L"  \"subtextColor\": \"" << t.subtextColor.ToHex() << L"\",\n";
    ss << L"  \"trailColor\": \"" << t.trailColor.ToHex() << L"\",\n";
    ss << L"  \"wedgeColor\": \"" << t.wedgeColor.ToHex() << L"\",\n";
    ss << L"  \"backdropColor\": \"" << t.backdropColor.ToHex() << L"\",\n";
    ss << L"  \"borderWidth\": " << t.borderWidth << L",\n";
    ss << L"  \"glowIntensity\": " << t.glowIntensity << L",\n";
    ss << L"  \"nodeRadius\": " << t.nodeRadius << L",\n";
    ss << L"  \"hubRadius\": " << t.hubRadius << L",\n";
    ss << L"  \"ringRadius\": " << t.ringRadius << L",\n";
    ss << L"  \"trailWidth\": " << t.trailWidth << L"\n";
    ss << L"}\n";
    return ss.str();
}

std::optional<PieTheme> ThemeManager::ParseThemeJson(const std::wstring& json, bool isBuiltIn)
{
    auto m = JsonUtil::ParseFlatJson(json);
    if (m.empty())
    {
        return std::nullopt;
    }
    PieTheme t;
    t.isBuiltIn = isBuiltIn;
    t.id = JsonUtil::GetStr(m, L"id", L"");
    t.name = JsonUtil::GetStr(m, L"name", L"Imported Theme");
    t.followSystemTheme = JsonUtil::GetBool(m, L"followSystemTheme", false);
    t.followSystemAccent = JsonUtil::GetBool(m, L"followSystemAccent", false);
    t.accentColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"accentColor", L""), t.accentColor);
    t.surfaceColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"surfaceColor", L""), t.surfaceColor);
    t.surfaceHoverColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"surfaceHoverColor", L""), t.surfaceHoverColor);
    t.centerHubColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"centerHubColor", L""), t.centerHubColor);
    t.borderColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"borderColor", L""), t.borderColor);
    t.textColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"textColor", L""), t.textColor);
    t.subtextColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"subtextColor", L""), t.subtextColor);
    t.trailColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"trailColor", L""), t.trailColor);
    t.wedgeColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"wedgeColor", L""), t.wedgeColor);
    t.backdropColor = ColorRGBA::FromHex(JsonUtil::GetStr(m, L"backdropColor", L""), t.backdropColor);
    t.borderWidth = std::clamp(JsonUtil::GetFloat(m, L"borderWidth", 1.5f), 0.0f, 5.0f);
    t.glowIntensity = std::clamp(JsonUtil::GetFloat(m, L"glowIntensity", 0.65f), 0.0f, 1.5f);
    t.nodeRadius = std::clamp(JsonUtil::GetFloat(m, L"nodeRadius", 32.0f), 20.0f, 52.0f);
    t.hubRadius = std::clamp(JsonUtil::GetFloat(m, L"hubRadius", 48.0f), 32.0f, 76.0f);
    t.ringRadius = std::clamp(JsonUtil::GetFloat(m, L"ringRadius", 128.0f), 85.0f, 220.0f);
    t.trailWidth = std::clamp(JsonUtil::GetFloat(m, L"trailWidth", 5.0f), 2.0f, 12.0f);
    return t;
}
