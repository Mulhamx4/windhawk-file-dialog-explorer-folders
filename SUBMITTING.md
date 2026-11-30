# نشر الإضافة في متجر Windhawk

المتجر هو المستودع [ramensoftware/windhawk-mods](https://github.com/ramensoftware/windhawk-mods). تُرسل الإضافة له كـ Pull Request.

## الشروط
- الطلب (PR) يحتوي على ملف **واحد فقط**: `mods/file-dialog-explorer-folders.wh.cpp`.
- قيمة `@github` في الملف (`https://github.com/Mulhamx4`) يجب أن تطابق الحساب الذي يرسل الطلب.
- أي تحديث لاحق يجب أن يرفع رقم `@version`، مثلاً من `1.0` إلى `1.1`، ورسالة الـ commit تصف التغييرات لأنها تظهر في سجل التغييرات.
- **جرّب الإضافة أولاً** حسب [TESTING.md](TESTING.md). المراجعون يرفضون الإضافات التي تسبب انهيارات.

## الخطوات (بأوامر gh على جهازك)

```bash
gh repo fork ramensoftware/windhawk-mods --clone
```

```bash
cd windhawk-mods
```

```bash
git checkout -b file-dialog-explorer-folders
```

```bash
cp ../windhawk-file-dialog-explorer-folders/mods/file-dialog-explorer-folders.wh.cpp mods/
```

```bash
git add mods/file-dialog-explorer-folders.wh.cpp
```

```bash
git commit -m "Explorer Folders in File Dialogs 1.0" -m "Initial release: shows the folders open in File Explorer next to Open/Save dialogs."
```

```bash
git push -u origin file-dialog-explorer-folders
```

```bash
gh pr create --repo ramensoftware/windhawk-mods --title "Add Explorer Folders in File Dialogs" --body "Shows the folders currently open in File Explorer next to every Open/Save dialog, so you can jump to them with one click. Source and tests: https://github.com/Mulhamx4/windhawk-file-dialog-explorer-folders"
```

## بعد فتح الطلب
1. اكتب تعليقاً في الطلب: `/ai-review`. يطلب هذا مراجعة آلية، وتأخذ عادة 20–30 دقيقة.
2. عالج الملاحظات ثم ادفع التعديلات لنفس الفرع.
3. عندما تنتهي اكتب `/ready-for-reviewer`. إن تركت ملاحظة بدون تعديل، اذكر السبب باختصار في نفس التعليق.
4. يراجع أحد المشرفين الطلب. إن طلب تعديلات، يرجع الطلب لك.
