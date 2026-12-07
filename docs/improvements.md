# Potential improvements

Noted while working on the code. Found by reading unless stated otherwise; none are reproduced.

## Data safety

- `SaveMOMFile` wraps each object in `catch(...)` that ignores the error. No way to trigger it was found: the code has no `throw`, and crashes are not caught there.
- Saving skips objects whose Y position is outside -10000 to 2000000. This looks like a sanity limit that normal use does not reach.
- `OpenMOMFile` does not check how much `fread` returned.
- Saving replaces the file, so custom permissions or attributes on the old file are not kept (`ReplaceFile` would keep them).

## Security and robustness

- Hundreds of unchecked `strcpy`, `strcat` and `sprintf` calls remain.
- The "Cannot open file!" message appends the full path to a 280-byte buffer (`OpenMOMFile`).
- `OnOpenDocument` writes into its `const` path argument with `strcpy`.
- Copying to the clipboard copies the whole allocated buffer, including uninitialised bytes past the content.

## Users

- No signed download or release.
- No display-scaling support; probably blurry on scaled screens.
- MathML export is commented out.
- No SVG or PDF export.
- The in-app website and e-mail links point to the original author.
- The installer needs administrator rights; a portable zip would not.

## Contributors

- No smoke test launches the program: a crash when opening a file from the command line (or by double-click) went unnoticed.
- `Mathomir.cpp` is UTF-16, unlike the other sources, so many tools cannot search or diff it.

- No automatic build or release on GitHub.
- Tests cover only `FileSafety.h`; a test that opens and re-saves `.mom` files would protect the most.
- `KeyboardKeyHit` is about 5,500 lines.
- Many shared globals in `Mathomir.h`; element data packed into `Data1`, `Data2`, `Data3`.
- Some sources are not UTF-8.
- `Mathomir.suo`, `Mathomir.aps` and `res/mom_help.GID` are generated files tracked in git.
- User documentation is partly in binary `.doc` files.
- No contributor guide.
- The old `.vcproj` and `build.bat` both list build settings; one should be the source of truth.

## Noted during the safety fixes

- Link targets are first matched loosely against headings and labels; only `http:` is excluded, so an `https:` link could jump inside the document instead of opening.
- The new link confirmation text is not translatable (`Language_d.csv`).
- Loading a `.mom` file has no automated test, so the parser fix is verified by build only.
- Links without a scheme (`www.example.com`) and links to a label that no longer exists now show the "may run a program" prompt; the wording could distinguish them.
- Saving now needs to replace the file, so a sync or antivirus tool holding it open can make a save fail (with a message; the old file is kept).

## Noted during the split

- `ExpressionCompute.cpp` (12,000 lines) and `ExpressionKeyboard.cpp` (8,000) are still large.
- The new files still share globals through `ExpressionInternal.h` and `Mathomir.h`; making the calculator its own class is the next real step.
- The `.vcproj` change and the `PROFILE_ON` code path have not been built.
