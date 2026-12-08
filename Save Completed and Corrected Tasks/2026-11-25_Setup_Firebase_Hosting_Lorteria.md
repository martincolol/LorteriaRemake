# Report: Firebase Hosting Setup & Initial Deployment (`lorteria-game`)

- **Date:** 2026-11-25
- **Task:** Configure Firebase Hosting for Lorteria / Roff.io V2 static web client (`Client/public`) and deploy to Firebase Hosting.

## Actions Performed
1. **Verified Firebase Authentication:**
   - Confirmed logged-in account via `firebase login:list`: `nguyenkiet13092007@gmail.com`.
2. **Created Firebase Project:**
   - Executed `firebase projects:create lorteria-game --display-name "Lorteria"`.
   - Project ID: `lorteria-game`
   - Project Name: `Lorteria`
3. **Created Firebase Configuration Files:**
   - [firebase.json](file:///d:/Roff.io/biggRoff.ioV2/firebase.json): Configured `hosting.public` to `Client/public`, `Content-Type: application/wasm` and immutable cache headers for `**/*.wasm` and `**/*.js`, and `no-cache` for `index.html`.
   - [.firebaserc](file:///d:/Roff.io/biggRoff.ioV2/.firebaserc): Linked default project to `lorteria-game`.
4. **Deployed to Firebase Hosting:**
   - Executed `firebase deploy --only hosting --project lorteria-game`.
   - Uploaded all 4 files in `Client/public` (`index.html`, `logo.png`, `rrolf-client.js`, `rrolf-client.wasm`).

## Verification Evidence
- `firebase projects:create lorteria-game --display-name "Lorteria"`: Exited with code `0` (`=== Your Firebase project is ready! ===`).
- `firebase deploy --only hosting --project lorteria-game`: Exited with code `0`:
  - `hosting[lorteria-game]: found 4 files in Client/public`
  - `+  hosting[lorteria-game]: file upload complete`
  - `+  hosting[lorteria-game]: version finalized`
  - `+  hosting[lorteria-game]: release complete`
  - `+  Deploy complete!`
- **Hosting URL:** https://lorteria-game.web.app
- **Firebase Console:** https://console.firebase.google.com/project/lorteria-game/overview
