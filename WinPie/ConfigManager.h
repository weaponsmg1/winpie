#pragma once

#include "Types.h"
#include "filesystem"

namespace fs = std::filesystem;

class ConfigManager
{
public:
    ConfigManager();

    void LoadAll();
    void SaveSettings() const;
    void SaveIcons() const;

    AppSettings& Settings();
    const AppSettings& Settings() const;

    IconRef GetIconForPath(const std::wstring& itemPath) const;
    void SetIconForPath(const std::wstring& itemPath, const IconRef& icon);
    void ClearIconForPath(const std::wstring& itemPath);

    fs::path GetConfigDir() const;
    fs::path GetThemesDir() const;
    void EnsureRootFolderWithSamples() const;

    std::vector<PieItem> LoadItemsFromFolder(const std::wstring& folderPath) const;

    static std::wstring FormatHotkey(UINT mods, UINT vk);

private:
    void LoadSettings();
    void LoadIcons();

    fs::path m_configDir;
    fs::path m_themesDir;
    AppSettings m_settings;
    std::unordered_map<std::wstring, IconRef> m_iconOverrides;
};

extern ConfigManager g_Config;
