# INSTALLING DEPENDENCIES: node_modules + emsdk

This guide covers re-downloading the two big dependency folders from scratch
(if you deleted them, moved the repo to a new machine, or want a clean setup).

> Current versions on this machine (keep these if you reinstall):
> - **Emscripten: 6.0.6** (emsdk bundles its own Node 24.19.0)
> - **WSL Node: v22.22.1 / npm 9.2.0** (for MasterServer)
> - **Windows Node: v24.18.0 / npm 11.16.0** (only used for quick WS tests)

---

## 1. node_modules (MasterServer)

The game server itself is plain C — no `npm install` needed for it.
Only `MasterServer/` is a Node.js project. Its dependencies are declared in
`MasterServer/package.json`:

- `cors`, `dotenv`, `express`, `express-ws`, `ws`

### Reinstall steps (in WSL)

```bash
cd /mnt/d/Roff.io/biggRoff.ioV2/MasterServer

# optional: wipe the old folder first
rm -rf node_modules package-lock.json

# reinstall exactly what package.json declares
npm install

# verify
ls node_modules | head
node -e "require('express'); require('ws'); console.log('deps OK')"
```

That's it — `npm install` recreates `node_modules/` from `package.json`.
Keep `package.json` + `package-lock.json` in backup; `node_modules/` itself
never needs backup (it is ~100% regenerable).

### Windows-side `ws` module (optional)

Some quick connection tests in this guide use `D:/Roff.io/node_modules/ws`.
That folder is NOT part of the game. If it is missing, recreate it with:

```powershell
mkdir D:\Roff.io\node_test; cd D:\Roff.io\node_test
npm init -y
npm install ws
```

then point test commands at `D:/Roff.io/node_test/node_modules/ws`.

---

## 2. emsdk (Emscripten SDK, for building the web client)

The repo already bundles emsdk at `emsdk/` (Emscripten **6.0.6**).
Only re-download it if that folder is deleted or broken.

### Option A — Fresh install (recommended, matches repo version)

Run in **WSL** (or Git Bash / Linux):

```bash
# 1. clone emsdk somewhere (example: /opt/emsdk or ~/emsdk)
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk

# 2. download + install Emscripten 6.0.6 (same as this repo uses)
./emsdk install 6.0.6

# 3. activate it
./emsdk activate 6.0.6

# 4. load it into the current shell
source ./emsdk_env.sh

# 5. verify
emcc --version
# must print: emcc (Emscripten ...) 6.0.6 ...
```

### Option B — Point the repo at your new emsdk

The build scripts expect emsdk at `<repo>/emsdk/upstream/emscripten`.
Either copy your fresh install over it, or edit the `PATH` line in
`HuongDan/reset-all.sh` (and section 4 of `README.md`) from:

```bash
export PATH="$ROOT/emsdk/upstream/emscripten:/usr/bin:/bin"
```

to the new location, e.g.:

```bash
export PATH="$HOME/emsdk/upstream/emscripten:/usr/bin:/bin"
# plus, first time only:
source "$HOME/emsdk/emsdk_env.sh"
```

### Verify the client still builds

```bash
export PATH=/mnt/d/Roff.io/biggRoff.ioV2/emsdk/upstream/emscripten:/usr/bin:/bin
cd /mnt/d/Roff.io/biggRoff.ioV2/Client/build
make -j4 rrolf-client
# must end with: [100%] Built target rrolf-client
```

---

## 3. Quick checklist after reinstalling either one

```bash
# MasterServer deps present?
ls /mnt/d/Roff.io/biggRoff.ioV2/MasterServer/node_modules > /dev/null && echo "node_modules OK"

# emcc works?
export PATH=/mnt/d/Roff.io/biggRoff.ioV2/emsdk/upstream/emscripten:/usr/bin:/bin
emcc --version | head -1

# full game still starts?
bash /mnt/d/Roff.io/biggRoff.ioV2/start-all.sh
```

## 4. What does NOT need downloading

| Folder | What it is | Regenerate with |
|---|---|---|
| `Server/build/` | game server binaries | `reset-all.sh` (cmake + make) |
| `Client/build/` | web client `.js`/`.wasm` | `reset-all.sh` (emcc via emsdk) |
| `MasterServer/node_modules/` | npm packages | `npm install` (this file, section 1) |
| `emsdk/` | compiler toolchain | fresh clone (this file, section 2) |
| `MasterServer/database.json` | player accounts — **NEVER delete**, back it up | — |
