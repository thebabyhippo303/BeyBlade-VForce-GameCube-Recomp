# Lift profiles (`GBTE70` + `menu.rel` + `battle.rel`)

Beyblade VForce: Super Tournament Battle (USA, `GBTE70`) lifts `main.dol` (`2,345` guest functions) together
with `menu.rel` (`rel5_`, module 5 at `0x8040BC40`, `533` guest functions) and `battle.rel` (`rel4_`, module 4
at `0x8040BC40`, `377` guest functions) into a single native module using the public
[Nimbus Lifter](https://github.com/thebabyhippo303/Nimbus-Lifter) (`70c9e2c`).

- **Linux x86-64:** `scripts/make_core.sh /path/to/GBTE70.iso` -> `../work/GBTE70/ppc/native/GBTE70.so`
- **Windows 11 x64:** `powershell -ExecutionPolicy Bypass -File scripts\make_core.ps1 C:\path\to\GBTE70.iso` (or **Set up…** in the launcher) -> `..\work\GBTE70\ppc\native\GBTE70.dll`
- **Android arm64:** `ANDROID_NDK=/path/to/android-ndk-r29 android/make_core.sh /path/to/GBTE70.iso` -> `../work/GBTE70/android-core/GBTE70.so`
