# Explorer Folders in File Dialogs

**إضافة لـ [Windhawk](https://windhawk.net)** تعرض المجلدات المفتوحة في مستكشف الملفات بجانب كل نافذة **فتح** أو **حفظ باسم** في أي برنامج على ويندوز. تضغط على المجلد فتنتقل إليه النافذة مباشرة.

> [English summary below](#english)

---

## الفكرة

عندما تحفظ ملفاً من Word أو Photoshop أو المتصفح، تفتح لك نافذة ويندوز لاختيار المكان، وغالباً تبدأ في مجلد لا تريده. وفي الغالب يكون المجلد الذي تريده مفتوحاً أمامك أصلاً في مستكشف الملفات.

هذه الإضافة تحل المشكلة:

![اللوحة بجانب نافذة «حفظ باسم» في المفكرة](images/screenshot.png)

## المزايا

| الميزة | التفاصيل |
|---|---|
| تعمل مع كل البرامج | أي برنامج يستخدم نافذة ويندوز العادية للفتح والحفظ، وهي أغلب البرامج: Office والمتصفحات وAdobe والمفكرة وغيرها |
| المجلدات المفتوحة الآن | مرتبة حسب آخر استخدام، وتدعم **تبويبات ويندوز 11** (كل تبويب يظهر كمجلد) |
| المجلدات الحديثة | آخر المجلدات التي استخدمتها، مشتركة بين كل البرامج |
| مجلدات مثبّتة | ثبّت أي مجلد بالزر الأيمن، فيبقى أعلى اللوحة برقم ثابت |
| قائمة الزر الأيمن | تثبيت أو إلغاء تثبيت، حذف من الحديثة، فتح في المستكشف، نسخ المسار |
| المجلد الحالي | خط ملوّن بجانب المجلد الذي تعرضه النافذة الآن |
| أسماء متشابهة | مجلدان بنفس الاسم يظهر بجانب كل منهما اسم المجلد الأب |
| المسار الكامل | يظهر عند إيقاف الماوس على المجلد لحظة |
| تصغير اللوحة | اضغط العنوان لتصغيرها إلى شريط، واضغطه مرة ثانية لتكبيرها |
| الوصول السريع | المجلدات المثبتة والمتكررة في «الوصول السريع» بالمستكشف (يمكن إطفاؤها) |
| انتقال تلقائي لكل برنامج | اختياري: كل برنامج يفتح على آخر مجلد استخدمته فيه |
| استثناء برامج | قائمة برامج لا تعمل فيها الإضافة، مثل `photoshop.exe` |
| مظهر ويندوز 11 | حواف دائرية، وظل، وظهور تدريجي |
| ضغطة واحدة | تنتقل النافذة للمجلد، ويبقى **اسم الملف الذي كتبته** كما هو |
| اختصارات لوحة المفاتيح | `Ctrl+G` لآخر مجلد في المستكشف، و`Alt+1` … `Alt+9` للمجلدات المرقّمة |
| انتقال تلقائي (اختياري) | تفتح نافذة الحفظ مباشرة على آخر مجلد كنت تعمل عليه |
| عربي وإنجليزي | الواجهة العربية تُعرض من اليمين لليسار، وتتبع لغة ويندوز تلقائياً |
| فاتح وداكن | يتبع ثيم ويندوز، أو تختاره بنفسك |
| بدون إبطاء | لا تعمل الإضافة إلا عند ظهور نافذة فتح أو حفظ، وتبقى خاملة في باقي الوقت |

## التثبيت

### الطريقة 1: من محرر Windhawk (للتجربة الآن)
1. ثبّت Windhawk من https://windhawk.net إن لم يكن مثبتاً.
2. افتح Windhawk ثم اضغط **Create a new mod**.
3. حمّل ملف الإضافة من آخر إصدار في [Releases](https://github.com/Mulhamx4/windhawk-file-dialog-explorer-folders/releases/latest) (`file-dialog-explorer-folders.wh.cpp`)، ثم احذف كل النص في المحرر والصق محتوى الملف كاملاً.
4. اضغط **Compile mod** (`Ctrl+B`) وانتظر رسالة النجاح.
5. اضغط **Exit editing mode**. الإضافة الآن مفعّلة.
6. **أعد تشغيل البرامج المفتوحة**. الإضافة تُحقن في البرامج التي تبدأ بعد تفعيلها، أو عند إعادة تحميلها.

### الطريقة 2: من متجر Windhawk
بعد قبول الإضافة في [windhawk-mods](https://github.com/ramensoftware/windhawk-mods) ستظهر في Windhawk تحت **Explore**. ابحث عن *Explorer Folders in File Dialogs* واضغط **Install**.

## الاستخدام

1. افتح المجلد الذي تريده في مستكشف الملفات، كالعادة.
2. اذهب لأي برنامج واضغط **حفظ باسم** أو **فتح**.
3. ستظهر لوحة بجانب النافذة. اضغط على المجلد المطلوب.

| الاختصار (داخل نافذة الفتح/الحفظ) | الوظيفة |
|---|---|
| `Ctrl + G` | الانتقال لآخر مجلد نشط في المستكشف |
| `Alt + 1` … `Alt + 9` | الانتقال للمجلد بالرقم الظاهر بجانبه في اللوحة |
| عجلة الفأرة فوق اللوحة | التمرير إذا كانت المجلدات كثيرة |

## الإعدادات

من Windhawk: افتح الإضافة ثم تبويب **Settings**.

| الإعداد | الافتراضي | الوصف |
|---|---|---|
| Show the folders panel | مفعّل | إظهار اللوحة. إذا أطفأته تبقى الاختصارات والانتقال التلقائي تعمل |
| Auto-jump when a dialog opens | مطفأ | عند فتح نافذة حفظ، تنتقل تلقائياً لمجلد (حسب الإعداد التالي) |
| Auto-jump target | The last File Explorer folder | آخر مجلد في المستكشف، أو آخر مجلد استخدمته في نفس البرنامج |
| Show Quick Access folders | مفعّل | إظهار قسم «الوصول السريع» |
| Excluded programs | فارغ | برامج لا تعمل فيها الإضافة (أعد تشغيل البرنامج بعد التغيير) |
| Keyboard shortcuts | مفعّل | `Ctrl+G` و`Alt+1..9` |
| Show recent folders | مفعّل | إظهار قسم «مستخدمة مؤخراً» |
| Number of recent folders | 8 | من 0 إلى 20 |
| Panel width | 320 | عرض اللوحة بالبكسل عند تكبير 100% |
| Theme | Follow Windows | فاتح / داكن / حسب ويندوز |
| Language | Follow Windows | English / العربية / حسب لغة ويندوز |

## كيف تعمل (للمطورين)

```
 كل برنامج (Word, Chrome, ...)
 ┌──────────────────────────────────────────────────────────────────┐
 │  Windhawk يحقن الإضافة ─► Wh_ModInit لا يبدأ شيئاً حتى تُحمَّل      │
 │  comdlg32.dll (مكتبة نوافذ الملفات)، ثم ينشئ خيطاً خاصاً          │
 │                                                                  │
 │  الخيط الخاص:                                                    │
 │   1. SetWinEventHook: ينتظر ظهور نافذة #32770 في هذا البرنامج     │
 │   2. يتأكد أنها نافذة ملفات: إجراؤها من comdlg32، وفيها          │
 │      SHELLDLL_DefView وحقل اسم ملف                               │
 │   3. يسأل المستكشف عن نوافذه عبر COM:                            │
 │        ShellWindows ► IShellBrowser ► IFolderView ► المسار       │
 │      ويرتبها حسب Z-order والتبويب النشط                          │
 │   4. يرسم اللوحة (نافذة WS_EX_NOACTIVATE لا تسرق التركيز)         │
 │                                                                  │
 │  عند الضغط على مجلد:                                             │
 │   hook مؤقت (WH_CALLWNDPROC) على خيط النافذة نفسها:              │
 │     WM_USER+7 ► IShellBrowser الخاص بالنافذة ► BrowseObject      │
 │   حقل اسم الملف لا يُلمس، وزر الحفظ لا يُضغط أبداً                │
 │                                                                  │
 │  الاختصارات: hook لوحة مفاتيح (WH_KEYBOARD) على خيط النافذة فقط  │
 └──────────────────────────────────────────────────────────────────┘
```

**قرارات التصميم:**
- **لا شيء قبل الحاجة:** البرنامج الذي لا يحمّل `comdlg32.dll` (الخدمات وأدوات سطر الأوامر وأغلب برامج الخلفية) لا يحصل على خيط ولا COM ولا hook. والبرامج المستثناة لا تُحمَّل فيها الإضافة أصلاً.
- **خيط منفصل لكل برنامج:** استعلامات COM للمستكشف قد تتأخر، فلا يجوز أن تجمّد واجهة البرنامج. الخيط ينام في `GetMessage` حتى تظهر نافذة، ومقاساته دائماً بالبكسل الحقيقي (Per-Monitor DPI) مهما كان البرنامج.
- **إيقاف آمن:** الخيط ينتظر انتهاء أي استدعاء لـ hooks الإضافة قبل أن تُزال الإضافة من الذاكرة.
- **الانتقال عبر `IShellBrowser::BrowseObject`:** النافذة نفسها تنتقل للمجلد، بدون كتابة في حقل اسم الملف وبدون ضغط زر الحفظ. الطريقة الأولى (كتابة المسار ثم IDOK) كانت تحفظ الملف بالخطأ في مفكرة ويندوز 11، فأُلغيت. إذا لم تُرجع نافذة الـ IShellBrowser فلا يحدث شيء، ويُكتب سطر في السجل.
- **تنفيذ الانتقال على خيط النافذة نفسها:** عناصر الواجهة وكائنات COM يجب استدعاؤها من الخيط الذي يملكها.
- **عدم لمس مسارات الشبكة:** لا نفحص وجود مسارات UNC (`\\server\share`) ولا أقراص الشبكة المربوطة بحرف، حتى لا تتجمد الإضافة إذا كان الخادم غير متصل.
- **التخزين:** المجلدات المثبتة والحديثة ومجلد كل برنامج محفوظة في تخزين الإضافة، قيمة لكل مجلد مع عدّاد (`pinnedCount`، `pinned0`…)، فتعمل أيضاً مع نسخة Windhawk المحمولة. تُنقل قوائم الإصدار 1.4 وما قبله تلقائياً مرة واحدة.

## الفرق عن Quick Explorer Switcher

في المتجر إضافة اسمها [Quick Explorer Switcher](https://windhawk.net/mods/quick-explorer-switcher) تضيف مجلدات المستكشف **داخل** القائمة الجانبية لنافذة الحفظ. هذه الإضافة مختلفة في الفكرة نفسها:

| | Quick Explorer Switcher | هذه الإضافة |
|---|---|---|
| الطريقة | تعدّل محتوى نافذة الحفظ (القائمة الجانبية) | لا تعدّل نافذة الحفظ ولا المستكشف إطلاقاً، لوحة إضافية بجانبها فقط |
| النوافذ القديمة (Explorer-style) | غير مدعومة | مدعومة |
| بدون مستكشف مفتوح | لا شيء | المثبتة والوصول السريع والحديثة |
| الاختصارات | — | `Ctrl+G` و`Alt+1..9` |
| الانتقال التلقائي | لآخر مجلد في المستكشف | لآخر مجلد في المستكشف، أو لآخر مجلد في نفس البرنامج |

الإضافتان تعملان معاً بدون تعارض، فهذه الإضافة خيار إضافي لمن يريد لوحة مستقلة.

## القيود المعروفة

- **البرامج التي تعمل كمسؤول:** ويندوز يمنعها من قراءة نوافذ المستكشف الخاصة بالمستخدم العادي، فيظهر لها قسم «مستخدمة مؤخراً» فقط.
- **النوافذ المخصصة:** بعض البرامج ترسم نافذة حفظ خاصة بها (مثل بعض برامج Java وQt وBlender)، وهذه لا تظهر عندها اللوحة.
- **نافذة «اختيار مجلد»:** الضغط على المجلد ينقل النافذة إليه فقط، ثم تضغط **Select Folder** بنفسك.
- **Microsoft Office:** يعرض صفحة حفظ خاصة به أولاً. اضغط **Browse** أو **More options** لتظهر نافذة ويندوز ومعها اللوحة.
- **عدم وجود مساحة بجانب النافذة** (نافذة بعرض الشاشة): تظهر اللوحة فوق الجزء الأيمن من قائمة الملفات فقط، بدون تغطية حقل الاسم أو الأزرار. وإن كانت المساحة صغيرة جداً تختفي اللوحة، وتبقى الاختصارات تعمل.
- **المجلدات الافتراضية** مثل «هذا الكمبيوتر» و«سلة المحذوفات» لا تظهر، لأنها ليست أماكن يمكن الحفظ فيها.

## التجربة والتطوير

- قائمة التجارب اليدوية: [TESTING.md](TESTING.md)
- طريقة النشر في متجر Windhawk: [SUBMITTING.md](SUBMITTING.md)
- فحص البناء: `./scripts/compile-check.sh`. يعمل تلقائياً في GitHub Actions مع كل push، بمترجمين: MinGW g++، وClang من llvm-mingw (نفس مترجم Windhawk، C++23).
- اختبارات الوحدة: `./scripts/run-unit-tests.sh` (تحتاج g++ لويندوز، مثل MSYS2). تختبر القوائم المحفوظة والتثبيت ومجلد كل برنامج وأسماء المجلدات واتجاه النص، وتعمل على ويندوز في GitHub Actions.
- لمعرفة ما يحدث أثناء التشغيل: في Windhawk افتح الإضافة، ثم **Advanced** ← **Debug logging**، ثم شاهد السجل من **Log**.

## الترخيص

[MIT](LICENSE)

---

## English

**A Windhawk mod that shows the folders currently open in File Explorer next to every Open/Save dialog in any program.** Click a folder and the dialog jumps there. The file name you typed is kept.

- Works with any program that uses the standard Windows file dialog (old and new styles).
- Lists open Explorer folders, most recently used first, including Windows 11 Explorer tabs, plus recent folders shared across programs.
- Shortcuts inside the dialog: `Ctrl+G` jumps to the last active Explorer folder, `Alt+1`…`Alt+9` jump to the numbered folders.
- Pinned, Quick Access and recent folders; optional auto-jump when a dialog opens (to the last Explorer folder or the last folder used in that program). Light/dark theme and English/Arabic (RTL) UI.
- Unlike [Quick Explorer Switcher](https://windhawk.net/mods/quick-explorer-switcher), which adds folders into the dialog's navigation pane, this mod never changes the dialog or File Explorer: it shows a separate panel next to the dialog, and also supports the older Explorer-style dialogs. Both mods can be used together.

**Install (editor):** Windhawk → *Create a new mod* → paste [`mods/file-dialog-explorer-folders.wh.cpp`](mods/file-dialog-explorer-folders.wh.cpp) → *Compile mod* → *Exit editing mode*, then restart the programs you want it in.

**How it works:** a worker thread per process waits for `#32770` dialogs with a `SHELLDLL_DefView` (WinEvent hook), reads Explorer windows via `ShellWindows`/`IShellBrowser`/`IFolderView`, and shows a non-activating panel. Navigation runs on the dialog's own thread through a short-lived `WH_CALLWNDPROC` hook: it types the folder path into the file-name box and sends `IDOK`, which every version of the dialog supports, then restores the original file name.

**Limitations:** elevated programs can't see a normal user's Explorer windows (only recent folders are shown). Custom-drawn dialogs (some Java/Qt apps) aren't supported. In a folder picker, clicking selects the folder and closes the dialog.
