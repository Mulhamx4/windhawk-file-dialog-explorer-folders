# CLAUDE.md

Context for Claude Code sessions working on this repository. The user writes in Arabic (Gulf dialect), so reply in Arabic and keep code, comments, and commit messages in English.

## What this is
A Windhawk mod (`mods/file-dialog-explorer-folders.wh.cpp`, a single C++ file) that shows the folders currently open in File Explorer next to every Open/Save dialog in any program. Clicking a folder navigates the dialog there. Everything is in that file: the metadata, readme, and settings blocks at the top, then the code.

## Current status
- Version 1.1 compiles in Windhawk and passed the whole `TESTING.md` checklist on Windows 11: Notepad, Illustrator, Chrome/Edge, Office (through *Browse*), Paint, 32-bit regedit as admin, the folder picker, two monitors with different DPI, and all settings.
- The repo is published at https://github.com/Mulhamx4/windhawk-file-dialog-explorer-folders (`origin`, branch `main`).
- Next step: submit to windhawk-mods (`SUBMITTING.md`).
- CI (`.github/workflows/compile-check.yml`): MinGW g++ x64/x86, llvm-mingw Clang C++23 x64/x86 (Windhawk's compiler), and unit tests on windows-latest via MSYS2 (`scripts/run-unit-tests.sh`, `tests/unit_tests.cpp`). The tests `#include` the mod file with `tests/test_stub.h` (in-memory `Wh_*` storage), so keep testable logic in plain functions. `release.yml` publishes a GitHub release with the mod file whenever `@version` changes on main.
- `LOG_VERBOSE(...)` logs only with the `verboseLog` setting. Don't pass it locals that exist only for logging: the stub turns `Wh_Log` into nothing, and `-Werror` then fails on unused variables.
- Local compile check: MinGW isn't installed on the user's PC. CI runs `scripts/compile-check.sh` on every push. A rough local check: `clang++ --target=x86_64-pc-windows-msvc -fsyntax-only -DNOMINMAX -D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH -include scripts/windhawk_stub.h ...`. Ignore errors from MSVC STL headers; only `mods/...` errors matter.

## How to test with the user
Windhawk is a GUI app, so the user does the clicking. Your part:
- Ask them to open the mod in the Windhawk editor (*Create a new mod*, paste the file, *Compile mod*). When you change the file, give them the updated file to paste again, or tell them which section changed.
- Enable logging in Windhawk (mod → Advanced → Debug logging), and ask them to copy log lines when something fails. `Wh_Log` calls exist at init, at uninit, and on failure paths. Add more temporarily if needed.
- Restart the target program after each recompile. Windhawk re-injects on reload, but a fresh process is the cleanest test.

## Architecture (where to look when something breaks)
- `Wh_ModInit` starts one worker thread per process. It runs `WorkerThread`: COM STA, a message loop, and an out-of-context `SetWinEventHook` (FOREGROUND through DIALOGSTART, own process only).
- `IsFileDialog`: the class is `#32770`, it has a `SHELLDLL_DefView` descendant, and `FindFileNameEdit` finds the file-name box. To find that box it tries, in order: the child Edit of control id 1148 (cmb13), then control id 1152 (edt1), then the first visible Edit outside the address/search bars. **This is the riskiest heuristic.** If the panel never appears, or navigation types into the wrong box, check here first, for example with Spy++.
- `GetOpenExplorerFolders`: `ShellWindows` → `IServiceProvider::QueryService(SID_STopLevelBrowser)` → `IShellBrowser` → `IFolderView` → `IPersistFolder2::GetCurFolder` → `SHGetNameFromIDList(SIGDN_FILESYSPATH)`. Results are ordered by the Z-order of `CabinetWClass` windows, with the active tab first (`ShellTabWindowClass` compared against `IShellBrowser::GetWindow`).
- Navigation (`NavigateDialog`): a temporary `WH_CALLWNDPROC` hook on the dialog's thread, plus `SendMessageTimeout` of a registered message. On the dialog thread, `NavigateOnDialogThread` gets the dialog's `IShellBrowser` with `SendMessage(dlg, WM_USER + 7)` (CWM_GETISHELLBROWSER) and calls `BrowseObject`. It never touches the file-name box or sends IDOK.
  - History: 1.0 typed `path\` into the file-name box and sent `IDOK`. In Notepad (Windows 11) that saved the file under the old name in the old folder, so it was removed. Don't bring back an IDOK fallback. If a dialog returns no IShellBrowser, navigation logs and does nothing.
- Hotkeys: `KeyboardProc` is a `WH_KEYBOARD` hook on the dialog's thread. `Alt+digit` sends a masking key (VK 0xE8) so the Alt release doesn't enter menu mode.
- Panel: a custom-drawn `WS_POPUP` window with `WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW`, double-buffered GDI. RTL is mirrored by hand through `Mirror()` (not `WS_EX_LAYOUTRTL`). The `Watch()` timer runs every 150 ms only while a dialog exists, and `TIMER_REFRESH` every 2 s only while the panel is visible.
- Stored values (`Wh_SetStringValue`, shared across processes): `recentFolders` and `pinnedFolders` as newline-separated paths, `programFolders` as `app.exe<TAB>path` lines (the last folder per program, for Auto-jump target = program), and `panelCollapsed` as "1"/"0".
- Quick Access: `GetQuickAccessFolders` enumerates `shell:::{679f85cb-...}` with IShellItem/IEnumShellItems. It runs once per new dialog on the worker thread, not on every refresh.
- `excludedPrograms` is a settings array read as `excludedPrograms[%d]`. If Windhawk rejects the `[""]` settings syntax, this is where to look.
- The panel is a layered window (`WS_EX_LAYERED`, alpha set right after creation) so it can fade in (`TIMER_FADE`), and its class uses `CS_DROPSHADOW`.
- `RunOnDialogThread` runs a `DialogRequest` on the dialog's thread: `Navigate` (BrowseObject) and `GetFolder` (the dialog's current folder, used to mark the current item).
- Right-click menu (`ShowFolderMenu`): the panel takes the foreground while the menu is open (`g_menuOpen` pauses `Watch()`), then gives it back to the dialog.
- Tooltip: a comctl32 tracking tooltip using `TTTOOLINFOW_V2_SIZE`, so it works whether the host loaded comctl32 v5 or v6.

## Rules for changes
- Keep it a single `.wh.cpp` file. Windhawk mods can't have extra source files.
- Bump `@version` for every published change.
- Don't depend on `windhawk_utils.h` helpers unless you have verified their signatures. The current code uses only the plain `Wh_*` API and Win32.
- Keep `@compilerOptions` in sync with any new libraries. `scripts/compile-check.sh` reads them from the file.
- Run `./scripts/compile-check.sh` if MinGW is available. CI runs it on every push.
