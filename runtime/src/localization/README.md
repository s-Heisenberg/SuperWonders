# Maintaining additional UI translations

The existing project stores translations in C++ static tables such as the
launcher's `LauncherText` / `kLauncherText`, the menu's `Labels` / `kLabels`, and
the language-indexed resolution arrays. Those tables continue to work as before.
This catalog follows the same approach for UI text that previously had no
translation entry. It does not load a translation file at runtime.

- [messages.inc](./messages.inc) defines message IDs, English source text and
  optional matching contexts.
- [zh_cn.inc](./zh_cn.inc) contains the additional Simplified Chinese translations.
- [localization.h](../localization.h) builds immutable language tables and provides
  the shared lookup API.
- [localization_test.cpp](../../../tests/localization_test.cpp) checks lookup,
  fallbacks, contexts, dynamic content and formatting. The font coverage check
  also scans these catalogs.

## Ordinary UI text

The source table contains an entry such as:

```cpp
NX_LOCALIZATION_SOURCE(Profiles, "", "Profiles")
```

The Simplified Chinese table supplies its translation:

```cpp
NX_LOCALIZATION_TRANSLATION(Profiles, "用户档案")
```

An ImGui call uses the message ID:

```cpp
ImGui::TextUnformatted(ui::text(localization::Message::Profiles));
```

Outside the presenting thread, pass the language explicitly:

```cpp
localization::text(language, localization::Message::Profiles);
localization::wide_text(language, localization::Message::QuickSettings);
```

The narrow text is UTF-8. Wide text for the native Windows panel is generated
from the same translation with an `L` literal prefix, so it does not require a
second translation table. Lookup reads immutable data and has no global locale
state. The overlay's `ui::text` wrapper reads its selected menu language and is
for the presenting thread.

Keep the existing message IDs when changing wording; append IDs for new messages.
Translation entries may be reordered. Omitted entries use the English source
when called by ID. `find(language, id)` instead returns `nullptr`, letting a
caller keep its existing multilingual table or special fallback.

## Existing tables and dynamic messages

Legacy label arrays can use `text(language, original, context)`. If no translation
exists for that exact source/context pair, this overload returns the caller's
original pointer, preserving the existing wording. It must not replace an entire
legacy multilingual table with the English fallback of the ID overload.

Contexts distinguish identical English words with different meanings. For
example, `"Set up"` in the `"launcher"` context names the configuration action,
while `"Set up"` in the `"setup"` context reports that configuration finished.
Ordinary ID lookup does not require callers to pass a context.

`message(language, original, "update")` translates registered exact messages and
prefix/suffix patterns. A pattern entry in a language table looks like:

```cpp
NX_LOCALIZATION_PATTERN("update", "the download failed (curl exit ", ")",
                        "下载失败（curl 退出码：", "）")
```

The text between the source prefix and suffix is copied verbatim. This preserves
filenames, URLs, version numbers and system-error details. Unrecognized messages
remain unchanged. Setup progress still uses the builder's existing English
protocol; its display formatter looks up catalog formats and substitutes the
original numeric arguments.

## Registering another language

Use the existing menu language index (0 through 12; Simplified Chinese is 11).
Create a language table, for example `fr.inc`, with
`NX_LOCALIZATION_TRANSLATION` entries for the IDs it supports. In
[localization.h](../localization.h), build its translation array the same way as
the Simplified Chinese array:

```cpp
inline constexpr Translation kFrTranslations[] = {
#define NX_LOCALIZATION_TRANSLATION(id, translation) {Message::id, {translation, L##translation}},
#define NX_LOCALIZATION_PATTERN(context, prefix, suffix, translated_prefix, translated_suffix)
#include "localization/fr.inc"
#undef NX_LOCALIZATION_TRANSLATION
#undef NX_LOCALIZATION_PATTERN
};
inline constexpr Catalog kFrCatalog = make_catalog(kFrTranslations);
```

Add `result[3] = &kFrCatalog;` inside the `kCatalogs` registration lambda.
If that language supplies dynamic patterns, build its `Pattern` array using the
same second include pass as `kZhCnPatterns` and pass it to `make_catalog` as the
second argument. Partial catalogs are supported; every message ID may occur only
once within a language table.

Unregistered language slots remain empty. This keeps the other languages' current
wording and legacy table fallbacks. English (index 0) also stays unregistered:
`text` uses the source fallback, while `find` reports no translation. Adding a
language requires no new language-selection conditions in each UI call.

## Translation checks

Keep printf placeholders, their order and their types unchanged: `%d`, `%zu`,
`%llu`, `%s` and `%%` are part of the format contract. Keep ImGui `##` identifiers,
configuration keys, paths and other internal strings out of translation entries.

Save these files as UTF-8. If a translation introduces new glyphs, update the
requested atlas ranges and the appropriate bundled font subset; see the
[font maintenance notes](../../../third_party/fonts/NotoFallback/README.md).
Run the `localization` and `overlay_font_coverage` CTest checks along with the
tests for the affected UI helpers, and build the host application.
