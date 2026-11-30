// Lookup, legacy fallbacks and dynamic content must survive adding another UI language.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "localization.h"

#include <cassert>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <string>
#include <string_view>

namespace l = nx::localization;
using l::Message;
using namespace std::literals;

static_assert(l::text(11, Message::Profiles) == "用户档案"sv);
static_assert(l::wide_text(11, Message::QuickSettings) == L"快速设置"sv);

// A future language can provide a partial table in any order.
constexpr l::Translation kPartial[] = {
    {Message::QuickSettings, {"Reglages", L"Reglages"}},
    {Message::Profiles, {"Profils", L"Profils"}},
};
constexpr auto kPartialCatalog = l::make_catalog(kPartial);
static_assert(kPartialCatalog.text[static_cast<std::size_t>(Message::Profiles)].narrow == "Profils"sv);
static_assert(kPartialCatalog.text[static_cast<std::size_t>(Message::NotSelected)].narrow == nullptr);

int main() {
    constexpr int zh = l::kSimplifiedChinese;
    assert(l::text(zh, Message::NotSelected) == "尚未选择"sv);
    assert(l::text(zh, Message::Profiles) == "用户档案"sv);
    assert(l::wide_text(zh, Message::QuickSettings) == L"快速设置"sv);
    assert(l::find(zh, L"Quick Settings") == L"快速设置"sv);
    assert(l::text(0, Message::Profiles) == "Profiles"sv);

    // A missing catalog must preserve every existing language's source text.
    for (int language = -1; language <= l::kLanguageCount; ++language) {
        if (language == zh) continue;
        for (std::size_t i = 0; i < l::kMessageCount; ++i) {
            const auto id = static_cast<Message>(i);
            assert(l::find(language, id) == nullptr);
            assert(std::string_view(l::text(language, id)) == l::text(0, id));
            assert(std::wstring_view(l::wide_text(language, id)) == l::wide_text(0, id));
        }
        const char original[] = "Profiles";
        const wchar_t wide_original[] = L"Quick Settings";
        assert(l::text(language, original) == original);
        assert(l::text(language, wide_original) == wide_original);
        assert(l::message(language, "the download failed (curl exit 28)", "update") ==
               "the download failed (curl exit 28)");
    }
    assert(l::find(zh, Message::Count) == nullptr);
    assert(l::text(zh, Message::Count) == ""sv);
    assert(l::wide_text(zh, Message::Count) == L""sv);
    assert(l::text(zh, static_cast<Message>(-1)) == ""sv);

    const char unknown[] = "An external diagnostic: file 100% intact";
    const wchar_t wide_unknown[] = L"An external diagnostic";
    assert(l::find(zh, unknown) == nullptr);
    assert(l::text(zh, unknown) == unknown);
    assert(l::text(zh, wide_unknown) == wide_unknown);
    assert(l::text(zh, static_cast<const char*>(nullptr)) == nullptr);
    assert(l::text(zh, static_cast<const wchar_t*>(nullptr)) == nullptr);

    // Identical English words can have different meanings in different contexts.
    assert(l::find(zh, "Set up", "launcher") == "配置"sv);
    assert(l::find(zh, "Set up", "setup") == "配置完成"sv);
    assert(l::find(zh, L"Set up", "setup") == L"配置完成"sv);
    assert(l::find(zh, "Set up", "unknown context") == nullptr);
    assert(l::message(zh, "this is the newest version", "update") == "当前已是最新版本");
    assert(l::message(zh, "this is the newest version") == "this is the newest version");

    // Keep filenames, URLs and diagnostics verbatim when translating surrounding text.
    assert(l::message(zh, "couldn't move F:/更新/Game (backup).exe aside (is SuperWonders running twice?)", "update") ==
           "无法暂存文件 F:/更新/Game (backup).exe（是否同时运行了两个 SuperWonders？）");
    assert(l::message(zh, "the download failed (curl exit 28)", "update") == "下载失败（curl 退出码：28）");
    const std::string url = "https://example.invalid/Game%20files.zip?token=a%2Fb&name=更新";
    assert(l::message(zh, "download: " + url, "update") == "下载失败：" + url);
    assert(l::message(zh, "couldn't put x", "update") == "couldn't put x");
    assert(l::message(zh, "the download failed (curl exit ", "update") == "the download failed (curl exit ");
    assert(l::message(zh, "", "update").empty());

    char line[256];
    std::snprintf(line, sizeof line, l::text(zh, Message::AboutMinLeft), 7ull, 100ull, 7, 2);
    assert(line == "7 / 100   7%   预计剩余约 2 分钟"sv);
    std::snprintf(line, sizeof line, l::text(zh, Message::ProfileCountFormat), std::size_t(3));
    assert(line == "本地用户档案（3/8）"sv);
    std::snprintf(line, sizeof line, l::text(zh, Message::SetupCopyingGameFilesProgress), 35ull, 99ull);
    assert(line == "正在复制游戏文件（35 / 99 MB）"sv);
    std::snprintf(line, sizeof line, l::text(zh, Message::SetupCompilingGameCodeProgress), 7ull, 100ull);
    assert(line == "正在编译游戏代码（7 / 100）"sv);
    std::snprintf(line, sizeof line, l::text(zh, Message::SetupGameReadyTime), 61ull);
    assert(line == "游戏配置已完成（61 秒）"sv);
    wchar_t wide_line[64];
    std::swprintf(wide_line, std::size(wide_line), l::wide_text(zh, Message::Key), 65);
    assert(wide_line == L"按键 65"sv);
}
