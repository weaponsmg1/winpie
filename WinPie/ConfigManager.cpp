#include "ConfigManager.h"
#include "ThemeManager.h"
#include "JsonUtil.h"
#include "shlobj.h"
#include "sstream"

ConfigManager g_Config;

ConfigManager::ConfigManager()
{
    wchar_t appData[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appData)))
    {
        m_configDir = fs::path(appData) / L"WinPie";
    }
    else
    {
        m_configDir = fs::path(L"C:\\WinPie\\.config");
    }
    m_themesDir = m_configDir / L"themes";
}

AppSettings& ConfigManager::Settings()
{
    return m_settings;
}

const AppSettings& ConfigManager::Settings() const
{
    return m_settings;
}

fs::path ConfigManager::GetConfigDir() const
{
    return m_configDir;
}

fs::path ConfigManager::GetThemesDir() const
{
    return m_themesDir;
}

void ConfigManager::LoadAll()
{
    std::error_code ec;
    fs::create_directories(m_configDir, ec);
    fs::create_directories(m_themesDir, ec);

    g_Themes.Initialize(m_themesDir);
    LoadSettings();
    LoadIcons();
    EnsureRootFolderWithSamples();
}

void ConfigManager::LoadSettings()
{
    auto txt = JsonUtil::ReadFileUtf8(m_configDir / L"settings.json");
    if (txt.empty())
    {
        return;
    }
    auto m = JsonUtil::ParseFlatJson(txt);
    m_settings.mode = (MenuMode)std::clamp(JsonUtil::GetInt(m, L"mode", 0), 0, 1);
    m_settings.openPosition = (OpenPosition)std::clamp(JsonUtil::GetInt(m, L"openPosition", 0), 0, 1);
    m_settings.activeThemeId = JsonUtil::GetStr(m, L"activeThemeId", L"win11-fluent-auto");
    m_settings.rootFolder = JsonUtil::GetStr(m, L"rootFolder", L"C:\\WinPie");
    m_settings.hotkeyModifiers = (UINT)JsonUtil::GetInt(m, L"hotkeyModifiers", MOD_ALT);
    m_settings.hotkeyVk = (UINT)JsonUtil::GetInt(m, L"hotkeyVk", VK_SPACE);
    m_settings.animSpeed = std::clamp(JsonUtil::GetFloat(m, L"animSpeed", 1.0f), 0.4f, 2.5f);
    m_settings.menuScale = std::clamp(JsonUtil::GetFloat(m, L"menuScale", 1.0f), 0.7f, 1.5f);
    m_settings.backdropOpacity = std::clamp(JsonUtil::GetFloat(m, L"backdropOpacity", 0.35f), 0.0f, 0.85f);
    m_settings.showWedgeBeam = JsonUtil::GetBool(m, L"showWedgeBeam", true);
    m_settings.showLabelsOnNodes = JsonUtil::GetBool(m, L"showLabelsOnNodes", false);
    m_settings.closeOnClickOutside = JsonUtil::GetBool(m, L"closeOnClickOutside", true);
}

void ConfigManager::SaveSettings() const
{
    std::wostringstream ss;
    ss << L"{\n";
    ss << L"  \"mode\": " << (int)m_settings.mode << L",\n";
    ss << L"  \"openPosition\": " << (int)m_settings.openPosition << L",\n";
    ss << L"  \"activeThemeId\": \"" << JsonUtil::EscapeJson(m_settings.activeThemeId) << L"\",\n";
    ss << L"  \"rootFolder\": \"" << JsonUtil::EscapeJson(m_settings.rootFolder) << L"\",\n";
    ss << L"  \"hotkeyModifiers\": " << m_settings.hotkeyModifiers << L",\n";
    ss << L"  \"hotkeyVk\": " << m_settings.hotkeyVk << L",\n";
    ss << L"  \"animSpeed\": " << m_settings.animSpeed << L",\n";
    ss << L"  \"menuScale\": " << m_settings.menuScale << L",\n";
    ss << L"  \"backdropOpacity\": " << m_settings.backdropOpacity << L",\n";
    ss << L"  \"showWedgeBeam\": " << (m_settings.showWedgeBeam ? L"true" : L"false") << L",\n";
    ss << L"  \"showLabelsOnNodes\": " << (m_settings.showLabelsOnNodes ? L"true" : L"false") << L",\n";
    ss << L"  \"closeOnClickOutside\": " << (m_settings.closeOnClickOutside ? L"true" : L"false") << L"\n";
    ss << L"}\n";
    JsonUtil::WriteFileUtf8(m_configDir / L"settings.json", ss.str());
}

void ConfigManager::LoadIcons()
{
    m_iconOverrides.clear();
    auto txt = JsonUtil::ReadFileUtf8(m_configDir / L"icons.json");
    if (txt.empty())
    {
        return;
    }
    std::wistringstream is(txt);
    std::wstring line;
    while (std::getline(is, line))
    {
        if (!line.empty() && line.back() == L'\r')
        {
            line.pop_back();
        }
        auto eq = line.find(L'=');
        if (eq == std::wstring::npos)
        {
            continue;
        }
        std::wstring pathKey = JsonUtil::ToLower(line.substr(0, eq));
        std::wstring val = line.substr(eq + 1);
        auto p1 = val.find(L'|');
        auto p2 = (p1 != std::wstring::npos) ? val.find(L'|', p1 + 1) : std::wstring::npos;
        if (p1 == std::wstring::npos || p2 == std::wstring::npos)
        {
            continue;
        }
        IconRef ref;
        ref.kind = (IconKind)std::stoi(val.substr(0, p1));
        ref.index = std::stoi(val.substr(p1 + 1, p2 - p1 - 1));
        ref.source = val.substr(p2 + 1);
        m_iconOverrides[pathKey] = ref;
    }
}

void ConfigManager::SaveIcons() const
{
    std::wostringstream ss;
    for (const auto& [k, v] : m_iconOverrides)
    {
        ss << k << L"=" << (int)v.kind << L"|" << v.index << L"|" << v.source << L"\n";
    }
    JsonUtil::WriteFileUtf8(m_configDir / L"icons.json", ss.str());
}

IconRef ConfigManager::GetIconForPath(const std::wstring& itemPath) const
{
    auto it = m_iconOverrides.find(JsonUtil::ToLower(itemPath));
    if (it != m_iconOverrides.end())
    {
        return it->second;
    }
    return IconRef{};
}

void ConfigManager::SetIconForPath(const std::wstring& itemPath, const IconRef& icon)
{
    m_iconOverrides[JsonUtil::ToLower(itemPath)] = icon;
    SaveIcons();
}

void ConfigManager::ClearIconForPath(const std::wstring& itemPath)
{
    m_iconOverrides.erase(JsonUtil::ToLower(itemPath));
    SaveIcons();
}

void ConfigManager::EnsureRootFolderWithSamples() const
{
    std::error_code ec;
    fs::path base = m_settings.rootFolder;
    if (!fs::exists(base, ec))
    {
        fs::create_directories(base, ec);
    }

    bool hasAny = false;
    for (const auto& e : fs::directory_iterator(base, ec))
    {
        if (!e.path().filename().wstring().empty() && e.path().filename().wstring()[0] != L'.')
        {
            hasAny = true;
            break;
        }
    }
    if (!hasAny)
    {
        fs::create_directories(base / L"System" / L"Network", ec);
        fs::create_directories(base / L"System" / L"Display", ec);
        fs::create_directories(base / L"Apps", ec);
        fs::create_directories(base / L"Tools", ec);
        fs::create_directories(base / L"Games", ec);
    }
}

std::vector<PieItem> ConfigManager::LoadItemsFromFolder(const std::wstring& folderPath) const
{
    std::vector<PieItem> dirs;
    std::vector<PieItem> files;
    std::error_code ec;
    fs::path base(folderPath);
    if (!fs::exists(base, ec))
    {
        return {};
    }

    for (const auto& entry : fs::directory_iterator(base, ec))
    {
        std::wstring fname = entry.path().filename().wstring();
        if (fname.empty() || fname[0] == L'.')
        {
            continue;
        }

        if (entry.is_directory(ec))
        {
            PieItem item;
            item.label = fname;
            item.path = entry.path().wstring();
            item.isCategory = true;
            item.icon = GetIconForPath(item.path);
            dirs.push_back(std::move(item));
        }
        else if (entry.is_regular_file(ec))
        {
            std::wstring ext = JsonUtil::ToLower(entry.path().extension().wstring());
            if (ext == L".exe" || ext == L".lnk" || ext == L".url" || ext == L".bat" || ext == L".cmd")
            {
                PieItem item;
                item.label = entry.path().stem().wstring();
                item.path = entry.path().wstring();
                item.isCategory = false;
                item.icon = GetIconForPath(item.path);
                files.push_back(std::move(item));
            }
        }
    }

    auto cmp = [](const PieItem& a, const PieItem& b)
    {
        return _wcsicmp(a.label.c_str(), b.label.c_str()) < 0;
    };
    std::sort(dirs.begin(), dirs.end(), cmp);
    std::sort(files.begin(), files.end(), cmp);

    dirs.insert(dirs.end(), files.begin(), files.end());
    return dirs;
}

std::wstring ConfigManager::FormatHotkey(UINT mods, UINT vk)
{
    std::wstring s;
    if (mods & MOD_CONTROL)
    {
        s += L"Ctrl + ";
    }
    if (mods & MOD_ALT)
    {
        s += L"Alt + ";
    }
    if (mods & MOD_SHIFT)
    {
        s += L"Shift + ";
    }
    if (mods & MOD_WIN)
    {
        s += L"Win + ";
    }

    if (vk == VK_SPACE)
    {
        s += L"Space";
    }
    else if (vk == VK_TAB)
    {
        s += L"Tab";
    }
    else if (vk == VK_OEM_3)
    {
        s += L"`";
    }
    else if (vk >= VK_F1 && vk <= VK_F12)
    {
        s += L"F" + std::to_wstring(vk - VK_F1 + 1);
    }
    else if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z'))
    {
        s += (wchar_t)vk;
    }
    else
    {
        UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
        wchar_t name[64] = {};
        if (GetKeyNameTextW((LONG)(scan << 16), name, 64) > 0)
        {
            s += name;
        }
        else
        {
            s += L"Key " + std::to_wstring(vk);
        }
    }
    return s;
}
