;=====================================================================
;  DialogFolders
;  يقترح المجلدات المفتوحة في مستكشف الملفات (File Explorer) داخل نوافذ
;  "فتح" و"حفظ باسم" في أي برنامج على ويندوز، وينقلك إليها بضغطة واحدة.
;
;  يتطلب: AutoHotkey v2.0 أو أحدث  —  https://www.autohotkey.com
;=====================================================================
#Requires AutoHotkey v2.0
#SingleInstance Force
Persistent
SetWinDelay -1
SetControlDelay -1

;---------------------------------------------------------------------
;  الإعدادات العامة
;---------------------------------------------------------------------
global APP_NAME    := "DialogFolders"
global CFG_DIR     := A_AppData "\" APP_NAME
global CFG_FILE    := CFG_DIR "\settings.ini"
global STARTUP_LNK := A_Startup "\" APP_NAME ".lnk"
global MAX_RECENT  := 20      ; عدد المجلدات المحفوظة في السجل
global SHOW_RECENT := 8       ; عدد المجلدات الحديثة المعروضة في اللوحة
global S           := A_ScreenDPI / 96

global MENU_PANEL   := "إظهار اللوحة بجانب نوافذ الفتح والحفظ"
global MENU_AUTO    := "الانتقال التلقائي لآخر مجلد مفتوح"
global MENU_STARTUP := "التشغيل تلقائياً مع ويندوز"

try DirCreate CFG_DIR
; ملف INI بترميز UTF-16 حتى تُحفظ أسماء المجلدات العربية بشكل صحيح
if !FileExist(CFG_FILE)
    try FileAppend "[General]`n", CFG_FILE, "UTF-16"

global Opt := {
    ShowPanel: IniRead(CFG_FILE, "General", "ShowPanel", "1") = "1",
    AutoJump:  IniRead(CFG_FILE, "General", "AutoJump",  "0") = "1"
}

global RecentList    := LoadRecent()
global RecentDirty   := false
global CurDlg        := 0       ; نافذة الفتح/الحفظ الحالية
global PanelVisible  := false
global RowPaths      := []      ; مسار كل صف في القائمة ("" لصفوف العناوين)
global NumberedPaths := []      ; المسارات المرقّمة (لاختصارات Alt+رقم)
global LastSig       := ""

;---------------------------------------------------------------------
;  اللوحة الجانبية
;  WS_EX_NOACTIVATE (0x08000000): الضغط عليها لا يسرق التركيز من نافذة الحفظ
;  WS_EX_LAYOUTRTL  (0x00400000): واجهة من اليمين لليسار
;---------------------------------------------------------------------
global Panel := Gui("+AlwaysOnTop +ToolWindow -Caption +Border -DPIScale +E0x08000000 +E0x400000", APP_NAME)
Panel.BackColor := "F3F6FA"
Panel.MarginX := 0, Panel.MarginY := 0

Panel.SetFont("s9 bold c1F4E79", "Segoe UI")
global TitleTxt := Panel.Add("Text", "x0 y0 w100 h20 +0x200 BackgroundTrans", "مجلدات مقترحة  •  اضغط للانتقال")

Panel.SetFont("s9 norm c000000", "Segoe UI")
global LV := Panel.Add("ListView", "x0 y0 w100 h100 -Multi -Hdr +LV0x10000 +LV0x4000 BackgroundFFFFFF", ["المجلد", "المسار"])
global IL := IL_Create(1)
IL_Add(IL, "shell32.dll", 4)
LV.SetImageList(IL)
LV.OnEvent("Click", LV_Click)

global AutoCB := Panel.Add("CheckBox", "x0 y0 w100 h24 BackgroundTrans", "انتقال تلقائي عند فتح النافذة")
AutoCB.Value := Opt.AutoJump
AutoCB.OnEvent("Click", (*) => SetAutoJump(AutoCB.Value))

global RefreshBtn := Panel.Add("Button", "x0 y0 w70 h24", "تحديث")
RefreshBtn.OnEvent("Click", (*) => RefreshList(true))

Panel.OnEvent("Size", Panel_Size)

;---------------------------------------------------------------------
;  التشغيل
;---------------------------------------------------------------------
BuildTray()
OnExit(OnAppExit)

SetTimer Watch, 150     ; مراقبة ظهور نوافذ الفتح/الحفظ
SetTimer Tick, 2000     ; تحديث قائمة مجلدات المستكشف

; اختصارات تعمل فقط داخل نوافذ الفتح/الحفظ
HotIf((*) => IsFileDialog(WinExist("A")))
Hotkey "^g", JumpToItem.Bind(1)
Loop 9
    Hotkey "!" A_Index, JumpToItem.Bind(A_Index)
HotIf()

TrayTip "يعمل الآن. افتح نافذة حفظ أو فتح في أي برنامج.", APP_NAME
return

;=====================================================================
;  اكتشاف نوافذ الفتح/الحفظ
;=====================================================================
IsFileDialog(hwnd) {
    if !hwnd
        return false
    try {
        if (WinGetClass(hwnd) != "#32770")
            return false
        ControlGetHwnd("SHELLDLL_DefView1", hwnd)   ; قائمة الملفات
        ControlGetHwnd("Edit1", hwnd)               ; حقل اسم الملف
        return true
    }
    return false
}

Watch() {
    global CurDlg
    active := WinExist("A")
    if (active && active = Panel.Hwnd)
        return

    if !(active && (active = CurDlg || IsFileDialog(active))) {
        HidePanel()
        if (CurDlg && !WinExist(CurDlg))
            CurDlg := 0
        return
    }

    if (active != CurDlg) {             ; ظهرت نافذة فتح/حفظ جديدة
        CurDlg := active
        RefreshList(true)
        if Opt.AutoJump
            SetTimer(AutoJumpTo.Bind(active), -350)
    }

    if !Opt.ShowPanel {
        HidePanel()
        return
    }
    if !PanelVisible
        RefreshList()
    PlacePanel()
}

Tick() {
    static lastSave := 0
    open := GetOpenFolders()
    if PanelVisible
        RefreshList(false, open)
    else
        RememberAll(open)
    if (RecentDirty && A_TickCount - lastSave > 30000) {
        SaveSettings()
        lastSave := A_TickCount
    }
}

AutoJumpTo(dlg) {
    if (WinExist("A") != dlg)
        return
    open := GetOpenFolders()
    if open.Length
        NavigateDialog(dlg, open[1])
}

JumpToItem(n, *) {
    global CurDlg
    dlg := WinExist("A")
    if !IsFileDialog(dlg)
        return
    CurDlg := dlg
    RefreshList()
    if (n <= NumberedPaths.Length)
        NavigateDialog(dlg, NumberedPaths[n])
    else
        SoundBeep 600, 80
}

;=====================================================================
;  قراءة المجلدات المفتوحة في مستكشف الملفات
;  الترتيب: النافذة الأحدث استخداماً أولاً، والتبويب النشط أولاً داخل كل نافذة
;=====================================================================
GetOpenFolders() {
    result := []
    seen := Map()
    seen.CaseSense := "Off"
    tabs := Map()                       ; hwnd -> [مسارات التبويبات]
    try {
        shellWins := ComObject("Shell.Application").Windows()
    } catch {
        return result
    }
    for w in shellWins {
        try {
            hwnd := w.HWND
            path := w.Document.Folder.Self.Path
        } catch {
            continue
        }
        if !IsFsPath(path)
            continue
        if !tabs.Has(hwnd)
            tabs[hwnd] := []
        if IsActiveTab(w, hwnd)
            tabs[hwnd].InsertAt(1, path)
        else
            tabs[hwnd].Push(path)
    }
    order := []
    try order := WinGetList("ahk_class CabinetWClass")   ; مرتبة من الأعلى للأسفل
    for hwnd in order
        if tabs.Has(hwnd)
            AddUnique(result, seen, tabs[hwnd])
    for hwnd, arr in tabs
        AddUnique(result, seen, arr)
    return result
}

; هل هذا هو التبويب الظاهر حالياً في نافذة المستكشف؟ (تبويبات ويندوز 11)
IsActiveTab(w, hwnd) {
    static IID_IShellBrowser := "{000214E2-0000-0000-C000-000000000046}"
    try activeTab := ControlGetHwnd("ShellTabWindowClass1", hwnd)
    catch
        return true
    try {
        sb := ComObjQuery(w, IID_IShellBrowser, IID_IShellBrowser)
        ComCall(3, sb, "ptr*", &thisTab := 0)   ; IOleWindow::GetWindow
        return thisTab = activeTab
    }
    return false
}

AddUnique(result, seen, arr) {
    for p in arr
        if !seen.Has(p) {
            seen[p] := true
            result.Push(p)
        }
}

; مسار حقيقي على القرص أو الشبكة (وليس مثل "هذا الكمبيوتر" أو "سلة المحذوفات")
IsFsPath(p) => RegExMatch(p, "^(?:[A-Za-z]:\\|\\\\[^\\])")

;=====================================================================
;  الانتقال داخل نافذة الفتح/الحفظ
;=====================================================================
NavigateDialog(dlg, path) {
    if !(dlg && WinExist(dlg))
        return
    if (SubStr(path, 1, 2) != "\\" && !DirExist(path)) {
        TrayTip "المجلد غير موجود:`n" path, APP_NAME
        return
    }
    try edit := ControlGetHwnd("Edit1", dlg)
    catch
        return

    if (WinExist("A") != dlg) {
        WinActivate dlg
        if !WinWaitActive(dlg, , 1)
            return
    }

    oldText := ""
    try oldText := ControlGetText(edit)
    if (SubStr(oldText, -1) = "\")      ; بقايا مسار من انتقال سابق
        oldText := ""
    target := (SubStr(path, -1) = "\") ? path : path "\"

    try {
        ControlFocus edit
        ControlSetText target, edit
        Send "{Enter}"                  ; كتابة مسار مجلد + Enter = الانتقال إليه
    } catch {
        TrayTip "تعذّر التحكم بالنافذة. إذا كان البرنامج يعمل كمسؤول، شغّل الأداة كمسؤول أيضاً.", APP_NAME
        return
    }

    ; انتظر حتى تنتقل النافذة، ثم أرجِع اسم الملف الذي كان مكتوباً
    Loop 30 {
        Sleep 20
        if !WinExist(dlg)
            return                      ; نافذة "اختيار مجلد" قد تُغلق بعد الاختيار
        cur := ""
        try cur := ControlGetText(edit)
        if (cur != target)
            break
    }
    try {
        ControlSetText oldText, edit
        ControlSend "{End}", edit
    }
    AddRecent(path)
}

;=====================================================================
;  بناء القائمة
;=====================================================================
RefreshList(force := false, open := "") {
    global RowPaths, NumberedPaths, LastSig
    Critical
    if !IsObject(open)
        open := GetOpenFolders()
    RememberAll(open)

    isOpen := Map()
    isOpen.CaseSense := "Off"
    for p in open
        isOpen[p] := true

    recent := []
    for p in RecentList {
        if (recent.Length >= SHOW_RECENT)
            break
        if isOpen.Has(p)
            continue
        ; لا نفحص مسارات الشبكة حتى لا تتجمد الأداة إذا كانت غير متصلة
        if (SubStr(p, 1, 2) = "\\" || DirExist(p))
            recent.Push(p)
    }

    sig := JoinArr(open) "||" JoinArr(recent)
    if (!force && sig = LastSig)
        return
    LastSig := sig

    RowPaths := []
    NumberedPaths := []
    LV.Opt("-Redraw")
    LV.Delete()
    if open.Length {
        AddHeaderRow("── مفتوحة الآن ──", "في مستكشف الملفات")
        for p in open
            AddFolderRow(p)
    } else {
        AddHeaderRow("── لا يوجد ──", "افتح مجلداً في المستكشف ليظهر هنا")
    }
    if recent.Length {
        AddHeaderRow("── حديثة ──", "مجلدات استخدمتها مؤخراً")
        for p in recent
            AddFolderRow(p)
    }
    LV.Opt("+Redraw")
}

AddHeaderRow(t1, t2 := "") {
    LV.Add("Icon999", t1, t2)
    RowPaths.Push("")
}

AddFolderRow(p) {
    NumberedPaths.Push(p)
    n := NumberedPaths.Length
    label := (n <= 9 ? n "   " : "     ") FolderName(p)
    LV.Add("Icon1", label, p)
    RowPaths.Push(p)
}

LV_Click(ctrl, row) {
    if (row < 1 || row > RowPaths.Length)
        return
    p := RowPaths[row]
    if (p = "") {
        ctrl.Modify(row, "-Select -Focus")
        return
    }
    NavigateDialog(CurDlg, p)
}

FolderName(p) {
    if RegExMatch(p, "^[A-Za-z]:\\?$")
        return "القرص " SubStr(p, 1, 2)
    SplitPath RTrim(p, "\"), &name
    return (name != "") ? name : p
}

JoinArr(arr) {
    s := ""
    for p in arr
        s .= p "|"
    return s
}

;=====================================================================
;  موضع اللوحة وحجمها
;=====================================================================
PlacePanel(force := false) {
    global PanelVisible
    static lastKey := ""
    if !(CurDlg && WinExist(CurDlg))
        return
    GetVisibleRect(CurDlg, &dx, &dy, &dw, &dh)
    key := dx "," dy "," dw "," dh
    if (PanelVisible && key = lastKey && !force)
        return
    lastKey := key

    GetWorkAreaFor(dx + dw // 2, dy + dh // 2, &L, &T, &R, &B)
    pw  := Round(360 * S)
    gap := Round(4 * S)
    ph  := Max(dh, Round(260 * S))

    if (dx + dw + gap + pw <= R)
        px := dx + dw + gap             ; على يمين النافذة
    else if (dx - gap - pw >= L)
        px := dx - gap - pw             ; على يسار النافذة
    else
        px := R - pw                    ; لا توجد مساحة: فوق الحافة
    py := dy
    if (py + ph > B)
        py := Max(T, B - ph)

    if PanelVisible {
        WinMove px, py, pw, ph, Panel.Hwnd
    } else {
        Panel.Show(Format("NA x{} y{} w{} h{}", px, py, pw - 2, ph - 2))
        PanelVisible := true
    }
}

HidePanel() {
    global PanelVisible
    if PanelVisible {
        Panel.Hide()
        PanelVisible := false
    }
}

Panel_Size(g, minMax, w, h) {
    if (minMax = -1)
        return
    m  := Round(6 * S)
    th := Round(22 * S)
    bh := Round(26 * S)
    TitleTxt.Move(m, m, w - 2 * m, th)
    lvY := m + th + Round(2 * S)
    LV.Move(m, lvY, w - 2 * m, h - lvY - bh - 2 * m)
    c1 := Round(150 * S)
    LV.ModifyCol(1, c1)
    LV.ModifyCol(2, Max(50, w - 2 * m - c1 - SysGet(2) - 6))
    btnW := Round(70 * S)
    RefreshBtn.Move(w - m - btnW, h - m - bh, btnW, bh)
    AutoCB.Move(m, h - m - bh, w - 3 * m - btnW, bh)
}

; الحدود المرئية للنافذة (بدون الحواف الشفافة في ويندوز 10/11)
GetVisibleRect(hwnd, &x, &y, &w, &h) {
    rc := Buffer(16, 0)
    if (DllCall("dwmapi\DwmGetWindowAttribute", "ptr", hwnd, "uint", 9, "ptr", rc, "uint", 16) = 0) {
        x := NumGet(rc, 0, "int"), y := NumGet(rc, 4, "int")
        w := NumGet(rc, 8, "int") - x, h := NumGet(rc, 12, "int") - y
    } else {
        WinGetPos &x, &y, &w, &h, hwnd
    }
}

GetWorkAreaFor(cx, cy, &L, &T, &R, &B) {
    Loop MonitorGetCount() {
        MonitorGet A_Index, &ml, &mt, &mr, &mb
        if (cx >= ml && cx < mr && cy >= mt && cy < mb) {
            MonitorGetWorkArea A_Index, &L, &T, &R, &B
            return
        }
    }
    MonitorGetWorkArea MonitorGetPrimary(), &L, &T, &R, &B
}

;=====================================================================
;  سجل المجلدات الحديثة والإعدادات
;=====================================================================
RememberAll(open) {
    i := open.Length
    while (i >= 1) {
        AddRecent(open[i])
        i--
    }
}

AddRecent(path) {
    global RecentDirty
    idx := 0
    for i, p in RecentList
        if (p = path) {
            idx := i
            break
        }
    if (idx = 1)
        return
    if idx
        RecentList.RemoveAt(idx)
    RecentList.InsertAt(1, path)
    while (RecentList.Length > MAX_RECENT)
        RecentList.Pop()
    RecentDirty := true
}

LoadRecent() {
    arr := []
    Loop MAX_RECENT {
        v := IniRead(CFG_FILE, "Recent", A_Index, "")
        if (v != "")
            arr.Push(v)
    }
    return arr
}

SaveSettings() {
    global RecentDirty
    try {
        IniWrite(Opt.ShowPanel ? 1 : 0, CFG_FILE, "General", "ShowPanel")
        IniWrite(Opt.AutoJump ? 1 : 0, CFG_FILE, "General", "AutoJump")
        try IniDelete CFG_FILE, "Recent"
        for i, p in RecentList
            IniWrite p, CFG_FILE, "Recent", i
    }
    RecentDirty := false
}

ClearRecent() {
    RecentList.Length := 0
    SaveSettings()
    RefreshList(true)
    TrayTip "تم مسح سجل المجلدات الحديثة.", APP_NAME
}

OnAppExit(*) {
    SaveSettings()
    return 0
}

;=====================================================================
;  قائمة أيقونة البرنامج (بجانب الساعة)
;=====================================================================
BuildTray() {
    try TraySetIcon "shell32.dll", 4
    A_IconTip := APP_NAME " — مجلدات المستكشف في نوافذ الفتح والحفظ"
    m := A_TrayMenu
    m.Delete()
    m.Add(MENU_PANEL,   (*) => SetShowPanel(!Opt.ShowPanel))
    m.Add(MENU_AUTO,    (*) => SetAutoJump(!Opt.AutoJump))
    m.Add(MENU_STARTUP, (*) => ToggleStartup())
    m.Add()
    m.Add("مسح سجل المجلدات الحديثة", (*) => ClearRecent())
    m.Add("طريقة الاستخدام والاختصارات", (*) => ShowHelp())
    m.Add()
    m.Add("إعادة التشغيل", (*) => Reload())
    m.Add("خروج", (*) => ExitApp())
    m.Default := "طريقة الاستخدام والاختصارات"
    UpdateTrayChecks()
}

UpdateTrayChecks() {
    m := A_TrayMenu
    Opt.ShowPanel ? m.Check(MENU_PANEL) : m.Uncheck(MENU_PANEL)
    Opt.AutoJump  ? m.Check(MENU_AUTO)  : m.Uncheck(MENU_AUTO)
    FileExist(STARTUP_LNK) ? m.Check(MENU_STARTUP) : m.Uncheck(MENU_STARTUP)
}

SetShowPanel(v) {
    Opt.ShowPanel := v
    if !v
        HidePanel()
    SaveSettings()
    UpdateTrayChecks()
}

SetAutoJump(v) {
    Opt.AutoJump := v
    AutoCB.Value := v
    SaveSettings()
    UpdateTrayChecks()
}

ToggleStartup() {
    try {
        if FileExist(STARTUP_LNK)
            FileDelete STARTUP_LNK
        else
            FileCreateShortcut A_ScriptFullPath, STARTUP_LNK, A_ScriptDir
    } catch as e {
        MsgBox "تعذّر تعديل التشغيل التلقائي:`n" e.Message, APP_NAME, 0x180010
    }
    UpdateTrayChecks()
}

ShowHelp() {
    txt := "
    (
يقترح عليك هذا البرنامج المجلدات المفتوحة في مستكشف الملفات داخل نوافذ «فتح» و«حفظ باسم» في أي برنامج.

• عند ظهور نافذة فتح أو حفظ تظهر بجانبها لوحة فيها:
    - المجلدات المفتوحة الآن في المستكشف (الأحدث استخداماً أولاً، مع دعم تبويبات ويندوز 11)
    - المجلدات التي استخدمتها مؤخراً
• اضغط على أي مجلد لتنتقل إليه النافذة فوراً، ويبقى اسم الملف الذي كتبته كما هو.

الاختصارات (داخل نافذة الفتح/الحفظ):
    Ctrl + G        الانتقال لآخر مجلد نشط في المستكشف
    Alt + 1 … 9     الانتقال للمجلد رقم 1 … 9 في القائمة

من أيقونة البرنامج بجانب الساعة:
    إظهار/إخفاء اللوحة، الانتقال التلقائي، التشغيل مع ويندوز، مسح السجل.
    )"
    MsgBox txt, APP_NAME, 0x180040
}
