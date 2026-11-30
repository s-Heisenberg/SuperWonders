// Additional UI text, using the same language indices as the existing menu tables.
#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace nx::localization {

inline constexpr int kSimplifiedChinese = 11;
inline constexpr int kLanguageCount = 13;

enum class Message : std::size_t {
#define NX_LOCALIZATION_SOURCE(id, context, source) id,
#include "localization/messages.inc"
#undef NX_LOCALIZATION_SOURCE
    Count
};

inline constexpr std::size_t kMessageCount = static_cast<std::size_t>(Message::Count);

struct TranslatedText {
    const char* narrow = nullptr;
    const wchar_t* wide = nullptr;
};

struct Translation {
    Message id;
    TranslatedText text;
};

// Only fixed prefixes and suffixes are translated; the middle is copied verbatim.
struct Pattern {
    std::string_view context, prefix, suffix, translated_prefix, translated_suffix;
};

struct Catalog {
    std::array<TranslatedText, kMessageCount> text{};
    std::span<const Pattern> patterns{};
};

// Entries can be reordered or omitted: message IDs determine their table slots.
constexpr Catalog make_catalog(std::span<const Translation> translations,
                               std::span<const Pattern> patterns = {}) {
    Catalog result;
    for (const auto& entry : translations) {
        const auto index = static_cast<std::size_t>(entry.id);
        if (index < kMessageCount) result.text[index] = entry.text;
    }
    result.patterns = patterns;
    return result;
}

namespace detail {

struct Source {
    std::string_view context;
    const char* narrow;
    const wchar_t* wide;
};

inline constexpr std::array<Source, kMessageCount> kSources = {{
#define NX_LOCALIZATION_SOURCE(id, context, source) {context, source, L##source},
#include "localization/messages.inc"
#undef NX_LOCALIZATION_SOURCE
}};

inline constexpr Translation kZhCnTranslations[] = {
#define NX_LOCALIZATION_TRANSLATION(id, translation) {Message::id, {translation, L##translation}},
#define NX_LOCALIZATION_PATTERN(context, prefix, suffix, translated_prefix, translated_suffix)
#include "localization/zh_cn.inc"
#undef NX_LOCALIZATION_TRANSLATION
#undef NX_LOCALIZATION_PATTERN
};

inline constexpr Pattern kZhCnPatterns[] = {
#define NX_LOCALIZATION_TRANSLATION(id, translation)
#define NX_LOCALIZATION_PATTERN(context, prefix, suffix, translated_prefix, translated_suffix) \
    {context, prefix, suffix, translated_prefix, translated_suffix},
#include "localization/zh_cn.inc"
#undef NX_LOCALIZATION_TRANSLATION
#undef NX_LOCALIZATION_PATTERN
};

inline constexpr Catalog kZhCnCatalog = make_catalog(kZhCnTranslations, kZhCnPatterns);

// Register additional catalogs here. Empty slots preserve the caller's original text.
// English is the source fallback, so its find() result also remains empty.
inline constexpr auto kCatalogs = [] {
    std::array<const Catalog*, kLanguageCount> result{};
    result[kSimplifiedChinese] = &kZhCnCatalog;
    return result;
}();

constexpr const Catalog* catalog(int language) {
    return language >= 0 && language < kLanguageCount ? kCatalogs[language] : nullptr;
}

}  // namespace detail

// find() returns nullptr on a missing translation; callers can retain legacy table fallbacks.
constexpr const char* find(int language, Message message) {
    const auto index = static_cast<std::size_t>(message);
    const auto* catalog = detail::catalog(language);
    return catalog && index < kMessageCount ? catalog->text[index].narrow : nullptr;
}

constexpr const char* text(int language, Message message) {
    if (const char* translated = find(language, message)) return translated;
    const auto index = static_cast<std::size_t>(message);
    return index < kMessageCount ? detail::kSources[index].narrow : "";
}

constexpr const wchar_t* wide_text(int language, Message message) {
    const auto index = static_cast<std::size_t>(message);
    if (index >= kMessageCount) return L"";
    const auto* catalog = detail::catalog(language);
    if (catalog && catalog->text[index].wide) return catalog->text[index].wide;
    return detail::kSources[index].wide;
}

// Source/context lookup adapts existing label arrays and external setup/update messages.
constexpr const char* find(int language, std::string_view original, std::string_view context = {}) {
    if (!detail::catalog(language)) return nullptr;
    for (std::size_t i = 0; i < kMessageCount; ++i) {
        const auto& source = detail::kSources[i];
        if (source.context == context && original == source.narrow)
            return find(language, static_cast<Message>(i));
    }
    return nullptr;
}

constexpr const wchar_t* find(int language, std::wstring_view original, std::string_view context = {}) {
    const auto* catalog = detail::catalog(language);
    if (!catalog) return nullptr;
    for (std::size_t i = 0; i < kMessageCount; ++i) {
        const auto& source = detail::kSources[i];
        if (source.context == context && original == source.wide) return catalog->text[i].wide;
    }
    return nullptr;
}

constexpr const char* find(int language, const char* original, std::string_view context = {}) {
    return original ? find(language, std::string_view(original), context) : nullptr;
}

constexpr const wchar_t* find(int language, const wchar_t* original, std::string_view context = {}) {
    return original ? find(language, std::wstring_view(original), context) : nullptr;
}

constexpr const char* text(int language, const char* original, std::string_view context = {}) {
    if (const char* translated = find(language, original, context)) return translated;
    return original;
}

constexpr const wchar_t* text(int language, const wchar_t* original, std::string_view context = {}) {
    if (const wchar_t* translated = find(language, original, context)) return translated;
    return original;
}

inline std::string message(int language, std::string_view original, std::string_view context = {}) {
    if (const char* translated = find(language, original, context)) return translated;
    if (const auto* catalog = detail::catalog(language)) {
        for (const auto& pattern : catalog->patterns) {
            if (context == pattern.context && original.size() >= pattern.prefix.size() + pattern.suffix.size() &&
                original.starts_with(pattern.prefix) && original.ends_with(pattern.suffix)) {
                return std::string(pattern.translated_prefix) +
                       std::string(original.substr(pattern.prefix.size(),
                                   original.size() - pattern.prefix.size() - pattern.suffix.size())) +
                       std::string(pattern.translated_suffix);
            }
        }
    }
    return std::string(original);
}

}  // namespace nx::localization
