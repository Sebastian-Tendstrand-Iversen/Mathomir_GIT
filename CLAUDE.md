# Math-o-mir

A maintained continuation of Danijel Gorupec's Math-o-mir (MIT), a Windows math notepad in C++/MFC.
Priority is daily use and improvement; public release and signing are not goals yet.

## Commands

| Task | PowerShell |
|---|---|
| Build `build\Mathomir.exe` | `.\build.bat` |
| Unit tests | `.\tests\run.bat` |

GitHub Actions builds and tests pushes to `init` (the main branch). A `v*` tag creates a release.

## Gotchas

- `Mathomir\Mathomir.cpp` is UTF-16. Several other sources are legacy single-byte with CRLF. Edit them byte-preserving; do not re-encode.
- `build.bat` compiles every `Mathomir\*.cpp`. The old `Mathomir.vcproj` also lists files.
- `CExpression` is split over `Expression*.cpp`; shared declarations are in `ExpressionInternal.h`.
- Opening a file from the command line (or by double-click) takes a different startup path from the Open menu. Check both.
- `build\` is disposable and ignored by git. Do not keep documents there.
- `upstream` is the abandoned original. Work goes to `origin`; pass `--repo` to `gh`.

## Notes

Record potential improvements noticed while working in `docs/improvements.md`.
