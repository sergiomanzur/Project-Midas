# Changelog

## 1.2.1

### Fixed (Android `arm64-v8a` Stability & 1:1 PC Parity)
- **Guard combat crash (`chraction.c`)**: Fixed 32-bit `(s32)` pointer truncation in `chrlvInitActAttack()` (and guard hit reactions / left-right weapon animation checks) that truncated high `libmain.so` ASLR addresses on 64-bit Android and caused a `SIGSEGV` in `modelSetAnimation2()` when engaging guards (e.g., shooting the first guard in Facility).
- **Facility / HUD ammo icon crash (`gunfire.c`)**: Widened `portAmmoIconPtr()` from `u32` to `struct sImageTableEntry *` across all HUD and watch ammo callers, fixing `SIGSEGV` and `Bad texture format in tile 0` crashes immediately after loading into gameplay. Also fixed 64-bit melee/knife keyframe pointers and `portDrawTargetPlus()` stack pointer width.
- **Third-person camera stage transition crash (`thirdperson.c`, `lv.c`)**: Added `thirdPersonReset()` invoked from `lvlReset()` so solo third-person body state (`g_tpSpBodyLive`) is cleanly reset between missions, along with null guards on `g_CurrentPlayer` / `prop`.
- **Stage-reload texture corruption on Android Clang (`oddtextures.c`, `image_bank.c`)**: Replaced the fragile `hi - lo` global address-span snapshot in `texReset()` (which broke under Android Clang's `-fdata-sections` symbol reordering) with explicit per-symbol snapshot/restore via `portOddTexturesReset()`.
- **Full 316-TU 64-bit pointer & prototype audit**: Eliminated all remaining `libmain.so` / stack / heap pointer truncations, missing return values (`front.c`), and implicit pointer/float declarations across 56 files covering menus, watch/MP scoreboards (`front.c`, `options.c`, `mpmenu.c`), models (`model.c`, `chr_b.c`, `propobj.c`), Co-Op watch (`bondview2.c`), monitor microcode (`othermodemicrocode.c`), animations (`initactorpropstuff.c`, `animdata.c`), textures (`image.c`, `port_textures.c`), and audio (`music.c`, `audi.c`, `libultra/audio`).
- **120 Hz Android background/resume black screen (`video_thread.c`, `gfx_sdl3.cpp`)**: Fixed `EGL_BAD_SURFACE` when pressing Home or switching apps on high-refresh Android devices by parking the async render thread (`ge-render`) back onto the main thread before SDL3's `android_egl_context_backup()` and re-handing the restored GLES context on resume.
- **Verification**: Passed a 125-run real-device playtest on Retroid Pocket 6 (`arm64-v8a`, Android 13, 120 Hz) covering all 20 campaign missions in both 1P and 3P across all 5 difficulty presets, all 14 N64 recorded combat demos, 21 weapons/gadgets + cheats, all 13 multiplayer arenas and 11 scenarios with 2–8 live Simulants, 2P–4P Co-Op, all menus, touch input, stage reloads, and 3x Home/Resume cycles with 0 crashes and 0 fatal/EGL/audit errors — alongside clean Windows x64 parity builds.

## 1.2.0

### New (Upstream 1.1.0 Merge + 1:1 PC & Android Parity)
- Merged **upstream Project Midas 1.1.0** (`SDL3 3.4.18`, 64-bit architecture, 2–4 player Co-Op campaign, King of the Hill, Pad Intentions, Capture the Flag, Swop'n'Pop, 4-team support, Mirrored arenas, expanded character/head picker, Vulkan/HDR on PC, HD Font, gyro aiming, rumble, Fixes page, and `Data/Saves/midas.sav` save migration).
- Maintained full **1:1 PC & Android parity** for custom fork features: **Simulants** (multiplayer AI bots, `mp_bots` / `mp_bot_difficulty`, automatically disabled in Co-Op) and **Third-Person Camera** (`camera_view`: Close / Shoulder / Far across Solo and Multiplayer).
- **Universal Android Release APK** (`1.2.0-android`, `versionCode 9`): Ships `arm64-v8a` (16 KB ELF page-aligned for Android 15+) and `armeabi-v7a` in a single package with SDL3 3.4.18, GLES 3.0, AAudio, reversible DSO tag bridge, and the virtual touch controls overlay.

## 1.1.0

### Before you update
- The game is now 64-bit and uses SDL3. Unpack it into a new folder.
- Your old save is imported the first time you start. The old file is kept, but new progress is saved to `Data/Saves/midas.sav`.

### New: Multiplayer
- Added King of the Hill, Pad Intentions, Capture the Flag and Swop'n'Pop.
- Added up to four teams, with Green and Gold.
- Added mirrored versions of every arena.
- Added a Random Arenas page to choose which arenas Random can pick.
- Added a Music page to choose the multiplayer music.
- Added a head picker on character select.
- Added a Cheats page with the solo cheats.
- Added names above players and radar height arrows.

### New: Everything else
- Added Co-Op: play the solo missions with 2 to 4 players in split screen.
- Added more split-screen layouts, and a separate window for each player.
- Added gyro aiming, touchpad support, adjustable rumble and controller lights.
- Added Vulkan rendering and HDR.
- Added License to Kill and Dark LTK difficulty options.
- Added Cheat Hints, Skip Intro, Cutscene Actions, More Guard Heads and More Bullet Holes.
- Added Mouse Acceleration and an outer deadzone setting.
- Added HD Font: use your own font files for the game's text.
- Added best times to the hundredth of a second.
- Added Random Blood for the Paintball cheat (thanks Nyxem64).

### Fixed
- Fixed guards thinking too often at high frame rates, which made them harder than on the N64.
- Fixed grenades sliding the wrong distance at high frame rates.
- Fixed see-through surfaces such as foliage drawing in the wrong order.
- Fixed Jungle ignoring its special room visibility settings.
- Fixed the wrong animation when strafing with two guns.
- Fixed driving the tank with a keyboard while an N64 controller is player 1.
- Fixed W, A, S and D in menus while an N64 controller is player 1.
- Fixed the watch's abort choice ignoring the keyboard's watch keys.
- Fixed a new controller getting the previous controller's layout.
- Fixed the sound playing too fast or too slow on some sound devices. The game now corrects it by itself.
- Fixed a crash when a texture could not be loaded.
- Added a Fixes page: Shoot-Through Fix now covers guards, Trevelyan no longer floats at the end of Cradle (thanks Wreck), and killing Xenia on Train gives the longer timer.

## 1.0.2b

### New
- Added a Weapon FOV option to keep the gun at its normal size at any FOV.
- Added a HUD Scale option.
- Added an Armor Pickup HUD option.
- Added a Setting Help box that explains the selected option.
- Added an FPS counter option.
- Added an option to mute audio when the window isn't focused.
- Added an option to keep controllers working when the window isn't focused.
- Added an option to stop Aim + Down from crouching.
- Added look up/down settings for mouse and keyboard.
- Added bindable watch up/down keys.
- Added Fast Pause for a faster watch.
- Added support for Project64 save files.

### Fixed
- Fixed auto aim not centring when pressing aim.
- Fixed the Dam truck getting stuck.
- Fixed Bond getting stuck on guards and objects at high frame rates.
- Fixed crackling and uneven gunfire audio (thanks JayBeest).
- Fixed audio not starting on some systems.
- Fixed the crosshair moving in big steps.
- Fixed aim and sniper zoom stuttering at high frame rates.
- Fixed debris, glass and screen animations stuttering at high frame rates.
- Fixed the Wide HUD drifting.
- Fixed Classic Mode on the end credits.
- Fixed Classic Mode N64 AA turning off other Classic Mode parts.
- Fixed level scripts not starting after skipping the intro swirl.
- Fixed the watch inventory skipping items with keys or the D-pad.
- Fixed zoom and lean controls with N64-style pads (thanks JayBeest).
- Fixed target time cheats not saving with Unlock All.
- Fixed building with GCC 15 (thanks Paul Grandperrin).
- Fixed high memory use at startup.
