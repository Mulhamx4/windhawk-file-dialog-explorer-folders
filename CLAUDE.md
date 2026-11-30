# CLAUDE.md

Context for Claude Code sessions working on this repository. The user writes in Arabic (Gulf dialect), so reply in Arabic and keep code, comments, and commit messages in English.

## What this is
A Windhawk mod (`mods/file-dialog-explorer-folders.wh.cpp`, a single C++ file) that shows the folders currently open in File Explorer next to every Open/Save dialog in any program. Clicking a folder navigates the dialog there. Everything is in that file: the metadata, readme, and settings blocks at the top, then the code.

`autohotkey/DialogFolders.ahk` is an older stand-alone AutoHotkey v2 version of the same idea, kept as an alternative.

## Current status
- Written in a Linux cloud session. **Never run on Windows yet.** It compiles and links cleanly with MinGW-w64 g++ for x64 and x86 (`-Wall -Wextra -Werror`) against stubbed Windhawk APIs (`scripts/compile-check.sh`). Windhawk itself compiles with Clang (llvm-mingw, C++23), so the first real compile happens in the Windhawk editor.
- Next steps, in order:
  1. Publish this repo (see below).
  2. Compile in Windhawk and work through `TESTING.md` with the user.
  3. Fix issues, then submit to windhawk-mods (`SUBMITTING.md`).

## Publishing this repo
The cloud session could not create GitHub repos, so the repo may not exist yet. From this folder, with the user's `gh` login (account `Mulhamx4`):
```
gh repo create Mulhamx4/windhawk-file-dialog-explorer-folders --public --source . --push --description "Windhawk mod: shows the folders open in File Explorer next to every Open/Save dialog"
```
If it already exists, add it as `origin` and push `main`.

## How to test with the user
Windhawk is a GUI app, so the user does the clicking. Your part:
- Ask them to open the mod in the Windhawk editor (*Create a new mod*, paste the file, *Compile mod*). When you change the file, give them the updated file to paste again, or tell them which section changed.
- Enable logging in Windhawk (mod → Advanced → Debug logging), and ask them to copy log lines when something fails. `Wh_Log` calls exist at init, at uninit, and on failure paths. Add more temporarily if needed.
- Restart the target program after each recompile. Windhawk re-injects on reload, but a fresh process is the cleanest test.

## Architecture (where to look when something breaks)
- `Wh_ModInit` starts one worker thread per process. It runs `WorkerThread`: COM STA, a message loop, and an out-of-context `SetWinEventHook` (FOREGROUND through DIALOGSTART, own process only).
- `IsFileDialog`: the class is `#32770`, it has a `SHELLDLL_DefView` descendant, and `FindFileNameEdit` finds the file-name box. To find that box it tries, in order: the child Edit of control id 1148 (cmb13), then control id 1152 (edt1), then the first visible Edit outside the address/search bars. **This is the riskiest heuristic.** If the panel never appears, or navigation types into the wrong box, check here first, for example with Spy++ or the Window Spy from AutoHotkey.
- `GetOpenExplorerFolders`: `ShellWindows` → `IServiceProvider::QueryService(SID_STopLevelBrowser)` → `IShellBrowser` → `IFolderView` → `IPersistFolder2::GetCurFolder` → `SHGetNameFromIDList(SIGDN_FILESYSPATH)`. Results are ordered by the Z-order of `CabinetWClass` windows, with the active tab first (`ShellTabWindowClass` compared against `IShellBrowser::GetWindow`).
- Navigation (`NavigateDialog`): a temporary `WH_CALLWNDPROC` hook on the dialog's thread, plus `SendMessageTimeout` of a registered message. On the dialog thread, `NavigateOnDialogThread` sets the file-name box to `path\` and sends `WM_COMMAND IDOK`. 400 ms later, `RestoreFileName` puts the original file name back, but only if the box still holds the path or is empty.
  - **Risk to verify:** the dialog must consume the box text synchronously during `IDOK`. If any program saves the file under the old name in the old folder, this is the cause. The fix would be to navigate with `IShellBrowser::BrowseObject`, using the pointer returned by `SendMessage(dlg, WM_USER + 7)` (CWM_GETISHELLBROWSER). That message is documented for old-style dialogs; verify it on the new-style dialog before relying on it.
- Hotkeys: `KeyboardProc` is a `WH_KEYBOARD` hook on the dialog's thread. `Alt+digit` sends a masking key (VK 0xE8) so the Alt release doesn't enter menu mode.
- Panel: a custom-drawn `WS_POPUP` window with `WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW`, double-buffered GDI. RTL is mirrored by hand through `Mirror()` (not `WS_EX_LAYOUTRTL`). The `Watch()` timer runs every 150 ms only while a dialog exists, and `TIMER_REFRESH` every 2 s only while the panel is visible.
- Recent folders are stored with `Wh_SetStringValue("recentFolders")` as newline-separated paths, shared across processes.

## Rules for changes
- Keep it a single `.wh.cpp` file. Windhawk mods can't have extra source files.
- Bump `@version` for every published change.
- Don't depend on `windhawk_utils.h` helpers unless you have verified their signatures. The current code uses only the plain `Wh_*` API and Win32.
- Keep `@compilerOptions` in sync with any new libraries. `scripts/compile-check.sh` reads them from the file.
- Run `./scripts/compile-check.sh` if MinGW is available. CI runs it on every push.
