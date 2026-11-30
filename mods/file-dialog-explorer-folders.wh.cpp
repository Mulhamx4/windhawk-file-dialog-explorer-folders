// ==WindhawkMod==
// @id              file-dialog-explorer-folders
// @name            Explorer Folders in File Dialogs
// @description     Shows the folders you have open in File Explorer next to every Open/Save dialog, so you can jump to them with one click
// @version         1.1
// @author          Mulhamx4
// @github          https://github.com/Mulhamx4
// @homepage        https://github.com/Mulhamx4/windhawk-file-dialog-explorer-folders
// @include         *
// @compilerOptions -lole32 -loleaut32 -lshell32 -lgdi32 -ldwmapi
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Explorer Folders in File Dialogs

When an **Open** or **Save As** dialog appears in any program, a small panel
shows up next to it with:

* **The folders open in File Explorer right now.** The most recently used
  window comes first, and Windows 11 Explorer tabs are supported.
* **Recently used folders.**

Click a folder and the dialog jumps there right away. If you typed a file
name in a Save dialog, the mod keeps it.

## Keyboard shortcuts (inside an Open/Save dialog)
* `Ctrl+G` jumps to the last active File Explorer folder.
* `Alt+1` … `Alt+9` jump to the numbered folders in the panel.

## Options
* **Auto-jump:** when a dialog opens, it goes straight to the folder you were
  last working on in File Explorer.
* Light/dark theme (or follow Windows), English/Arabic interface, panel width,
  and number of recent folders.

## Notes
* The mod works with the standard Windows Open/Save dialogs, which almost all
  programs use. Programs that draw their own custom dialog are not supported.
* A program running as administrator can't read the File Explorer windows of
  a normal user session, so only the recent folders are shown for it.
* Clicking a folder only moves the dialog there; it never presses Save or
  Open. In a "Select folder" dialog, press *Select Folder* yourself.
* Microsoft Office shows its own Save/Open page first. Click *Browse* (or
  *More options*) to get the Windows dialog, and the panel appears.

---

## بالعربي
عند ظهور نافذة **فتح** أو **حفظ باسم** في أي برنامج، تظهر بجانبها لوحة فيها
المجلدات المفتوحة الآن في مستكشف الملفات والمجلدات المستخدمة مؤخراً. اضغط على
أي مجلد لتنتقل إليه النافذة فوراً، ويبقى اسم الملف الذي كتبته كما هو.
الاختصارات: `Ctrl+G` لآخر مجلد في المستكشف، و`Alt+1` … `Alt+9` للمجلدات المرقّمة.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- showPanel: true
  $name: Show the folders panel
  $description: Show a panel with File Explorer folders next to Open/Save dialogs
- autoNavigate: false
  $name: Auto-jump to the last Explorer folder
  $description: When an Open/Save dialog appears, jump automatically to the most recently used File Explorer folder
- hotkeys: true
  $name: Keyboard shortcuts
  $description: "Inside an Open/Save dialog: Ctrl+G jumps to the last Explorer folder, Alt+1 to Alt+9 jump to the numbered folders"
- showRecent: true
  $name: Show recent folders
  $description: Also list folders you used recently that are no longer open in File Explorer
- recentCount: 8
  $name: Number of recent folders
- panelWidth: 320
  $name: Panel width
  $description: Width of the panel, in pixels at 100% scaling (200 to 800)
- theme: auto
  $name: Theme
  $options:
  - auto: Follow Windows
  - light: Light
  - dark: Dark
- language: auto
  $name: Language
  $options:
  - auto: Follow Windows
  - en: English
  - ar: العربية (Arabic)
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <exdisp.h>
#include <servprov.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <algorithm>
#include <atomic>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------------------
// COM identifiers (defined locally to avoid depending on uuid libraries)
// ---------------------------------------------------------------------------
static const CLSID kCLSID_ShellWindows = {0x9BA05972, 0xF6A8, 0x11CF, {0xA4, 0x42, 0x00, 0xA0, 0xC9, 0x0A, 0x8F, 0x39}};
static const IID kIID_IShellWindows = {0x85CB6900, 0x4D95, 0x11CF, {0x96, 0x0C, 0x00, 0x80, 0xC7, 0xF4, 0xEE, 0x85}};
static const IID kIID_IWebBrowserApp = {0x0002DF05, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID kIID_IServiceProvider = {0x6D5140C1, 0x7436, 0x11CE, {0x80, 0x34, 0x00, 0xAA, 0x00, 0x60, 0x09, 0xFA}};
static const GUID kSID_STopLevelBrowser = {0x4C96BE40, 0x915C, 0x11CF, {0x99, 0xD3, 0x00, 0xAA, 0x00, 0x4A, 0xE8, 0x37}};
static const IID kIID_IShellBrowser = {0x000214E2, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
static const IID kIID_IFolderView = {0xCDE725B0, 0xCCC9, 0x4519, {0x91, 0x7E, 0x32, 0x5D, 0x72, 0xFA, 0xB4, 0xCE}};
static const IID kIID_IPersistFolder2 = {0x1AC3D9F0, 0x175C, 0x11D1, {0x95, 0xBE, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x4F}};

template <typename T>
class ComPtr {
   public:
    ComPtr() = default;
    ~ComPtr() { Reset(); }
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    T* Get() const { return p_; }
    T* operator->() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }
    T** Put() {
        Reset();
        return &p_;
    }
    void** PutVoid() { return reinterpret_cast<void**>(Put()); }
    void Reset() {
        if (p_) {
            p_->Release();
            p_ = nullptr;
        }
    }

   private:
    T* p_ = nullptr;
};

// ---------------------------------------------------------------------------
// Constants and state
// ---------------------------------------------------------------------------
constexpr wchar_t kPanelClass[] = L"WhFileDialogExplorerFoldersPanel";
constexpr UINT WM_APP_HOTKEY = WM_APP + 1;
constexpr UINT WM_APP_SETTINGS = WM_APP + 2;
constexpr UINT_PTR TIMER_WATCH = 1;
constexpr UINT_PTR TIMER_REFRESH = 2;
constexpr UINT_PTR TIMER_AUTONAV = 3;
constexpr UINT_PTR TIMER_RESTORE = 4;
constexpr WPARAM kNavMagic = 0x46444546;  // guards our registered message
constexpr size_t kMaxStoredRecent = 30;
constexpr int kFileNameComboId = 1148;    // cmb13
constexpr int kFileNameEditId = 1152;     // edt1

enum class Theme { Auto, Light, Dark };

struct Settings {
    bool showPanel = true;
    bool autoNavigate = false;
    bool hotkeys = true;
    bool showRecent = true;
    int recentCount = 8;
    int panelWidth = 320;
    Theme theme = Theme::Auto;
    bool arabic = false;
};

struct Strings {
    PCWSTR title;
    PCWSTR openSection;
    PCWSTR recentSection;
    PCWSTR noExplorer;
};

const Strings kStringsEn = {L"Explorer folders", L"OPEN IN FILE EXPLORER", L"RECENT",
                            L"No File Explorer windows are open."};
const Strings kStringsAr = {L"مجلدات المستكشف", L"مفتوحة الآن في المستكشف", L"مستخدمة مؤخراً",
                            L"لا توجد نوافذ مستكشف ملفات مفتوحة."};

enum class ItemKind { Section, Folder, Message };

struct Item {
    ItemKind kind;
    std::wstring text;
    std::wstring path;
    HICON icon = nullptr;
    int number = 0;
    int top = 0;
    int height = 0;
};

struct FolderInfo {
    std::wstring name;
    HICON icon = nullptr;
};

struct Colors {
    COLORREF bg, border, text, sub, hover, accent, section, separator;
};

// Shared with hooks running on dialog threads.
HANDLE g_thread;
HANDLE g_readyEvent;
DWORD g_threadId;
UINT g_navMsg;
std::atomic<HWND> g_curDlg{nullptr};
std::atomic<bool> g_hotkeysEnabled{true};

// Owned by the worker thread.
Settings g_settings;
HWND g_panel;
bool g_classRegistered;
HWINEVENTHOOK g_winEventHook;
HHOOK g_kbHook;
DWORD g_kbThread;
bool g_panelVisible;
bool g_dialogMoving;
RECT g_lastDlgRect;
UINT g_dpi = 96;
std::vector<Item> g_items;
std::wstring g_signature;
int g_contentHeight;
int g_hover = -1;
int g_pressed = -1;
int g_scroll;
bool g_trackingMouse;
std::unordered_map<std::wstring, FolderInfo> g_folderCache;
HFONT g_fontTitle, g_fontName, g_fontPath, g_fontSection, g_fontBadge;
UINT g_fontDpi;
Colors g_colors;

struct PendingRestore {
    HWND edit = nullptr;
    std::wstring oldText;
    std::wstring target;
} g_restore;

struct NavRequest {
    HWND dlg;
    std::wstring path;
    HWND edit = nullptr;
    std::wstring oldText;
    std::wstring target;
    bool done = false;
};

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
const Strings& Str() {
    return g_settings.arabic ? kStringsAr : kStringsEn;
}

int Sc(int v) {
    return MulDiv(v, g_dpi, 96);
}

std::wstring GetClassStr(HWND hwnd) {
    wchar_t buf[64];
    int n = GetClassNameW(hwnd, buf, ARRAYSIZE(buf));
    return std::wstring(buf, n > 0 ? n : 0);
}

std::wstring ToLower(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(s.data(), static_cast<DWORD>(s.size()));
    }
    return s;
}

bool SamePath(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
}

bool IsUncPath(const std::wstring& p) {
    return p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\';
}

bool DirExistsQuick(const std::wstring& p) {
    if (IsUncPath(p)) {
        return true;  // don't block on network paths
    }
    DWORD attr = GetFileAttributesW(p.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

bool IsOwnProcessWindow(HWND hwnd) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    return pid == GetCurrentProcessId();
}

std::wstring GetWindowTextStr(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    std::wstring s(len + 1, L'\0');
    int got = GetWindowTextW(hwnd, s.data(), len + 1);
    s.resize(got > 0 ? got : 0);
    return s;
}

std::optional<std::wstring> GetTextTimeout(HWND hwnd) {
    DWORD_PTR len = 0;
    if (!SendMessageTimeoutW(hwnd, WM_GETTEXTLENGTH, 0, 0, SMTO_ABORTIFHUNG, 1000, &len)) {
        return std::nullopt;
    }
    std::wstring s(len + 1, L'\0');
    DWORD_PTR got = 0;
    if (!SendMessageTimeoutW(hwnd, WM_GETTEXT, len + 1, reinterpret_cast<LPARAM>(s.data()), SMTO_ABORTIFHUNG, 1000,
                             &got)) {
        return std::nullopt;
    }
    s.resize(std::min<size_t>(got, len));
    return s;
}

UINT GetWindowDpi(HWND hwnd) {
    using GetDpiForWindow_t = UINT(WINAPI*)(HWND);
    static auto pGetDpiForWindow = reinterpret_cast<GetDpiForWindow_t>(
        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow")));
    if (pGetDpiForWindow) {
        UINT dpi = pGetDpiForWindow(hwnd);
        if (dpi) {
            return dpi;
        }
    }
    HDC dc = GetDC(nullptr);
    UINT dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    return dpi ? dpi : 96;
}

void GetVisibleRect(HWND hwnd, RECT* rc) {
    if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, rc, sizeof(*rc)))) {
        GetWindowRect(hwnd, rc);
    }
}

HINSTANCE ModuleInstance() {
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ModuleInstance), &module);
    return module;
}

// Searches all descendants of |parent|.
struct FindCtx {
    bool (*pred)(HWND, const void*);
    const void* data;
    HWND found;
};

BOOL CALLBACK FindChildProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<FindCtx*>(lParam);
    if (ctx->pred(hwnd, ctx->data)) {
        ctx->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

HWND FindDescendant(HWND parent, bool (*pred)(HWND, const void*), const void* data) {
    FindCtx ctx{pred, data, nullptr};
    EnumChildWindows(parent, FindChildProc, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

bool PredClassIs(HWND hwnd, const void* data) {
    return GetClassStr(hwnd) == static_cast<PCWSTR>(data);
}

bool PredIdIs(HWND hwnd, const void* data) {
    return GetDlgCtrlID(hwnd) == static_cast<int>(reinterpret_cast<INT_PTR>(data));
}

// Edits inside these containers belong to the address bar or search box.
bool IsInsideExcludedContainer(HWND hwnd, HWND root) {
    for (HWND p = GetParent(hwnd); p && p != root; p = GetParent(p)) {
        std::wstring cls = GetClassStr(p);
        if (cls == L"ReBarWindow32" || cls == L"Address Band Root" || cls == L"Breadcrumb Parent" ||
            cls == L"UniversalSearchBand" || cls == L"SearchEditBoxWrapperClass") {
            return true;
        }
    }
    return false;
}

bool PredFileNameEdit(HWND hwnd, const void* data) {
    HWND root = static_cast<HWND>(const_cast<void*>(data));
    return GetClassStr(hwnd) == L"Edit" && IsWindowVisible(hwnd) && !IsInsideExcludedContainer(hwnd, root);
}

HWND FindFileNameEdit(HWND dlg) {
    if (HWND combo = FindDescendant(dlg, PredIdIs, reinterpret_cast<const void*>(INT_PTR{kFileNameComboId}))) {
        if (GetClassStr(combo) == L"Edit") {
            return combo;
        }
        if (HWND edit = FindDescendant(combo, PredClassIs, L"Edit")) {
            return edit;
        }
    }
    if (HWND edit = FindDescendant(dlg, PredIdIs, reinterpret_cast<const void*>(INT_PTR{kFileNameEditId}))) {
        if (GetClassStr(edit) == L"Edit") {
            return edit;
        }
    }
    return FindDescendant(dlg, PredFileNameEdit, dlg);
}

bool IsFileDialog(HWND hwnd) {
    if (!hwnd || !IsWindowVisible(hwnd) || GetClassStr(hwnd) != L"#32770") {
        return false;
    }
    return FindDescendant(hwnd, PredClassIs, L"SHELLDLL_DefView") && FindFileNameEdit(hwnd);
}

// ---------------------------------------------------------------------------
// Settings and recent folders storage
// ---------------------------------------------------------------------------
bool IsSystemDarkMode() {
    DWORD value = 1;
    DWORD size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS) {
        return value == 0;
    }
    return false;
}

void LoadSettings() {
    Settings s;
    s.showPanel = Wh_GetIntSetting(L"showPanel") != 0;
    s.autoNavigate = Wh_GetIntSetting(L"autoNavigate") != 0;
    s.hotkeys = Wh_GetIntSetting(L"hotkeys") != 0;
    s.showRecent = Wh_GetIntSetting(L"showRecent") != 0;
    s.recentCount = std::clamp(Wh_GetIntSetting(L"recentCount"), 0, 20);
    s.panelWidth = std::clamp(Wh_GetIntSetting(L"panelWidth"), 200, 800);

    PCWSTR theme = Wh_GetStringSetting(L"theme");
    if (wcscmp(theme, L"light") == 0) {
        s.theme = Theme::Light;
    } else if (wcscmp(theme, L"dark") == 0) {
        s.theme = Theme::Dark;
    }
    Wh_FreeStringSetting(theme);

    PCWSTR lang = Wh_GetStringSetting(L"language");
    if (wcscmp(lang, L"ar") == 0) {
        s.arabic = true;
    } else if (wcscmp(lang, L"en") == 0) {
        s.arabic = false;
    } else {
        s.arabic = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ARABIC;
    }
    Wh_FreeStringSetting(lang);

    g_settings = s;
    g_hotkeysEnabled = s.hotkeys;
}

std::vector<std::wstring> LoadRecent() {
    std::vector<std::wstring> list;
    std::vector<wchar_t> buf(32768);
    size_t n = Wh_GetStringValue(L"recentFolders", buf.data(), buf.size());
    std::wstring all(buf.data(), std::min(n, buf.size()));
    size_t start = 0;
    while (start < all.size()) {
        size_t end = all.find(L'\n', start);
        if (end == std::wstring::npos) {
            end = all.size();
        }
        if (end > start) {
            list.push_back(all.substr(start, end - start));
        }
        start = end + 1;
    }
    return list;
}

// |folders| is ordered most recent first.
void RememberFolders(const std::vector<std::wstring>& folders) {
    if (folders.empty()) {
        return;
    }
    std::vector<std::wstring> list = LoadRecent();
    std::vector<std::wstring> before = list;
    for (auto it = folders.rbegin(); it != folders.rend(); ++it) {
        list.erase(std::remove_if(list.begin(), list.end(), [&](const std::wstring& p) { return SamePath(p, *it); }),
                   list.end());
        list.insert(list.begin(), *it);
    }
    if (list.size() > kMaxStoredRecent) {
        list.resize(kMaxStoredRecent);
    }
    if (list != before) {
        std::wstring joined;
        for (const auto& p : list) {
            joined += p;
            joined += L'\n';
        }
        Wh_SetStringValue(L"recentFolders", joined.c_str());
    }
}

// ---------------------------------------------------------------------------
// Reading the folders open in File Explorer
// ---------------------------------------------------------------------------
std::wstring GetBrowserFolderPath(IShellBrowser* browser) {
    ComPtr<IShellView> view;
    if (FAILED(browser->QueryActiveShellView(view.Put())) || !view) {
        return {};
    }
    ComPtr<IFolderView> folderView;
    if (FAILED(view->QueryInterface(kIID_IFolderView, folderView.PutVoid()))) {
        return {};
    }
    ComPtr<IPersistFolder2> persistFolder;
    if (FAILED(folderView->GetFolder(kIID_IPersistFolder2, persistFolder.PutVoid()))) {
        return {};
    }
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (FAILED(persistFolder->GetCurFolder(&pidl)) || !pidl) {
        return {};
    }
    std::wstring result;
    PWSTR name = nullptr;
    // Fails for virtual folders such as This PC or Recycle Bin, which we skip.
    if (SUCCEEDED(SHGetNameFromIDList(pidl, SIGDN_FILESYSPATH, &name)) && name) {
        result = name;
        CoTaskMemFree(name);
    }
    CoTaskMemFree(pidl);
    return result;
}

BOOL CALLBACK CollectExplorerWindowsProc(HWND hwnd, LPARAM lParam) {
    if (GetClassStr(hwnd) == L"CabinetWClass") {
        reinterpret_cast<std::vector<HWND>*>(lParam)->push_back(hwnd);
    }
    return TRUE;
}

// Most recently used window first; within a window, the visible tab first.
std::vector<std::wstring> GetOpenExplorerFolders() {
    std::vector<std::wstring> result;

    ComPtr<IShellWindows> shellWindows;
    if (FAILED(CoCreateInstance(kCLSID_ShellWindows, nullptr, CLSCTX_ALL, kIID_IShellWindows,
                                shellWindows.PutVoid()))) {
        return result;
    }

    struct Entry {
        HWND hwnd;
        std::wstring path;
        bool activeTab;
    };
    std::vector<Entry> entries;

    long count = 0;
    shellWindows->get_Count(&count);
    for (long i = 0; i < count; i++) {
        VARIANT index;
        VariantInit(&index);
        index.vt = VT_I4;
        index.lVal = i;

        ComPtr<IDispatch> dispatch;
        if (FAILED(shellWindows->Item(index, dispatch.Put())) || !dispatch) {
            continue;
        }
        ComPtr<IWebBrowserApp> app;
        SHANDLE_PTR handle = 0;
        if (FAILED(dispatch->QueryInterface(kIID_IWebBrowserApp, app.PutVoid())) || FAILED(app->get_HWND(&handle))) {
            continue;
        }
        ComPtr<IServiceProvider> provider;
        ComPtr<IShellBrowser> browser;
        if (FAILED(dispatch->QueryInterface(kIID_IServiceProvider, provider.PutVoid())) ||
            FAILED(provider->QueryService(kSID_STopLevelBrowser, kIID_IShellBrowser, browser.PutVoid()))) {
            continue;
        }
        std::wstring path = GetBrowserFolderPath(browser.Get());
        if (path.empty()) {
            continue;
        }
        HWND top = reinterpret_cast<HWND>(handle);
        HWND activeTab = FindWindowExW(top, nullptr, L"ShellTabWindowClass", nullptr);
        HWND thisTab = nullptr;
        browser->GetWindow(&thisTab);
        entries.push_back({top, path, !activeTab || thisTab == activeTab});
    }

    auto add = [&](const std::wstring& p) {
        for (const auto& existing : result) {
            if (SamePath(existing, p)) {
                return;
            }
        }
        result.push_back(p);
    };

    std::vector<HWND> zOrder;
    EnumWindows(CollectExplorerWindowsProc, reinterpret_cast<LPARAM>(&zOrder));
    for (HWND hwnd : zOrder) {
        for (const auto& e : entries) {
            if (e.hwnd == hwnd && e.activeTab) {
                add(e.path);
            }
        }
        for (const auto& e : entries) {
            if (e.hwnd == hwnd && !e.activeTab) {
                add(e.path);
            }
        }
    }
    for (const auto& e : entries) {
        add(e.path);
    }
    return result;
}

// ---------------------------------------------------------------------------
// Navigating the dialog. The actual work runs on the dialog's own thread,
// through a short-lived WH_CALLWNDPROC hook.
// ---------------------------------------------------------------------------
constexpr UINT kGetIShellBrowser = WM_USER + 7;  // CWM_GETISHELLBROWSER

void NavigateOnDialogThread(NavRequest* req) {
    // Navigate through the dialog's own IShellBrowser. This never touches the
    // file name box and never presses OK, so it cannot save or open a file.
    // (Typing "path\" into the file name box and sending IDOK was used before,
    // but some dialogs, such as Notepad's, then saved under the old name.)
    auto* browser = reinterpret_cast<IShellBrowser*>(SendMessageW(req->dlg, kGetIShellBrowser, 0, 0));
    if (!browser) {
        Wh_Log(L"Dialog did not return an IShellBrowser; not navigating");
        return;
    }
    PIDLIST_ABSOLUTE pidl = nullptr;
    HRESULT hr = SHParseDisplayName(req->path.c_str(), nullptr, &pidl, 0, nullptr);
    if (FAILED(hr) || !pidl) {
        Wh_Log(L"SHParseDisplayName failed: 0x%08X", static_cast<unsigned>(hr));
        return;
    }
    hr = browser->BrowseObject(pidl, SBSP_SAMEBROWSER | SBSP_ABSOLUTE);
    CoTaskMemFree(pidl);
    if (FAILED(hr)) {
        Wh_Log(L"BrowseObject failed: 0x%08X", static_cast<unsigned>(hr));
        return;
    }
    req->done = true;  // req->edit stays null: there is no file name to restore
}

LRESULT CALLBACK NavCallWndProc(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HC_ACTION) {
        auto* cwp = reinterpret_cast<CWPSTRUCT*>(lParam);
        if (cwp->message == g_navMsg && cwp->wParam == kNavMagic && cwp->lParam) {
            NavigateOnDialogThread(reinterpret_cast<NavRequest*>(cwp->lParam));
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

bool NavigateDialog(HWND dlg, const std::wstring& path) {
    if (!dlg || !IsWindow(dlg) || path.empty()) {
        return false;
    }
    if (!DirExistsQuick(path)) {
        MessageBeep(MB_ICONWARNING);
        return false;
    }
    DWORD tid = GetWindowThreadProcessId(dlg, nullptr);
    HHOOK hook = SetWindowsHookExW(WH_CALLWNDPROC, NavCallWndProc, nullptr, tid);
    if (!hook) {
        Wh_Log(L"SetWindowsHookEx failed: %u", GetLastError());
        return false;
    }
    auto* req = new NavRequest{dlg, path};
    DWORD_PTR result = 0;
    LRESULT sent = SendMessageTimeoutW(dlg, g_navMsg, kNavMagic, reinterpret_cast<LPARAM>(req),
                                       SMTO_NORMAL | SMTO_ABORTIFHUNG, 5000, &result);
    UnhookWindowsHookEx(hook);
    if (!sent) {
        // The dialog thread might still be using the request; leak it on purpose.
        Wh_Log(L"Navigation timed out");
        return false;
    }
    bool done = req->done;
    if (done) {
        // Put the typed file name back once the dialog has navigated.
        g_restore = {req->edit, req->oldText, req->target};
        if (g_panel) {
            SetTimer(g_panel, TIMER_RESTORE, 400, nullptr);
        }
        RememberFolders({path});
    }
    delete req;
    return done;
}

void RestoreFileName() {
    PendingRestore r = g_restore;
    g_restore = {};
    if (!r.edit || !IsWindow(r.edit)) {
        return;
    }
    std::optional<std::wstring> current = GetTextTimeout(r.edit);
    // Leave it alone if the dialog (or the user) has already put something else there.
    if (!current || (!current->empty() && *current != r.target)) {
        return;
    }
    DWORD_PTR result;
    SendMessageTimeoutW(r.edit, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(r.oldText.c_str()), SMTO_ABORTIFHUNG, 1000,
                        &result);
    SendMessageTimeoutW(r.edit, EM_SETSEL, r.oldText.size(), r.oldText.size(), SMTO_ABORTIFHUNG, 1000, &result);
}

// ---------------------------------------------------------------------------
// Keyboard shortcuts (hook on the dialog's thread)
// ---------------------------------------------------------------------------
void SendMaskKey() {
    // Stops Windows from treating the Alt release as a lone Alt press (menu mode).
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = 0xE8;  // unassigned virtual key
    inputs[1] = inputs[0];
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, inputs, sizeof(INPUT));
}

LRESULT CALLBACK KeyboardProc(int code, WPARAM wParam, LPARAM lParam) {
    bool keyDown = !(lParam & 0x80000000);
    if (code == HC_ACTION && keyDown && g_hotkeysEnabled) {
        HWND dlg = g_curDlg.load();
        HWND focus = GetFocus();
        if (dlg && focus && GetAncestor(focus, GA_ROOT) == dlg) {
            bool ctrl = GetKeyState(VK_CONTROL) < 0;
            bool alt = GetKeyState(VK_MENU) < 0;
            bool shift = GetKeyState(VK_SHIFT) < 0;
            int index = -1;
            if (ctrl && !alt && !shift && wParam == 'G') {
                index = 0;
            } else if (alt && !ctrl && !shift && wParam >= '1' && wParam <= '9') {
                index = static_cast<int>(wParam - '1');
            }
            if (index >= 0) {
                bool repeat = (lParam & 0x40000000) != 0;
                if (!repeat) {
                    if (alt) {
                        SendMaskKey();
                    }
                    PostThreadMessageW(g_threadId, WM_APP_HOTKEY, index, reinterpret_cast<LPARAM>(dlg));
                }
                return 1;
            }
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

void RemoveKeyboardHook() {
    if (g_kbHook) {
        UnhookWindowsHookEx(g_kbHook);
        g_kbHook = nullptr;
        g_kbThread = 0;
    }
}

void EnsureKeyboardHook(HWND dlg) {
    DWORD tid = GetWindowThreadProcessId(dlg, nullptr);
    if (g_kbHook && g_kbThread == tid) {
        return;
    }
    RemoveKeyboardHook();
    g_kbHook = SetWindowsHookExW(WH_KEYBOARD, KeyboardProc, nullptr, tid);
    g_kbThread = g_kbHook ? tid : 0;
}

// ---------------------------------------------------------------------------
// Panel contents
// ---------------------------------------------------------------------------
const FolderInfo& GetFolderInfo(const std::wstring& path) {
    std::wstring key = ToLower(path);
    auto it = g_folderCache.find(key);
    if (it != g_folderCache.end()) {
        return it->second;
    }
    FolderInfo info;
    SHFILEINFOW sfi = {};
    UINT flags = SHGFI_ICON | SHGFI_LARGEICON | SHGFI_DISPLAYNAME;
    if (IsUncPath(path)) {
        flags |= SHGFI_USEFILEATTRIBUTES;  // don't touch the network
    }
    if (SHGetFileInfoW(path.c_str(), FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi), flags)) {
        info.icon = sfi.hIcon;
        info.name = sfi.szDisplayName;
    }
    if (info.name.empty()) {
        std::wstring trimmed = path;
        while (trimmed.size() > 3 && trimmed.back() == L'\\') {
            trimmed.pop_back();
        }
        size_t slash = trimmed.find_last_of(L'\\');
        info.name = (slash != std::wstring::npos && slash + 1 < trimmed.size()) ? trimmed.substr(slash + 1) : trimmed;
    }
    return g_folderCache.emplace(key, info).first->second;
}

void ClearFolderCache() {
    for (auto& [key, info] : g_folderCache) {
        if (info.icon) {
            DestroyIcon(info.icon);
        }
    }
    g_folderCache.clear();
}

void LayoutItems() {
    int y = 0;
    for (auto& item : g_items) {
        item.top = y;
        switch (item.kind) {
            case ItemKind::Section:
                item.height = Sc(30);
                break;
            case ItemKind::Folder:
                item.height = Sc(46);
                break;
            case ItemKind::Message:
                item.height = Sc(44);
                break;
        }
        y += item.height;
    }
    g_contentHeight = y;
}

int TitleHeight() {
    return Sc(38);
}

void ClampScroll() {
    RECT rc;
    GetClientRect(g_panel, &rc);
    int viewport = rc.bottom - TitleHeight() - Sc(8);
    int maxScroll = std::max(0, g_contentHeight - viewport);
    g_scroll = std::clamp(g_scroll, 0, maxScroll);
}

void RefreshItems(bool force) {
    std::vector<std::wstring> open = GetOpenExplorerFolders();
    RememberFolders(open);

    std::vector<std::wstring> recent;
    if (g_settings.showRecent && g_settings.recentCount > 0) {
        for (const auto& p : LoadRecent()) {
            if (static_cast<int>(recent.size()) >= g_settings.recentCount) {
                break;
            }
            bool isOpen = std::any_of(open.begin(), open.end(), [&](const std::wstring& o) { return SamePath(o, p); });
            if (!isOpen && DirExistsQuick(p)) {
                recent.push_back(p);
            }
        }
    }

    std::wstring signature;
    for (const auto& p : open) {
        signature += p + L"\n";
    }
    signature += L"\x01";
    for (const auto& p : recent) {
        signature += p + L"\n";
    }
    if (!force && signature == g_signature) {
        return;
    }
    g_signature = signature;

    if (g_folderCache.size() > 200) {
        ClearFolderCache();
    }

    g_items.clear();
    int number = 0;
    auto addFolder = [&](const std::wstring& p) {
        const FolderInfo& info = GetFolderInfo(p);
        Item item{ItemKind::Folder, info.name, p, info.icon};
        item.number = ++number;
        g_items.push_back(item);
    };

    g_items.push_back({ItemKind::Section, Str().openSection});
    if (open.empty()) {
        g_items.push_back({ItemKind::Message, Str().noExplorer});
    }
    for (const auto& p : open) {
        addFolder(p);
    }
    if (!recent.empty()) {
        g_items.push_back({ItemKind::Section, Str().recentSection});
        for (const auto& p : recent) {
            addFolder(p);
        }
    }

    LayoutItems();
    if (g_panel) {
        ClampScroll();
        g_hover = -1;
        InvalidateRect(g_panel, nullptr, FALSE);
    }
}

const Item* NumberedFolder(int index) {
    for (const auto& item : g_items) {
        if (item.kind == ItemKind::Folder && item.number == index + 1) {
            return &item;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Panel drawing
// ---------------------------------------------------------------------------
void UpdateColors() {
    bool dark = g_settings.theme == Theme::Dark || (g_settings.theme == Theme::Auto && IsSystemDarkMode());
    if (dark) {
        g_colors = {RGB(32, 32, 32),   RGB(70, 70, 70),    RGB(240, 240, 240), RGB(165, 165, 165),
                    RGB(55, 58, 62),   RGB(96, 205, 255),  RGB(150, 150, 150), RGB(52, 52, 52)};
    } else {
        g_colors = {RGB(250, 250, 250), RGB(205, 205, 205), RGB(26, 26, 26),   RGB(105, 105, 105),
                    RGB(225, 238, 250), RGB(0, 103, 192),   RGB(105, 105, 105), RGB(232, 232, 232)};
    }
}

HFONT MakeFont(int tenthsOfPoint, int weight) {
    return CreateFontW(-MulDiv(tenthsOfPoint, static_cast<int>(g_dpi), 720), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                       L"Segoe UI");
}

void DeleteFonts() {
    for (HFONT* f : {&g_fontTitle, &g_fontName, &g_fontPath, &g_fontSection, &g_fontBadge}) {
        if (*f) {
            DeleteObject(*f);
            *f = nullptr;
        }
    }
    g_fontDpi = 0;
}

void EnsureFonts() {
    if (g_fontDpi == g_dpi && g_fontName) {
        return;
    }
    DeleteFonts();
    g_fontTitle = MakeFont(105, FW_SEMIBOLD);
    g_fontName = MakeFont(95, FW_NORMAL);
    g_fontPath = MakeFont(80, FW_NORMAL);
    g_fontSection = MakeFont(80, FW_SEMIBOLD);
    g_fontBadge = MakeFont(80, FW_SEMIBOLD);
    g_fontDpi = g_dpi;
}

RECT Mirror(RECT r, int width) {
    if (!g_settings.arabic) {
        return r;
    }
    return {width - r.right, r.top, width - r.left, r.bottom};
}

// True when the first strongly directional character is right-to-left
// (Arabic, Hebrew, ...). Such names are drawn as RTL paragraphs so that,
// for example, "<arabic> 5" reads in the right order in an English panel.
bool StartsWithRtl(const std::wstring& text) {
    if (text.empty()) {
        return false;
    }
    std::vector<WORD> types(text.size());
    if (!GetStringTypeW(CT_CTYPE2, text.c_str(), static_cast<int>(text.size()), types.data())) {
        return false;
    }
    for (WORD t : types) {
        if (t == C2_RIGHTTOLEFT) {
            return true;
        }
        if (t == C2_LEFTTORIGHT) {
            return false;
        }
    }
    return false;
}

void FillSolid(HDC dc, const RECT& r, COLORREF color) {
    SetBkColor(dc, color);
    ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &r, nullptr, 0, nullptr);
}

void FillRound(HDC dc, const RECT& r, COLORREF color, int radius) {
    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    RoundRect(dc, r.left, r.top, r.right + 1, r.bottom + 1, radius, radius);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(brush);
}

void FrameRound(HDC dc, const RECT& r, COLORREF color, int radius) {
    HPEN pen = CreatePen(PS_SOLID, std::max(1, Sc(1)), color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void PaintPanel(HDC target) {
    RECT rc;
    GetClientRect(g_panel, &rc);
    const int W = rc.right;
    const int H = rc.bottom;
    if (W <= 0 || H <= 0) {
        return;
    }
    EnsureFonts();
    const bool rtl = g_settings.arabic;
    const UINT align = rtl ? (DT_RIGHT | DT_RTLREADING) : DT_LEFT;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, W, H);
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    HGDIOBJ oldFont = SelectObject(dc, g_fontName);
    SetBkMode(dc, TRANSPARENT);

    FillSolid(dc, rc, g_colors.bg);

    const int pad = Sc(10);
    const int titleH = TitleHeight();

    // Title
    RECT titleRc = {pad + Sc(4), 0, W - pad - Sc(4), titleH};
    SelectObject(dc, g_fontTitle);
    SetTextColor(dc, g_colors.text);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, Str().title, -1, &titleRc, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX | align);
    FillSolid(dc, {0, titleH - 1, W, titleH}, g_colors.separator);
    SetBkMode(dc, TRANSPARENT);

    // Items
    HRGN clip = CreateRectRgn(0, titleH, W, H);
    SelectClipRgn(dc, clip);
    const int base = titleH + Sc(4) - g_scroll;
    for (size_t i = 0; i < g_items.size(); i++) {
        const Item& item = g_items[i];
        const int y = base + item.top;
        if (y + item.height < titleH || y > H) {
            continue;
        }
        switch (item.kind) {
            case ItemKind::Section: {
                RECT r = {pad + Sc(4), y + Sc(10), W - pad - Sc(4), y + item.height};
                SelectObject(dc, g_fontSection);
                SetTextColor(dc, g_colors.section);
                DrawTextW(dc, item.text.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX | align);
                break;
            }
            case ItemKind::Message: {
                RECT r = {pad + Sc(4), y + Sc(6), W - pad - Sc(4), y + item.height};
                SelectObject(dc, g_fontPath);
                SetTextColor(dc, g_colors.sub);
                DrawTextW(dc, item.text.c_str(), -1, &r, DT_WORDBREAK | DT_NOPREFIX | align);
                break;
            }
            case ItemKind::Folder: {
                RECT row = {pad / 2, y + Sc(2), W - pad / 2, y + item.height - Sc(2)};
                if (static_cast<int>(i) == g_hover) {
                    FillRound(dc, row, g_colors.hover, Sc(8));
                }

                const int iconSize = Sc(24);
                const int x0 = pad + Sc(4);
                RECT iconRc = Mirror({x0, y + (item.height - iconSize) / 2, x0 + iconSize, 0}, W);
                if (item.icon) {
                    DrawIconEx(dc, iconRc.left, iconRc.top, item.icon, iconSize, iconSize, 0, nullptr, DI_NORMAL);
                }

                int textLeft = x0 + iconSize + Sc(10);
                int textRight = W - pad - Sc(6);

                if (g_settings.hotkeys && item.number >= 1 && item.number <= 9) {
                    const int badge = Sc(18);
                    RECT b = {textRight - badge, y + (item.height - badge) / 2, textRight,
                              y + (item.height - badge) / 2 + badge};
                    textRight = b.left - Sc(8);
                    b = Mirror(b, W);
                    FrameRound(dc, b, g_colors.accent, Sc(6));
                    wchar_t num[4];
                    wsprintfW(num, L"%d", item.number);
                    SelectObject(dc, g_fontBadge);
                    SetTextColor(dc, g_colors.accent);
                    DrawTextW(dc, num, -1, &b, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
                }

                RECT nameRc = Mirror({textLeft, y + Sc(4), textRight, y + item.height / 2 + Sc(1)}, W);
                SelectObject(dc, g_fontName);
                SetTextColor(dc, g_colors.text);
                const UINT nameAlign =
                    (rtl || StartsWithRtl(item.text)) ? (DT_RIGHT | DT_RTLREADING) : DT_LEFT;
                DrawTextW(dc, item.text.c_str(), -1, &nameRc,
                          DT_SINGLELINE | DT_BOTTOM | DT_END_ELLIPSIS | DT_NOPREFIX | nameAlign);

                RECT pathRc = Mirror({textLeft, y + item.height / 2 + Sc(2), textRight, y + item.height - Sc(4)}, W);
                SelectObject(dc, g_fontPath);
                SetTextColor(dc, g_colors.sub);
                // Paths are left-to-right text even in an Arabic interface.
                DrawTextW(dc, item.path.c_str(), -1, &pathRc,
                          DT_SINGLELINE | DT_TOP | DT_PATH_ELLIPSIS | DT_NOPREFIX | (rtl ? DT_RIGHT : DT_LEFT));
                break;
            }
        }
    }
    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);

    // Scroll indicator
    int viewport = H - titleH - Sc(8);
    if (g_contentHeight > viewport && viewport > 0) {
        int trackH = H - titleH - Sc(8);
        int thumbH = std::max(Sc(24), trackH * viewport / g_contentHeight);
        int maxScroll = g_contentHeight - viewport;
        int thumbY = titleH + Sc(4) + (trackH - thumbH) * g_scroll / std::max(1, maxScroll);
        RECT thumb = Mirror({W - Sc(5), thumbY, W - Sc(2), thumbY + thumbH}, W);
        FillRound(dc, thumb, g_colors.border, Sc(3));
    }

    // Border
    HBRUSH borderBrush = CreateSolidBrush(g_colors.border);
    FrameRect(dc, &rc, borderBrush);
    DeleteObject(borderBrush);

    BitBlt(target, 0, 0, W, H, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

int HitTest(int y) {
    const int titleH = TitleHeight();
    if (y < titleH) {
        return -1;
    }
    const int base = titleH + Sc(4) - g_scroll;
    for (size_t i = 0; i < g_items.size(); i++) {
        const Item& item = g_items[i];
        if (item.kind == ItemKind::Folder && y >= base + item.top && y < base + item.top + item.height) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Panel window
// ---------------------------------------------------------------------------
void HidePanel() {
    if (g_panelVisible) {
        ShowWindow(g_panel, SW_HIDE);
        KillTimer(g_panel, TIMER_REFRESH);
        g_panelVisible = false;
        g_hover = -1;
    }
}

void PlacePanel(bool force) {
    HWND dlg = g_curDlg;
    if (!dlg || !IsWindow(dlg)) {
        return;
    }
    RECT d;
    GetVisibleRect(dlg, &d);
    if (g_panelVisible && !force && EqualRect(&d, &g_lastDlgRect)) {
        return;
    }
    g_lastDlgRect = d;

    UINT dpi = GetWindowDpi(dlg);
    if (dpi != g_dpi) {
        g_dpi = dpi;
        LayoutItems();
    }

    MONITORINFO mi = {sizeof(mi)};
    GetMonitorInfoW(MonitorFromRect(&d, MONITOR_DEFAULTTONEAREST), &mi);
    const RECT& work = mi.rcWork;

    const int pw = Sc(g_settings.panelWidth);
    const int gap = Sc(6);
    int ph = std::max(static_cast<int>(d.bottom - d.top), Sc(260));
    int x;
    int y = d.top;
    if (d.right + gap + pw <= work.right) {
        x = d.right + gap;
    } else if (d.left - gap - pw >= work.left) {
        x = d.left - gap - pw;
    } else {
        // No room beside the dialog (maximized, or as wide as the screen).
        // Overlay the right side of the file list only, so the address bar,
        // search box, file name box and Save/Cancel buttons stay usable.
        HWND view = FindDescendant(dlg, PredClassIs, L"SHELLDLL_DefView");
        RECT v;
        if (!view || !GetWindowRect(view, &v)) {
            HidePanel();
            return;
        }
        const int scrollBar = Sc(18);
        const int right = std::min(static_cast<int>(v.right), static_cast<int>(work.right)) - scrollBar;
        const int top = std::max(static_cast<int>(v.top), static_cast<int>(work.top)) + Sc(4);
        const int bottom = std::min(static_cast<int>(v.bottom), static_cast<int>(work.bottom)) - Sc(4);
        if (bottom - top < Sc(160) || right - pw < v.left) {
            HidePanel();  // too small to be useful; the hotkeys still work
            return;
        }
        x = right - pw;
        y = top;
        ph = bottom - top;
    }
    if (y + ph > work.bottom) {
        y = std::max(static_cast<int>(work.top), static_cast<int>(work.bottom) - ph);
    }

    bool show = !g_panelVisible;
    if (show) {
        UpdateColors();
    }
    SetWindowPos(g_panel, HWND_TOPMOST, x, y, pw, ph, SWP_NOACTIVATE | (show ? SWP_SHOWWINDOW : 0));
    ClampScroll();
    InvalidateRect(g_panel, nullptr, FALSE);
    if (show) {
        g_panelVisible = true;
        SetTimer(g_panel, TIMER_REFRESH, 2000, nullptr);
    }
}

void Watch() {
    HWND fg = GetForegroundWindow();
    HWND cur = g_curDlg;
    bool fgOurs = fg && fg != g_panel && IsOwnProcessWindow(fg);
    bool fgIsDialog = fgOurs && (fg == cur ? IsWindow(fg) != FALSE : IsFileDialog(fg));

    if (!fgIsDialog) {
        HidePanel();
        if (cur && !IsWindow(cur)) {
            cur = nullptr;
            g_curDlg = nullptr;
            RemoveKeyboardHook();
        }
        if (!cur && !(fgOurs && GetClassStr(fg) == L"#32770")) {
            KillTimer(g_panel, TIMER_WATCH);  // nothing to watch until the next dialog
        }
        return;
    }

    if (fg != cur) {
        // A new Open/Save dialog.
        g_curDlg = fg;
        g_scroll = 0;
        EnsureKeyboardHook(fg);
        RefreshItems(true);
        if (g_settings.autoNavigate) {
            SetTimer(g_panel, TIMER_AUTONAV, 300, nullptr);
        }
    }

    if (!g_settings.showPanel || g_dialogMoving) {
        HidePanel();
        return;
    }
    if (!g_panelVisible) {
        RefreshItems(false);
    }
    PlacePanel(false);
}

void OnHotkey(int index, HWND dlg) {
    if (!dlg || dlg != g_curDlg.load()) {
        return;
    }
    RefreshItems(false);
    if (const Item* item = NumberedFolder(index)) {
        std::wstring path = item->path;
        NavigateDialog(dlg, path);
    } else {
        MessageBeep(MB_OK);
    }
}

LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            PaintPanel(dc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursorW(nullptr, g_hover >= 0 ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;

        case WM_MOUSEMOVE: {
            if (!g_trackingMouse) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                g_trackingMouse = TrackMouseEvent(&tme) != FALSE;
            }
            int hit = HitTest(GET_Y_LPARAM(lParam));
            if (hit != g_hover) {
                g_hover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            g_trackingMouse = false;
            g_pressed = -1;
            if (g_hover != -1) {
                g_hover = -1;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_LBUTTONDOWN:
            g_pressed = HitTest(GET_Y_LPARAM(lParam));
            return 0;

        case WM_LBUTTONUP: {
            int hit = HitTest(GET_Y_LPARAM(lParam));
            if (hit >= 0 && hit == g_pressed) {
                std::wstring path = g_items[hit].path;
                NavigateDialog(g_curDlg, path);
            }
            g_pressed = -1;
            return 0;
        }

        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            g_scroll -= delta * Sc(46) / WHEEL_DELTA;
            ClampScroll();
            POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd, &pt);
            g_hover = HitTest(pt.y);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_TIMER:
            switch (wParam) {
                case TIMER_WATCH:
                    Watch();
                    break;
                case TIMER_REFRESH:
                    if (g_panelVisible) {
                        RefreshItems(false);
                    }
                    break;
                case TIMER_AUTONAV: {
                    KillTimer(hwnd, TIMER_AUTONAV);
                    HWND dlg = g_curDlg;
                    if (dlg && GetForegroundWindow() == dlg) {
                        std::vector<std::wstring> open = GetOpenExplorerFolders();
                        if (!open.empty()) {
                            NavigateDialog(dlg, open.front());
                        }
                    }
                    break;
                }
                case TIMER_RESTORE:
                    KillTimer(hwnd, TIMER_RESTORE);
                    RestoreFileName();
                    break;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool EnsurePanel() {
    if (g_panel) {
        return true;
    }
    HINSTANCE instance = ModuleInstance();
    if (!g_classRegistered) {
        WNDCLASSEXW wc = {sizeof(wc)};
        wc.lpfnWndProc = PanelWndProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kPanelClass;
        if (!RegisterClassExW(&wc)) {
            Wh_Log(L"RegisterClassEx failed: %u", GetLastError());
            return false;
        }
        g_classRegistered = true;
    }
    g_panel = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, kPanelClass, L"Explorer folders",
                              WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, instance, nullptr);
    if (!g_panel) {
        Wh_Log(L"CreateWindowEx failed: %u", GetLastError());
        return false;
    }
    DWORD corners = 2;  // DWMWCP_ROUND (Windows 11)
    DwmSetWindowAttribute(g_panel, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &corners, sizeof(corners));
    UpdateColors();
    return true;
}

void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject, LONG, DWORD, DWORD) {
    if (!hwnd || idObject != OBJID_WINDOW) {
        return;
    }
    switch (event) {
        case EVENT_SYSTEM_MOVESIZESTART:
            if (hwnd == g_curDlg.load()) {
                g_dialogMoving = true;
                HidePanel();
            }
            break;
        case EVENT_SYSTEM_MOVESIZEEND:
            if (g_dialogMoving) {
                g_dialogMoving = false;
                if (g_panel) {
                    Watch();
                }
            }
            break;
        case EVENT_SYSTEM_FOREGROUND:
        case EVENT_SYSTEM_DIALOGSTART:
            if (GetClassStr(hwnd) == L"#32770" && EnsurePanel()) {
                SetTimer(g_panel, TIMER_WATCH, 150, nullptr);
                Watch();
            }
            break;
    }
}

// ---------------------------------------------------------------------------
// Worker thread
// ---------------------------------------------------------------------------
void OnSettingsChanged() {
    LoadSettings();
    g_signature.clear();
    if (!g_panel) {
        return;
    }
    UpdateColors();
    if (!g_settings.showPanel) {
        HidePanel();
    } else if (g_panelVisible) {
        RefreshItems(true);
        PlacePanel(true);
    }
}

DWORD WINAPI WorkerThread(LPVOID) {
    MSG msg;
    PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // create the message queue
    SetEvent(g_readyEvent);

    HRESULT hrCom = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    g_navMsg = RegisterWindowMessageW(L"WhFileDialogExplorerFolders.Navigate");
    LoadSettings();

    g_winEventHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_DIALOGSTART, nullptr, WinEventProc,
                                     GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNTHREAD);

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!msg.hwnd) {
            if (msg.message == WM_APP_HOTKEY) {
                OnHotkey(static_cast<int>(msg.wParam), reinterpret_cast<HWND>(msg.lParam));
                continue;
            }
            if (msg.message == WM_APP_SETTINGS) {
                OnSettingsChanged();
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_winEventHook) {
        UnhookWinEvent(g_winEventHook);
        g_winEventHook = nullptr;
    }
    RemoveKeyboardHook();
    if (g_panel) {
        DestroyWindow(g_panel);
        g_panel = nullptr;
    }
    if (g_classRegistered) {
        UnregisterClassW(kPanelClass, ModuleInstance());
        g_classRegistered = false;
    }
    g_items.clear();
    ClearFolderCache();
    DeleteFonts();
    if (SUCCEEDED(hrCom)) {
        CoUninitialize();
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Windhawk entry points
// ---------------------------------------------------------------------------
BOOL Wh_ModInit() {
    Wh_Log(L"Init");
    g_readyEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_readyEvent) {
        return FALSE;
    }
    g_thread = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, &g_threadId);
    if (!g_thread) {
        CloseHandle(g_readyEvent);
        g_readyEvent = nullptr;
        return FALSE;
    }
    return TRUE;
}

void Wh_ModUninit() {
    Wh_Log(L"Uninit");
    if (g_thread) {
        WaitForSingleObject(g_readyEvent, INFINITE);
        PostThreadMessageW(g_threadId, WM_QUIT, 0, 0);
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_readyEvent) {
        CloseHandle(g_readyEvent);
        g_readyEvent = nullptr;
    }
}

void Wh_ModSettingsChanged() {
    Wh_Log(L"SettingsChanged");
    if (g_threadId) {
        PostThreadMessageW(g_threadId, WM_APP_SETTINGS, 0, 0);
    }
}
