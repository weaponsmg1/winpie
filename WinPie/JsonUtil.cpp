#include "JsonUtil.h"
#include "windows.h"
#include "fstream"
#include "sstream"
#include "cwctype"

namespace JsonUtil
{
    std::wstring ToLower(std::wstring s)
    {
        for (auto& ch : s)
        {
            ch = (wchar_t)towlower(ch);
        }
        return s;
    }

    std::string WideToUtf8(const std::wstring& w)
    {
        if (w.empty())
        {
            return {};
        }
        int sz = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string out(sz, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), out.data(), sz, nullptr, nullptr);
        return out;
    }

    std::wstring Utf8ToWide(const std::string& s)
    {
        if (s.empty())
        {
            return {};
        }
        int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
        std::wstring out(sz, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), sz);
        return out;
    }

    std::wstring ReadFileUtf8(const fs::path& p)
    {
        std::ifstream f(p, std::ios::binary);
        if (!f)
        {
            return {};
        }
        std::ostringstream ss;
        ss << f.rdbuf();
        return Utf8ToWide(ss.str());
    }

    bool WriteFileUtf8(const fs::path& p, const std::wstring& content)
    {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream f(p, std::ios::binary | std::ios::trunc);
        if (!f)
        {
            return false;
        }
        std::string utf8 = WideToUtf8(content);
        f.write(utf8.data(), (std::streamsize)utf8.size());
        return f.good();
    }

    std::wstring EscapeJson(const std::wstring& s)
    {
        std::wstring out;
        out.reserve(s.size() + 8);
        for (wchar_t c : s)
        {
            switch (c)
            {
            case L'\\': out += L"\\\\"; break;
            case L'"':  out += L"\\\""; break;
            case L'\n': out += L"\\n";  break;
            case L'\r': out += L"\\r";  break;
            case L'\t': out += L"\\t";  break;
            default:    out += c;       break;
            }
        }
        return out;
    }

    std::wstring UnescapeJson(const std::wstring& s)
    {
        std::wstring out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i)
        {
            if (s[i] == L'\\' && i + 1 < s.size())
            {
                wchar_t n = s[++i];
                switch (n)
                {
                case L'\\': out += L'\\'; break;
                case L'"':  out += L'"';  break;
                case L'n':  out += L'\n'; break;
                case L'r':  out += L'\r'; break;
                case L't':  out += L'\t'; break;
                default:    out += n;     break;
                }
            }
            else
            {
                out += s[i];
            }
        }
        return out;
    }

    std::unordered_map<std::wstring, std::wstring> ParseFlatJson(const std::wstring& json)
    {
        std::unordered_map<std::wstring, std::wstring> map;
        size_t i = 0;
        size_t n = json.size();
        auto skipWs = [&]()
        {
            while (i < n && iswspace(json[i]))
            {
                ++i;
            }
        };
        auto readString = [&]() -> std::wstring
        {
            if (i >= n || json[i] != L'"')
            {
                return {};
            }
            ++i;
            std::wstring raw;
            while (i < n)
            {
                if (json[i] == L'\\' && i + 1 < n)
                {
                    raw += json[i++];
                    raw += json[i++];
                }
                else if (json[i] == L'"')
                {
                    ++i;
                    break;
                }
                else
                {
                    raw += json[i++];
                }
            }
            return UnescapeJson(raw);
        };

        while (i < n)
        {
            skipWs();
            if (i < n && json[i] == L'"')
            {
                std::wstring key = readString();
                skipWs();
                if (i < n && json[i] == L':')
                {
                    ++i;
                    skipWs();
                    if (i < n && json[i] == L'"')
                    {
                        map[key] = readString();
                    }
                    else
                    {
                        std::wstring val;
                        while (i < n && json[i] != L',' && json[i] != L'}' && !iswspace(json[i]))
                        {
                            val += json[i++];
                        }
                        map[key] = val;
                    }
                }
            }
            else
            {
                ++i;
            }
        }
        return map;
    }

    bool GetBool(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, bool def)
    {
        auto it = m.find(k);
        if (it == m.end())
        {
            return def;
        }
        return it->second == L"true" || it->second == L"1";
    }

    int GetInt(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, int def)
    {
        auto it = m.find(k);
        if (it == m.end())
        {
            return def;
        }
        try
        {
            return std::stoi(it->second);
        }
        catch (...)
        {
            return def;
        }
    }

    float GetFloat(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, float def)
    {
        auto it = m.find(k);
        if (it == m.end())
        {
            return def;
        }
        try
        {
            return std::stof(it->second);
        }
        catch (...)
        {
            return def;
        }
    }

    std::wstring GetStr(const std::unordered_map<std::wstring, std::wstring>& m, const std::wstring& k, const std::wstring& def)
    {
        auto it = m.find(k);
        if (it == m.end())
        {
            return def;
        }
        return it->second;
    }

    std::wstring SanitizeId(const std::wstring& s)
    {
        std::wstring out;
        for (wchar_t c : s)
        {
            if (iswalnum(c))
            {
                out += (wchar_t)towlower(c);
            }
            else if (c == L' ' || c == L'-' || c == L'_')
            {
                out += L'-';
            }
        }
        if (out.empty())
        {
            out = L"custom-theme";
        }
        return out;
    }
}
