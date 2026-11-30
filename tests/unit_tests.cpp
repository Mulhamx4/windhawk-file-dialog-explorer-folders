// Unit tests for the mod's logic that doesn't need a dialog on screen:
// stored lists, pins, per-program folders, names, and text direction.
// Built and run on Windows by scripts/run-unit-tests.sh (CI: windows-latest).
#include "../mods/file-dialog-explorer-folders.wh.cpp"

#include <cstdio>

namespace {

int g_failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++;                                               \
        }                                                               \
    } while (0)

using List = std::vector<std::wstring>;

void TestLines() {
    CHECK(SplitLines(L"").empty());
    CHECK((SplitLines(L"a\nb\n") == List{L"a", L"b"}));
    CHECK((SplitLines(L"a\n\nb") == List{L"a", L"b"}));
    CHECK(JoinLines({L"a", L"b"}) == L"a\nb\n");
    CHECK(SplitLines(JoinLines({L"C:\\x", L"D:\\y"})) == (List{L"C:\\x", L"D:\\y"}));
}

void TestPushFront() {
    List l = {L"C:\\A", L"C:\\B", L"C:\\C"};
    PushFront(l, {L"c:\\c"}, 3);  // same folder, other case: moves, no duplicate
    CHECK((l == List{L"c:\\c", L"C:\\A", L"C:\\B"}));
    PushFront(l, {L"C:\\D", L"C:\\E"}, 3);  // most recent first, limit kept
    CHECK((l == List{L"C:\\D", L"C:\\E", L"c:\\c"}));
    CHECK(ContainsPath(l, L"C:\\C"));
    RemovePath(l, L"C:\\E");
    CHECK((l == List{L"C:\\D", L"c:\\c"}));
}

void TestRecentStorage() {
    TestStore().clear();
    RememberFolders({L"C:\\One", L"C:\\Two"});
    RememberFolders({L"C:\\Three"});
    CHECK((LoadRecent() == List{L"C:\\Three", L"C:\\One", L"C:\\Two"}));
    ForgetRecent(L"c:\\one");
    CHECK((LoadRecent() == List{L"C:\\Three", L"C:\\Two"}));
    List many;
    for (int i = 0; i < 40; i++) {
        many.push_back(L"C:\\F" + std::to_wstring(i));
    }
    RememberFolders(many);
    CHECK(LoadRecent().size() == kMaxStoredRecent);
    CHECK(LoadRecent().front() == L"C:\\F0");
}

void TestPins() {
    TestStore().clear();
    SetPinned(L"C:\\A", true);
    SetPinned(L"C:\\B", true);
    CHECK((LoadPinned() == List{L"C:\\A", L"C:\\B"}));  // new pins go last
    SetPinned(L"C:\\A", true);                           // pinning again moves it last
    CHECK((LoadPinned() == List{L"C:\\B", L"C:\\A"}));
    SetPinned(L"c:\\b", false);
    CHECK((LoadPinned() == List{L"C:\\A"}));
    for (int i = 0; i < 25; i++) {
        SetPinned(L"C:\\P" + std::to_wstring(i), true);
    }
    CHECK(LoadPinned().size() == kMaxPinned);
    CHECK(LoadPinned().back() == L"C:\\P24");
}

void TestCollapsed() {
    TestStore().clear();
    CHECK(!LoadCollapsed());
    SaveCollapsed(true);
    CHECK(LoadCollapsed());
    SaveCollapsed(false);
    CHECK(!LoadCollapsed());
}

void TestProgramFolders() {
    TestStore().clear();
    CHECK(LoadProgramFolder(L"a.exe").empty());
    SaveProgramFolder(L"a.exe", L"C:\\X");
    SaveProgramFolder(L"aa.exe", L"C:\\Y");
    SaveProgramFolder(L"a.exe", L"C:\\Z");
    CHECK(LoadProgramFolder(L"a.exe") == L"C:\\Z");
    CHECK(LoadProgramFolder(L"aa.exe") == L"C:\\Y");  // no prefix mix-up
    CHECK(LoadProgramFolder(L"b.exe").empty());
    CHECK(LoadList(kProgramFoldersKey).size() == 2);
}

void TestListStorage() {
    TestStore().clear();
    SaveList(kPinnedKey, {L"C:\\A", L"C:\\B", L"C:\\C"});
    CHECK(TestStore()[L"pinnedCount"] == L"3");
    CHECK(TestStore()[L"pinned1"] == L"C:\\B");  // one value per entry, no line breaks
    SaveList(kPinnedKey, {L"C:\\Z"});
    CHECK((LoadPinned() == List{L"C:\\Z"}));
    CHECK(TestStore()[L"pinned1"].empty());  // entries past the end are cleared
    CHECK(TestStore()[L"pinned2"].empty());
    std::wstring longPath = L"C:\\" + std::wstring(30000, L'x');
    SaveList(kRecentKey, {longPath, L"C:\\Short"});
    CHECK((LoadRecent() == List{longPath, L"C:\\Short"}));
}

void TestListCache() {
    TestStore().clear();
    SaveList(kPinnedKey, {L"C:\\A", L"C:\\B"});
    const std::wstring version = TestStore()[L"storageVersion"];
    CHECK(!version.empty() && version != L"0");

    // Saving the same list again writes nothing, not even a new version.
    SaveList(kPinnedKey, {L"C:\\A", L"C:\\B"});
    CHECK(TestStore()[L"storageVersion"] == version);

    // Another process changes the list and the version: it's re-read.
    TestStore()[L"pinned1"] = L"C:\\Other";
    CHECK((LoadPinned() == List{L"C:\\A", L"C:\\B"}));  // same version: cached copy
    TestStore()[L"storageVersion"] = L"12345";
    CHECK((LoadPinned() == List{L"C:\\A", L"C:\\Other"}));

    // A per-program folder is updated in place, keeping the order.
    TestStore().clear();
    SaveProgramFolder(L"a.exe", L"C:\\A1");
    SaveProgramFolder(L"b.exe", L"C:\\B1");
    SaveProgramFolder(L"a.exe", L"C:\\A2");
    CHECK((LoadList(kProgramFoldersKey) == List{L"b.exe|C:\\B1", L"a.exe|C:\\A2"}));
    CHECK(LoadProgramFolder(L"a.exe") == L"C:\\A2");
}

void TestMigration() {
    TestStore().clear();
    TestStore()[L"recentFolders"] = L"C:\\R1\nC:\\R2\n";
    TestStore()[L"pinnedFolders"] = L"C:\\P1\n";
    TestStore()[L"programFolders"] = L"notepad.exe\tC:\\Notes\npaint.exe\tC:\\Pics\n";
    MigrateLegacyStorage();
    CHECK((LoadRecent() == List{L"C:\\R1", L"C:\\R2"}));
    CHECK((LoadPinned() == List{L"C:\\P1"}));
    CHECK(LoadProgramFolder(L"notepad.exe") == L"C:\\Notes");
    CHECK(LoadProgramFolder(L"paint.exe") == L"C:\\Pics");
    CHECK(TestStore()[L"recentFolders"].empty());  // migrated once, then cleared
    CHECK(TestStore()[L"programFolders"].empty());

    // A leftover old value never overwrites lists already in the new format.
    TestStore()[L"pinnedFolders"] = L"C:\\Old\n";
    MigrateLegacyStorage();
    CHECK((LoadPinned() == List{L"C:\\P1"}));
}

void TestRemotePaths() {
    CHECK(IsRemotePath(L"\\\\server\\share\\dir"));
    CHECK(!IsRemotePath(L"C:\\Windows"));
    CHECK(!IsRemotePath(L"relative\\path"));
    CHECK(DirExistsQuick(L"\\\\offline-server\\share"));  // never touched
    CHECK(DirExistsQuick(L"C:\\Windows"));
    CHECK(!DirExistsQuick(L"C:\\Windows\\notepad.exe"));  // a file, not a folder
}

void TestNames() {
    CHECK(LeafName(L"D:\\Work\\Photos") == L"Photos");
    CHECK(LeafName(L"D:\\Work\\Photos\\") == L"Photos");
    CHECK(LeafName(L"C:\\") == L"C:\\");
    CHECK(ParentPath(L"D:\\Work\\Photos") == L"D:\\Work");
    CHECK(LeafName(ParentPath(L"\\\\server\\share\\dir")) == L"share");

    std::vector<Item> items;
    items.push_back({ItemKind::Section, L"RECENT"});
    items.push_back({ItemKind::Folder, L"PNG", L"D:\\Brand\\PNG"});
    items.push_back({ItemKind::Folder, L"png", L"D:\\Other\\png"});
    items.push_back({ItemKind::Folder, L"Docs", L"D:\\Docs"});
    DisambiguateNames(items);
    CHECK(items[0].text == L"RECENT");
    CHECK(items[1].text == L"PNG  \x00B7  Brand");
    CHECK(items[2].text == L"png  \x00B7  Other");
    CHECK(items[3].text == L"Docs");
}

void TestTextDirection() {
    CHECK(StartsWithRtl(L"\x0627\x0644\x0639\x0631\x0636 5"));  // Arabic word, then 5
    CHECK(StartsWithRtl(L"5 \x0627\x0644\x0639\x0631\x0636"));  // digits are not strong
    CHECK(!StartsWithRtl(L"Report \x0627\x0644\x0639\x0631\x0636"));
    CHECK(!StartsWithRtl(L"123"));
    CHECK(!StartsWithRtl(L""));
}

}  // namespace

int main() {
    TestLines();
    TestPushFront();
    TestRecentStorage();
    TestPins();
    TestCollapsed();
    TestProgramFolders();
    TestListStorage();
    TestListCache();
    TestMigration();
    TestRemotePaths();
    TestNames();
    TestTextDirection();
    if (g_failures) {
        std::printf("%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("All checks passed\n");
    return 0;
}
