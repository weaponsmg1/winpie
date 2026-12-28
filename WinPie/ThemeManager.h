#pragma once

#include "Types.h"
#include "filesystem"
#include "optional"

namespace fs = std::filesystem;

class ThemeManager
{
public:
    void Initialize(const fs::path& themesDir);

    const std::vector<PieTheme>& GetThemes() const;
    PieTheme GetActiveTheme() const;
    PieTheme GetResolvedActiveTheme() const;
    PieTheme ResolveTheme(const PieTheme& base) const;

    std::wstring CreateCustomTheme(const std::wstring& baseName, const PieTheme& baseTheme);
    bool UpdateCustomTheme(const PieTheme& theme);
    bool DeleteCustomTheme(const std::wstring& id);
    bool ExportThemeToFile(const PieTheme& theme, const fs::path& filePath) const;
    std::optional<PieTheme> ImportThemeFromFile(const fs::path& filePath);

private:
    void InitBuiltInThemes();
    void LoadCustomThemes();
    bool SaveCustomThemeFile(const PieTheme& theme) const;
    static std::wstring SerializeThemeJson(const PieTheme& t);
    static std::optional<PieTheme> ParseThemeJson(const std::wstring& json, bool isBuiltIn);

    fs::path m_themesDir;
    std::vector<PieTheme> m_themes;
};

extern ThemeManager g_Themes;
