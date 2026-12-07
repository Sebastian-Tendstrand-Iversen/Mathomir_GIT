# Safety Fixes and Expression.cpp Split Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Stop Math-o-mir losing work or running things unasked, then split `Expression.cpp` into files by job.

**Architecture:** New safety logic goes in one header with no MFC dependency, so it can be tested alone. The split moves whole functions without editing them.

**Tech Stack:** C++, MFC, Visual Studio 2022 Build Tools, `build.bat`

**Spec:** this document (agreed in conversation on 2026-12-07)

## Approaches considered

| Approach | Trade-off | Choice |
|---|---|---|
| Fix bugs, then move code between files | Small risk, structure stays tangled | Picked |
| Separate responsibilities into new classes now | Real modularity, but no tests to catch breakage | Later |
| Rewrite | Loses behaviour recorded only in the code | Rejected |

## Global Constraints

- Branch `safety-and-split`, created from `local-build`. One commit per task. No push.
- Several sources are not UTF-8 and use CRLF. Edit them with byte-preserving commands; do not re-encode.
- `.mom` file format does not change.
- `build.bat` must succeed after every task.
- Non-goals: other unsafe string calls, `MathomirView.cpp`, `PopupMenu.cpp`, display scaling, MathML.

---

### Task 1: Saving cannot silently lose work

**Files:** Create `Mathomir/FileSafety.h`, `tests/test_filesafety.cpp`, `tests/run.bat`. Modify `Mathomir/MathomirDoc.cpp`.

**Interfaces:** Produces `inline bool WriteFileSafely(const char* path, const void* data, size_t len)`: writes `<path>.tmp`, checks write and close, then replaces `path` with `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING)`. On failure returns false, removes the temp file and leaves `path` untouched.

- [ ] **Test:** `tests/run.bat` compiles and runs `assert`s: new file is written; existing file is replaced; with `path` held open without sharing, returns false, old content survives and no `.tmp` remains. Run, expect compile failure.
- [ ] **Implement:**
  - `SaveMOMFile` uses `WriteFileSafely` and returns 0, with the existing "Cannot create file!" message, on failure.
  - `OnFileSaveAs` changes path, title and modified flag only if the save returned 1.
  - `SaveModified`, on "Yes": view-only files (`TheFileType=='v'`) go to Save As; return `!IsModified()`, so a cancelled or failed save keeps the document open.
- [ ] **Run and commit:** tests pass, build succeeds. Commit `Fix lost work on cancelled or failed save`.

### Task 2: Links cannot run things unasked

**Files:** Modify `Mathomir/FileSafety.h`, `tests/test_filesafety.cpp`, `Mathomir/MainFrm.cpp` (`ExecuteLink`).

**Interfaces:** Produces `inline bool IsWebLink(const char* target)`: true only for a case-insensitive prefix `http://`, `https://` or `mailto:`.

- [ ] **Test:** true for `https://a.no`, `HTTP://a.no`, `mailto:a@b.no`; false for `calc.exe`, `C:\x.bat`, `\\host\share\x.exe`, `file:///C:/x.exe`, ` https://a.no`, empty string.
- [ ] **Implement:** jumping to a label inside the document is unchanged. Otherwise a web link opens directly; anything else shows a Yes/No box with the full target, default No.
- [ ] **Run and commit:** tests pass, build succeeds. Commit `Ask before opening non-web links`.

### Task 3: Parser buffer overrun

**Files:** Modify `Mathomir/Expression.cpp` (`XML_input`, the `col_sep` and `row_sep` branches).

- [ ] **Implement:** both `char attrib[24]` become `char attrib[48]`, matching the 48-byte cap in `XML_read_attribute`. All other callers already have 48 or more.
- [ ] **Run and commit:** build succeeds. Commit `Fix attribute buffer overrun when loading files`.

### Task 4: Split Expression.cpp

**Files:** Create `Mathomir/ExpressionInternal.h` (includes and `extern` declarations the pieces share), `ExpressionCompute.cpp`, `ExpressionKeyboard.cpp`, `ExpressionLayout.cpp`, `ExpressionFile.cpp`. Modify `Expression.cpp`, `Mathomir.vcproj` (list the new files).

| File | Functions moved (current order in `Expression.cpp`) |
|---|---|
| `ExpressionLayout.cpp` | `CalculateSize` to `PaintParentheses`; `PaintHorizontalParentheses`; `PaintDecoration` |
| `ExpressionKeyboard.cpp` | `KeyboardStart` to `Autocomplete`; `KeyboardFindEntryPos`; `KeyboardInsertNewEquation`; `KeyboardStartAt`; `GetKeyboardCursorPos` |
| `ExpressionFile.cpp` | `XML_output` to `CalcChecksum` |
| `ExpressionCompute.cpp` | `GetDefaultElementType` to end of file |

Free functions, macros and `#pragma` lines move with the functions that use them. Global variables are defined once and declared in the header.

- [ ] **Implement:** move without editing any function body.
- [ ] **Verify:** a throwaway script confirms every non-blank line of the old `Expression.cpp` occurs at least as often across the new files. Build succeeds.
- [ ] **Commit** `Split Expression.cpp by responsibility`.

---

## Manual check (by the user, after all tasks)

1. New document, type, close, "Yes", cancel the dialog: the document stays open.
2. Open `build\Example.mom`, save under a new name, reopen: it looks the same.
3. Type equations, draw, plot a function, run a computation.
