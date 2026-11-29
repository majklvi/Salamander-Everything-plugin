#pragma once

#include <windows.h>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>

namespace localization {
struct Label {
    std::wstring wide;
    std::string narrow;
};
inline HINSTANCE module{};
inline std::map<std::string, Label, std::less<>> labels;

inline std::wstring LoadLabel(HINSTANCE instance, UINT id)
{
    const wchar_t* text = nullptr;
    const int size = LoadStringW(instance, id, reinterpret_cast<LPWSTR>(&text), 0);
    return size ? std::wstring(text, size) : std::wstring{};
}

inline bool Initialize(HINSTANCE plugin, HINSTANCE language)
{
    if (!language) return false;
    decltype(labels) loaded;
    // The SPL also carries the English table. Its text provides stable lookup
    // keys to callers, including the metadata shared with the Everything SDK.
    for (UINT id = 4000; ; ++id) {
        auto key = LoadLabel(plugin, id);
        if (key.empty()) break;
        auto value = LoadLabel(language, id);
        if (value.empty()) return false;
        const int bytes = WideCharToMultiByte(CP_ACP, 0, value.data(), static_cast<int>(value.size()),
                                              nullptr, 0, nullptr, nullptr);
        if (!bytes) return false;
        std::string ansi(bytes, 0);
        WideCharToMultiByte(CP_ACP, 0, value.data(), static_cast<int>(value.size()),
                            ansi.data(), bytes, nullptr, nullptr);
        std::string asciiKey;
        for (const wchar_t c : key) {
            if (c > 127) return false;
            asciiKey.push_back(static_cast<char>(c));
        }
        loaded.emplace(std::move(asciiKey), Label{std::move(value), std::move(ansi)});
    }
    if (loaded.empty()) return false;
    labels = std::move(loaded);
    module = language;
    return true;
}
} // namespace localization

inline const char* UiText(const char* english)
{
    auto it = localization::labels.find(english);
    return it == localization::labels.end() ? english : it->second.narrow.c_str();
}

inline const wchar_t* UiWide(const char* english)
{
    auto it = localization::labels.find(english);
    return it == localization::labels.end() ? L"" : it->second.wide.c_str();
}

// Substitute numbered arguments in one pass. File names, filter names and
// property labels may themselves contain braces and must be copied literally.
inline std::string UiFormat(const char* english, std::initializer_list<std::string> args)
{
    std::string_view format(UiText(english));
    std::string result;
    for (size_t i = 0; i < format.size(); ++i) {
        if (format[i] == '{' && i + 2 < format.size() && format[i + 2] == '}' &&
            format[i + 1] >= '1' && static_cast<size_t>(format[i + 1] - '1') < args.size()) {
            result += args.begin()[format[i + 1] - '1'];
            i += 2;
        } else {
            result += format[i];
        }
    }
    return result;
}
