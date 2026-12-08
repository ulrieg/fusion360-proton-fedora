# Drawings

**+ → New Drawing** needs two workarounds. The launcher applies both automatically.

## 1. Endless spinner

**Cause:** Fusion Drawings runs a separate AutoCAD engine (`AcCoreConsole.exe`) that talks to
Fusion through Autodesk's IPC library `AcIpc_2_x64.dll`. When the library finds
`wine_get_version` in `ntdll`, it switches to a "Wine mode" (FIFO pipes in `/tmp/AcIpc_Fifo`).
In that mode it handles the engine's *channel created* message directly on its IPC thread.
On Windows the same message is posted to Fusion's main thread. Fusion waits for that post
before it continues, so in Wine mode it waits forever.

**Fix:** wine-staging's `HideWineExports` setting, which GE-Proton includes. It hides
`wine_get_version`, so AcIpc uses its normal Windows path. The launcher sets it once per prefix:

```bash
wine reg add 'HKCU\Software\Wine' /v HideWineExports /d Y /f
```

**Check:** after New Drawing, `/tmp/AcIpc_Fifo` is missing or empty.

## 2. Drawing opens, then closes

**Cause:** the engine draws with DirectX 12. Under vkd3d-proton on NVIDIA, some of its textures
fail with `Failed to create Vulkan image, vr -11` (`VK_ERROR_FORMAT_NOT_SUPPORTED`). The
engine doesn't check for the failure: it crashes in `acaddm18.hdi` (access violation), and
Fusion closes the drawing.

**Fix:** `VKD3D_FEATURE_LEVEL=11_0` (set by the launcher). With D3D12 capped at feature level
11_0, the engine uses its DirectX 11 renderer (`OGSDeviceDx11.dll`, through DXVK). Fusion
itself draws with OpenGL, so it isn't affected.

**Check:** `PROTON_LOG=1 fusion360` loads `OGSDeviceDx11.dll` from `FusionDocAcad`, and the
log has no `Failed to create Vulkan image` lines.

## Drawbacks

### HideWineExports: Fusion no longer knows it runs on Wine

Some Autodesk code checks for Wine and changes its behaviour when it finds it. AcIpc's "Wine
mode" is one example, and Fusion itself contains Wine-specific code (such as path handling
between Windows and Linux paths). The setting applies to the **whole prefix**, so all of that
code now behaves as it would on Windows:

- Drawings work, because that's what the fix is for.
- Any other Wine workaround Autodesk built in is switched off too. Nothing has broken so far,
  but a problem with **file paths, file dialogs, or opening and saving local files** could be
  caused by this setting.
- A future Fusion update could start relying on its Wine mode (for example, if Autodesk fixes
  the bug above). Then this setting would be the thing to remove.

### VKD3D_FEATURE_LEVEL=11_0: DirectX 12 is capped for everything in the prefix

- The drawing engine renders with DirectX 11 (through DXVK) instead of DirectX 12. That's fine
  for drawing sheets, but it may be slower on very large drawings.
- Any other part of Fusion that would use DirectX 12 gets at most feature level 11_0. The 3D
  viewport uses OpenGL (forced by the launcher), so it isn't affected. If you switch Fusion's
  graphics driver away from OpenGL, keep this cap in mind.

## Undo

- **HideWineExports:** comment out `hide_wine_exports` in `bin/fusion360`, then run
  `wine reg delete 'HKCU\Software\Wine' /v HideWineExports /f`. `wine` here means GE-Proton's
  `files/bin/wine`, with `WINEPREFIX=<prefix>/pfx`.
- **Feature level:** `VKD3D_FEATURE_LEVEL=12_1 fusion360` restores the default for one run.

Both fixes are workarounds. The real fixes belong to Autodesk (AcIpc's Wine mode) and to
vkd3d-proton or the engine (the failing texture, and the engine not checking for it).
