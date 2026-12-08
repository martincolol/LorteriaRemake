# Report: Fix `npm install -g firebase-tools` ENOENT Error & Install on Drive D

- **Date:** 2026-11-25
- **Task:** Diagnose and resolve `npm error enoent spawn C:\Users\admin\.local\bin ENOENT` when running `npm install -g firebase-tools`, and configure npm global installation on drive `D:`.

## Root Cause
1. The system environment variable `ComSpec` (`Machine` scope) was misconfigured to `C:\Users\admin\.local\bin` (a directory instead of `C:\WINDOWS\system32\cmd.exe`).
2. When `npm` attempted to spawn a shell for package lifecycle scripts (e.g., `protobufjs`), Node.js used `ComSpec` and failed with `ENOENT` (`errno -4058`).

## Actions Performed
1. **Fixed `ComSpec`:** Set User-level `ComSpec` environment variable to `C:\WINDOWS\system32\cmd.exe` so all user terminals and npm commands use the valid Windows command processor.
2. **Configured `npm` on Drive D:**
   - Created `D:\npm-global` and `D:\npm-cache`.
   - Set `npm config set prefix "D:\npm-global"`.
   - Set `npm config set cache "D:\npm-cache"`.
   - Appended `D:\npm-global` to the User `Path` environment variable.
3. **Installed `firebase-tools` on Drive D:**
   - Executed `npm install -g firebase-tools` (added 627 packages cleanly into `D:\npm-global`).
   - Cleaned up leftover `firebase` shims and partial `firebase-tools` files from `C:\Users\admin\AppData\Roaming\npm`.

## Verification Evidence
- `npm install -g firebase-tools`: Exited with code `0`, `added 627 packages in 1m`.
- `firebase --version`: `15.37.0`.
- `where.exe firebase`: Resolves exclusively to `D:\npm-global\firebase` and `D:\npm-global\firebase.cmd`.
- `npm config get prefix`: `D:\npm-global`.
- `npm config get cache`: `D:\npm-cache`.
