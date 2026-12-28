#pragma once

#include "string"
#include "unordered_map"
#include "filesystem"

namespace fs = std::filesystem;

namespace JsonUtil
{
    std::wstring ToLower(std::wstring s);
    std::string WideToUtf8(const std::wstring& w);
    std::wstring Utf8ToWide(const std::string& s);
    std::wstring ReadFileUtf8(const fs::path& p);
    bool WriteFileUtf8(const fs::path& p, const std::wstring& content);
    std::wstring EscapeJson(const std::wstring& s);
    std::wstring UnescapeJson(const std::wstring& s);
    std::unordered_map<std::wstring, std::wstring> ParseFlatJson(const std::wstring& json);
    bool GetBool(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, bool def);
    int GetInt(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, int def);
    float GetFloat(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, float def);
    std::wstring GetStr(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, const std::wstring& def);
    std::wstring SanitizeId(const std::wstring& s);
}
