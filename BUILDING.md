# Build and verification

Requires Windows x64, Python 3, and a MinGW-compatible Clang on PATH. The tested toolchain is llvm-mingw (UCRT).

```powershell
python -m pip install -r requirements-dev.txt
python build.py
python verify_native.py
python verify_loader.py
python package.py
```

`build.py` compiles the DLL and isolated fixture executables, then runs 17 native checks. `verify_native.py` checks exports/imports and rejects unsupported fixture hosts. It does not launch the game. The eight Lua fixtures check the one-shot loader and errors. These checks do not establish VR exit behavior.

The DLL exposes a zero-result Lua C function without importing Lua or UE4SS APIs. It changes only the fingerprinted `ph.Cloth.Status` exit callback to return immediately. No trampoline, thread, gameplay hook, or helper callback runs during shutdown.

Packaging uses an explicit file list and checks every ZIP entry. The prebuilt DLL is included. Generated builds, reports, runtime status, and release archives are ignored by Git. No game assets, cache, logs, or crash dumps are distributed.

Offsets and the full executable hash are specific to the supported Playtest build. Review all fingerprints before supporting a different build.
