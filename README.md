<div align="center">

<img src="releases/v1.6.0/press-kit/01-cover.png" alt="KMRP 1.6 - KOTOR Modern Restoration Patch" width="100%">

# KMRP - KOTOR Modern Restoration Patch

**A resolution-aware interface patch for *Star Wars: Knights of the Old Republic* (2003).**

Vanilla KOTOR draws its interface at a fixed pixel size. On a modern display the
menus still work, but the text is tiny, list rows overlap once anything is
enlarged, and several layouts were only ever authored for 640×480. KMRP fixes
that in the engine itself rather than by swapping artwork: the menus are laid out
for the size as the game runs, at the 66 resolutions built in, from 800×600 to
15360×8640, and at any other size from 4:3 to 32:9. The resolution is chosen in the game, with no reinstall.

[Features](#features) · [Install](#install) · [What it fixes](#what-it-fixes) · [How it works](#how-it-works) · [Build from source](#build-from-source) · [Headless Mode](#headless-mode) · [KPM Integration](#kpm-integration) · [Documentation](#documentation) · [Media coverage](#community-and-media-coverage) · [Licence](#licence-and-attribution)

</div>

---

## Features

Everything KMRP changes compared with the game as it comes from Steam or GOG, by
release. First the 1.5 releases, 1.5.0 and its hotfix 1.5.1 together (a fix that came
with 1.5.1 says so); then what 1.6 adds and changes, under [New in 1.6](#new-in-16),
which is the current release. Where 1.6 replaced something of 1.5, such as the
controller's buttons, the 1.6 list says so. The same list as a before-and-after comparison
is in [docs/features.md](docs/features.md), and with how each item is done in
[docs/features-technical.md](docs/features-technical.md). KMRP changes how the game
looks, fits and controls. It does not change the story, the quests or the balance;
the one change to content is the optional map note fix. The list is the Windows
version's; what differs on the Mac is at its end.

**Resolution and screen**

- The game starts at your display's current resolution. Nothing to choose, no
  widescreen tool to install.
- The game's own Screen Resolution setting lists every resolution your display
  supports, each once, and you switch between them in the game: at once, with no
  restart and no patching again.
- Connect another display and its resolutions appear on their own. If it cannot show
  the resolution you last used, the game starts at that display's own.
- Every shape from 4:3 to 32:9, from 800x600 up to 8K and beyond: 66 common
  resolutions have menus built for them, and any other size gets menus fitted to it.
- The game is shown at its true size whatever Windows display scaling is set to.
- The mouse stays inside the game in fullscreen on a PC with several monitors.

**Text and menus**

- Text grows with the resolution and is drawn sharp for it, not enlarged from a
  small picture.
- A translation's fonts are drawn at the interface's size, with every letter, instead
  of with letters missing and then tiny (1.5.1; Polish tried).
- Inventory, shop, equipment, quest and other lists have rows and icons sized to
  match the text, each row sitting neatly in its box.
- Item stack numbers stay on their icons.
- Descriptions stay inside their box and clear of the scrollbar, and no longer begin
  with an empty line.
- List rows keep their size instead of growing each time a list is refreshed.
- Message, tutorial and confirmation boxes grow to fit what they say, the "Journal
  Entry Added" and "Items Received" notice among them.
- The tick circles on the options screens grow with the screen.
- Short on-screen notices are the right size at 4K, and the Feedback options no
  longer sit on the scrollbar.
- The black bars in conversations fit the screen.

**Map**

- The area map fills its frame, and fog covers the whole of it.
- You click the map marker you see, and markers scale with the screen.
- The small map in the corner follows your character at every resolution.
- About 250 map notes that have sat in the wrong place since 2003 are where they
  belong (optional, on by default; Derslok's work).

**Movies**

- Movies play at the resolution the game is running at: no switch to 640x480, no
  flicker, no minimised game.
- The whole picture is shown on wide screens, with black bars at the sides, instead
  of being zoomed in and cropped.

**Stability**

- The inventory crash on items with long descriptions is fixed.
- The GOG and disc versions may use twice as much memory (Steam's version cannot
  take this change).
- Rare crashes tied to textures, grass and saving are fixed, with the fixes from
  KOTOR Patch Manager.
- Changing the resolution with a save loaded no longer ends the game when a
  controller is connected (1.5.1; seen on SteamOS).
- Lighting, fog, reflections, soft shadows and grass work on modern graphics cards
  (optional, on by default; Synchro's K1 Modern Driver Compatibility).
- On NVIDIA setups where the menus flash white, the installer sets the one driver
  option that prevents it, for this game only, and removes it again on undo.

**Above 60 frames per second**

- High FPS Fix installs D3M0's High FPS Fixes, which repairs the timing and
  animation faults the original has above 60 frames per second. It is on by itself
  where your display runs above 60 Hz and off on a 60 Hz display, and its tile in
  the installer says what your display can do.
- The frame rate is chosen in the game, in the same list as the resolution
  ("3440 x 1440 @ 120 Hz"), including the rates above 85 Hz that the original
  hides. Without High FPS Fix the game is held at 60, as long as V-Sync stays on.

**Sharper artwork**

- Party portraits in high quality (MadDerp).
- Item icons in high quality (JackInTheBox; optional, on by default), each drawn at
  the game's own size in its slot.
- Sharper menu art, and feat, power and skill icons that scale with the screen.

**Controller support** (installed by default, can be left out)

- A pad works in the game and in every menu: Xbox, PlayStation and Switch pads and
  the Steam Deck. The button pictures match the pad in your hands and go away when
  you use the mouse or keyboard; the mouse pointer hides while you use the pad.
- Playing: the left stick moves, as slowly or quickly as you push it, and the right
  stick turns the camera; A talks, opens, uses or attacks; X disengages and Y removes
  the last queued action; a click of the left stick flourishes your weapon; LB and RB
  change target, the left trigger switches party member and the right trigger pauses;
  Start opens the map, Back asks about Solo Mode, and a click of the right stick
  switches free look.
- The action bar: the D-pad picks an action and A uses it; the bar keeps your place,
  so A again repeats it, and B lets go.
- Menus: the D-pad or left stick moves through every screen, and holding a direction
  keeps moving; A selects, B goes back; the triggers switch tabs, shown as arrows
  named for your pad; the right stick scrolls long text. An A picture follows the
  selection, down the main menu, on Yes or No and on the reply you are about to give.
- Screens: a click of the right stick switches the party member on Character,
  Equipment, Inventory and Abilities; X switches between Skills, Powers and Feats; A
  is Level Up and Y is Auto Level Up; in the Journal X shows the quest items, A
  switches between active and completed quests and Y changes the order; in a shop A
  buys or sells and X switches between the two lists; on the options screens D-pad
  left and right change a setting and Y restores the defaults; at the Pazaak table A
  plays the card you picked (1.5.1; before, it ended the turn).
- Conversations, character creation, level-up, shops, containers, saving and
  loading, the options and Pazaak's wager need no mouse. In character creation the
  D-pad picks the portrait, D-pad left and right set attributes and skills, and Y is
  Recommended or Random Name (typing a name of your own needs the keyboard). Notices
  close with A. A or Start skips a movie, and the game comes to the front at start
  so that works without a mouse click.
- A Controller Layout screen under Options, Gameplay shows what every button does.
- Rumble: off, the original Xbox version's (with the rumble BioWare made for the PC
  and never switched on), or an enhanced one that adds lightsabers igniting, humming
  and clashing, blaster recoil, hits taken and explosions. Silent in menus and while
  paused. Mode and strength are set in `kmrp-controller.ini` beside the game.
- Xbox-style HUD while you play with a pad: the action menu at the bottom left, the
  target at the top left, the party at the bottom right, the minimap at the top
  right, with frames drawn sharp for your resolution, a pause notice that shows the
  button that pauses, and a combat-mode line across the top. The PC display is back
  the moment you use the mouse or keyboard, and the Xbox layout can be switched off
  (`Style=PC` in `kmrp-controller.ini`).
- A pad behind PadForge, DS4Windows or another translator, which Windows sees twice,
  moves steadily instead of stuttering, and an Xbox pad on Bluetooth under Linux no
  longer flashes the keyboard HUD when Back is pressed (1.5.1). For a report,
  `kmrp-controller-events.log` lists what the pad did (1.5.1).
- Controller support is a patch of its own and installs without the rest of KMRP.
- It works with other interface and widescreen mods: it puts no file into the
  game's folders, and its button pictures and HUD are placed while the game runs,
  to fit whatever interface is installed. Tried on the unchanged game, with KMRP,
  and beside Scaled Kotor 1.3.1, the widescreen patch by J and Vriff.

**Installing and removing**

- One program: run it, press Start Patching, play. It finds the Steam or GOG game by
  itself and says which version it found, under Proton too (1.5.1).
- The game's main file is not rewritten. Steam's copy stays exactly as Steam
  installed it, and you start the game the way you always do.
- Nothing goes into the `Override` folder and no file of another mod is replaced.
  Tested with the KOTOR 1 Community Patch and KOTOR 1 Restoration, in either order.
- A mod's files in `Override` always win over KMRP's: its load screens, fonts and
  icons are shown even where KMRP has a file of the same name (1.5.1).
- Restore Original undoes everything KMRP did, file by file, under Proton too (1.5.1).
- Nothing is left behind in `%TEMP%`: what a start unpacks there is removed at the
  next start, older folders too (1.5.1).
- Options behind the gear button: controller support, graphics-card compatibility,
  the map note fixes, the HD item icons, High FPS Fix and diagnostic logs. Your
  choices are remembered, and Restore Defaults puts them back.
- An older KMRP is replaced when you patch again, and the installer tells you when a
  newer one is out.
- KOTOR Patch Manager users get KMRP as two patches that sit beside their others,
  and D3M0's High FPS Fixes as a third while High FPS Fix is on. Where KOTOR Patch
  Manager already looks after the game, the installer hands the patches to it.
- Everything the installer does can also be run from the command line.
- KMRP replaces UniWS and other widescreen patchers, High Resolution Menus, a
  separate 4 GB patch, and KOTOR Patch Manager's own 4 GB, texture, grass, save-game
  and Better Movie Playback patches. Do not install those alongside it.

**On the Mac** (new in 1.5: the Steam version, with its own installer, which stays
1.5.0: 1.5.1's faults were not in it)

- The same menus for your resolution, text, lists, icons, popups, map and note
  fixes, conversation bars, crash fix, HD art and all of controller support. The Mac
  game has no controller support at all without KMRP.
- Retina: the game starts at the resolution macOS is set to, and the display's full
  Retina resolution is in the game's list.
- Five options: controller support, the map note fixes, the HD item icons, High FPS
  Fix (KMRP's port of D3M0's patch to the Mac game) and diagnostic logs.
- It builds on FTD's Widescreen Patch and Stray Bug Fixes, which the installer
  brings with it.
- Not on the Mac, because they are fixes for Windows: display scaling, the extra
  memory, the NVIDIA setting, Modern Driver Compatibility, the mouse kept inside the
  game, and the movie fixes.

### New in 1.6

Released on 2026-11-13 for Windows, Linux and macOS
([v1.6.0](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.6.0)).
Much of it was played by the maintainer at 3440x1440 on Windows with an NVIDIA card;
some of it had not been seen in play when it was released, and the
[changelog](CHANGELOG.md) says which, item by item.

**Controller**

- **The original Xbox game's buttons everywhere** (issue 49), replacing 1.5's layout. Its
  White and Black are LB and RB: LB pauses and RB switches party member, the triggers
  change target, X adds what A does to the queue, B disengages when there is nothing to
  let go of, and Y flourishes your weapon when there is nothing to undo. Start opens the
  menus on the screen you used last. In menus RB switches the party member and the
  Journal is the game's own again (Y active or completed, RB the order).
- **Remapping:** every main button can be given to another action on the Controller
  Layout screen, in a table, with Save, Default and a warning for unsaved changes.
- **The Xbox-style HUD's action row is the Xbox manual's six places** (issues 50, 55):
  your own Force powers can be picked with an enemy targeted, and Stealth is in the row
  whenever it would work. One place lights at a time (issue 56). Y, B, X and the D-pad
  work in every fight (issues 87, 88, 90).
- **Pazaak** as on the Xbox: X plays the card you picked, LB flips it, A ends the turn
  and Y stands; the side deck screen is drawn as the Xbox drew it.
- **Swoop racing and the gun turret** (issues 47, 62): the left stick steers and aims; A
  starts, shifts and shoots; the triggers shoot in the turret; Start pauses. At the
  shift point the race shows the pad's button instead of "Space".
- **Button pictures drawn sharp at every size** (issue 68), from vector outlines at the
  size shown, each letter centred on its button; the HUD's frames, the tab arrows and
  the Controller Layout diagram are drawn the same way.
- **Moving:** a quick flick into the stick's corner no longer runs faster or the wrong
  way, a long diagonal no longer spins the character (issue 46), and free look looks up
  and down with the right stick (issue 45). The left stick walks conversation replies
  (issue 58) and moves the selection in character creation.
- **Menus with the pad:** the galaxy map moves planet to planet and its description
  follows (issue 57); saving, character creation, Advanced Graphics and Sound, and the
  Text Size and HUD Size pages work fully with the pad; A on a message box no longer
  clicks the button behind it; the A that skips a movie no longer presses the next
  screen's button.
- **Pad and mouse:** the mouse takes over at once when moved, no longer turns the camera
  while the pad is in use under Proton, and a stray cursor is hidden (issue 85).
- **A Bluetooth DualSense switched off by Steam's idle timer** is found again when it
  comes back (issue 71).
- **The controller patch on its own** gives a GUI mod's screens its button prompts.
  Its settings are in `KMRP\controller.ini`.

**Text, HUD and icon size**

- **Text Size and Font** in Graphics Options (issues 51, 65): four sliders, 50% the
  original size, linked or each on its own. Text too long for its box is drawn at the
  largest size that fits; list rows, icons and the feat and power charts grow with it;
  conversation text uses the bottom bar to the screen's edge. The letterbox bars stay.
- **Fonts:** **HD Font**, the new default, is KMRP's own redraw of the game's font at
  its original sizes and spacing (issue 52), free under the SIL Open Font License, with
  every character of the original. **Original Font** is the game's own, and **Modded
  Font** appears when your `Override` folder holds fonts, which are fitted to the size
  they are drawn at and wrap correctly (issue 63).
- **Icon Size** for feat, Force power and skill icons (issue 80).
- **HUD Size:** each part of each HUD, 25% to 100% (twice the normal size), with a
  preview, for the mouse and keyboard HUD and the Xbox-style HUD.

**Menus laid out live**

- **Live Adaptive Layout:** 73 of the game's 85 menu layouts are laid out as the game
  runs, from the game's file or a mod's, so a GUI mod's screens are no longer forced to
  640x480. A mod's screen already made for your size stays as its author made it.
- **A mod's copy of a file KMRP changes keeps both** (issue 79): tables, pictures, models
  and layouts are merged, and the mod wins where the two disagree.
- **Shops** keep the item list on the screen (issue 61); **the galaxy map** has its
  planets where the game has them and keeps a mod's destinations (issue 67);
  **KOTOR Patch Manager's 32-slot party roster** has a layout (issue 38).
- **Marked Empty Containers** (issue 43): a footlocker or body with nothing left in it
  says "(empty)" (ShaeMyName's mod, on by default, with the author's permission).

**Graphics, movies and Alt-Tab**

- **Every frame drawn offscreen and shown only when finished:** menus no longer flash on
  NVIDIA's "Prefer layered on DXGI Swapchain" (issue 14), so KMRP no longer changes that
  NVIDIA setting and removes the "Prefer native" 1.5 set, and Windows Auto HDR and RTX
  HDR keep working (issue 73). It runs under Proton too (issue 93).
- **K1 Modern Driver Compatibility 2.0.1**, installed as its KOTOR Patch Manager patch, so
  it works under Proton with no launch option (issue 44), and as its author's Windows 7
  and 8 build there. Screens with KMRP's art no longer stall on opening with it.
- **Movies:** no screen reset after a movie; on screens wider than 16:9 a movie plays at
  its 16:9 size in the middle; the startup movies draw with GDI, meant for black movies
  on Windows 7 with an AMD card (issue 48), with `original-movie-mode=1` under
  `[Movies]` in `configs\kmrp.ini` to bring back the 640x480 switch. Keyboard and mouse
  are no longer lost after the startup movies.
- **Alt-Tab in full screen** (issue 96): coming back keeps the game's window, so it no
  longer rebuilds the picture and reloads every texture first, and your brightness comes
  back with it. Inspired by J's Alt Tab Patch for KOTOR Patch Manager.
- **A saved resolution or refresh rate the display no longer has** is replaced by the
  best one it has (issue 92).

**Installing**

- **An installer of 57 MiB instead of 1.5.1's 140.** Every resolution your display offers is prepared before the
  game first starts; after that, starts and resolution changes take about a second and a
  half.
- **Upgrade** over an older KMRP keeps your settings, and **Apply New Settings**
  (Windows) changes only what you changed, without installing again.
- KMRP's own files are in one `KMRP` folder; Windows compatibility mode on
  `swkotor.exe` is turned off when it would break the game (issue 39); the installer
  checks before it starts, shows **Repair** when an install needs it, and an install that
  is stopped leaves nothing it cannot undo.

**Linux and the Mac**

- **A native Linux installer** (issue 76), `KMRP-Linux-1.6.0-x86_64.AppImage`, which
  finds the Steam game and installs, restores and prepares KMRP's art as the Windows one
  does.
- **The Mac has 1.6** (issue 81), `KMRP-macOS-1.6.0.dmg`, for the Steam version and now
  the Mac App Store version, built on FTD's Widescreen Patch and Stray Bug Fixes and
  bringing three more KotOR Patch Manager patches: K1 Shader Fixes, the MP3 Playback Fix
  and Anti-Crash Prophylactics.

**Where it works.** Windows: the Steam, GOG and disc 1.03 versions. macOS: the Steam
version and the Mac App Store version ([Other platforms](#other-platforms)). Linux with
Proton: **SteamOS is tested and working** (the maintainer, on a desktop PC with Proton
11, with 1.5.1 and with the 1.6 Linux installer); Ubuntu was tested with a development
build of 1.5. Windows 7 and the Steam Deck: not tested.

### New in 1.6.1

Released on 2026-12-09 for Windows and Linux
([v1.6.1](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.6.1)),
for Windows unless said. Each item, with what was and was not tested, is under [1.6.1] in
the [changelog](CHANGELOG.md).

- **Translations' female lines** (issue 129): the Polish translation and Allard's Russian one
  have a second talk table, `dialogf.tlk`, for the lines that change with the player's sex.
  KMRP now makes the Steam, GOG and disc 1.03 executables read it for a female character,
  with a new Advanced Settings tile, **dialogF.tlk Support**, on by default. The Abilities
  step's "Points Remaining" is in the translation's words. Played with the Polish and the
  Russian tables on GOG's executable; Steam's with a translation was not seen in play.
- **The European executable, build 514081** (issue 129): the `swkotor.exe` that the Polish
  translation, KGMP 1.1 and Allard's Russian 1.72 put in place of the game's is now
  supported. KMRP and the controller patch install on it; High FPS Fix, Marked Empty
  Containers and Modern Driver Compatibility are left out there, and KOTOR Patch Manager's
  app does not support it ([details](docs/build-514081.md),
  [translations](docs/translated-executables.md)). Played with KGMP, the Polish translation
  and Allard's 1.72.
- **Headless Mode**: install from the command line, for modpacks and scripts
  ([below](#headless-mode)).
- **Display Mode:** Fullscreen, Borderless Window or Windowed, in Advanced Graphics (issue 95).
- **Sound** (issue 117): EAX room reverb through OpenAL Soft, with no DSOAL, on by default;
  KMRP Reverb, each room's reverb from its shape; Headphones 3D.
- **A crash record**, `KMRP\logs\kmrp-crash.log` and a minidump, when the game crashes.
- **Restore Original removes Modern Driver Compatibility's own settings file and log**, which
  it writes while the game runs, when they were not there before KMRP.
- **The Linux AppImage on a Steam Deck** finds the display's resolutions (issue 102; released
  as the Linux pre-release 1.6.1-beta.1).
- Controller, HUD and menu fixes, among them issues 103, 104, 110 to 113, 118, 125 and 128.

---

## Install

> [!IMPORTANT]
> You run one program once, then start the game as you always do -- from Steam,
> or from `swkotor.exe`. KMRP does not rewrite the game's executable: its engine
> changes are applied in memory each time the game starts, by KOTOR Patch
> Manager's runtime, which the installer puts beside the game.

**Requirements**

| | |
| --- | --- |
| Game | *Star Wars: Knights of the Old Republic* (2003 PC release) |
| `swkotor.exe` | One of three builds, and KMRP refuses every other: **Steam's** (`34E6D971…A439F34C88`), **GOG's** (`9C10E045…DEA91435`), or the **4,042,752-byte editable 1.03 build** (`761F9466…C49E9886`). GOG's and the editable build are also accepted with only the standard Large Address Aware bit already set. Since 1.6.1: the European build 514081 that the Polish translation and KGMP 1.1 install (`F96AC62B…015D8137`), and Allard's Russian 1.72 (`7B961A14…A75D7628`), each also with the Large Address Aware bit set ([details](docs/build-514081.md)). |
| OS | Windows with .NET Framework 4.x (shipped with Windows 10/11). Linux with Proton: the native Linux installer, or this one through Protontricks; SteamOS is tested and working; Ubuntu was tested with a development build of 1.5; the Steam Deck itself is untested. macOS has its own installer. See [Other platforms](#other-platforms). |

1. Launch KOTOR once so `swkotor.ini` exists.
2. Download **`KMRP-Windows-1.6.1.exe`** from the [1.6.1 release](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.6.1) and run it. It finds Steam's KOTOR by itself,
   in any Steam library, and otherwise GOG's; **Browse** picks another `swkotor.exe`.
3. Choose **Start Patching**. There is no resolution to pick: the game starts at
   your display's current resolution, and every resolution your display supports is
   offered in the game, under Options, Graphics, Screen Resolution. Connect another
   display, a 4K television for one, and the game offers that display's resolutions.
   The same list sets the frame rate: with High FPS Fix it offers every refresh
   rate of your display ("3440 x 1440 @ 120 Hz") and the game starts at the
   highest; without it the game is held at 60.
4. Start KOTOR as usual.

**Options.** Advanced Settings (the gear) turns off Modern Driver Compatibility, the
area-map marker fixes, the HD item icons, Marked Empty Containers and controller
support, each on its own, and turns on D3M0's High FPS Fix (on by itself above 60 Hz)
and debug logs, which are off unless you are asked for them with a bug report.
1.6.1 adds **dialogF.tlk Support**, on by default, for a translation's female lines. To change one
later, change it in Advanced Settings and press **Apply New Settings**, which changes
only what you changed.

**Undo.** **Restore Original** reverses every change KMRP made, from the hashes it
recorded when it installed; a file changed since is left alone, and said so.

**Updating.** Over an older KMRP the installer offers **Upgrade**, which replaces it
and keeps your settings, whichever way that version installed itself. If Steam verifies the game's files, it puts its own `binkw32.dll`
back and KMRP stops loading: patch again.

**What it changes** compared with the unmodified game is listed for players in
[docs/features.md](docs/features.md).

### Controller support

`KOTOR 1 Native Controller Mod + Xbox HUD.kpatch` is KMRP's controller support as a
patch of its own: the pad in the game and in every menu, button prompts for Xbox,
PlayStation, Switch and Steam Deck pads, rumble, and the Controller Layout screen.
The installer installs it beside KMRP's patch while Native Controller Support (the
first tile of Advanced Settings; "Controller Support" until 2026-10-09) is on. It
also runs in a game that has no KMRP, on the interface the game ships or beside
another widescreen patch: it needs no other patch, writes nothing to `Override`,
and places its prompts from the running game (seen beside KMRP at 3440x1440, and
beside Scaled Kotor 1.3.1 at 1920x1080 and 3440x1440).

It also brings an **Xbox-style HUD**, on by default: the in-game HUD laid out as
the original Xbox version's while the pad is in use, and the game's own HUD back as
soon as the mouse or keyboard is used. To keep the game's own HUD with the pad too,
set `Style=PC` under `[Hud]` in `KMRP\controller.ini` in the game folder
(`kmrp-controller.ini` beside the game until 2026-10-20). See
[docs/controller-standalone.md](docs/controller-standalone.md) and
[docs/controller-xbox-hud.md](docs/controller-xbox-hud.md). Windows only.

**If the right stick moves the mouse pointer, or buttons do not do what their prompts
say,** Steam Input is most likely giving KOTOR a keyboard and mouse layout at the same
time as KMRP reads the pad, so each press arrives twice (issue 120). In Steam, set KOTOR's
controller layout to **Gamepad** (KOTOR, the controller icon, Edit Layout, Templates,
Gamepad, Apply), or turn Steam Input off for KOTOR (Properties, Controller). KMRP reads Xbox
pads, PlayStation, Switch and Steam Deck controllers itself and needs no Steam template.

### KPM Integration

KMRP is two KPM patches, each working without the other: `KMRP.kpatch` and the
controller patch above. Both combine with other KPM patches. With High FPS Fix on,
the installer adds a third beside them, D3M0's `HighFpsFixes.kpatch`, as its author
released it. With Marked Empty Containers on, the default, it adds
`K1MarkedEmptyContainers.kpatch` as KPM's own release ships it.

- The installer carries both and puts them in KPM's patch folder, the controller
  patch only while Native Controller Support is on, the High FPS Fixes patch only
  while High FPS Fix is on, Marked Empty Containers only while that is on. If KPM's
  runtime is already in the game
  folder, the installer leaves the patches to KPM and says where the files are.
- In KPM, tick `KMRP`, and the controller patch for the pad, then Apply and Launch.
  KMRP includes the 4 GB and memory fixes, so KPM's own ones stay unticked.
- KMRP's options are map notes and HD item icons, on, and debug logs, off. KPM 0.7.1 has no patch
  options and installs it that way.
- On Steam, switch KPM to its proxy deployment and start the game from Steam.
- With KPM 0.7.1, tick *Use library proxy* in KPM before pressing Apply (press
  Uninstall All if it is greyed out), or only KPM's Launch starts the game patched.
- `--export-kpm-patches <folder>` writes the `.kpatch` files out for sharing.
- Never install two copies of the same fix. The tables below say which other KPM patches
  go with KMRP.

[docs/kpm-edition.md](docs/kpm-edition.md) describes both ways.

Which other patches from KPM's catalog to tick beside KMRP. The catalog as of 2026-12-05
(`760e923`, KPM 0.8.2); every patch, with the measurements, is in
[docs/kpm-compatibility.md](docs/kpm-compatibility.md).

#### KPM for Windows and Linux

The 42 KOTOR 1 patches for the Windows game. Linux and the Steam Deck run the Windows game
under Proton, so this table is theirs too.

| | Reason | KPM patches |
| --- | --- | --- |
| **Incompatible** | Fix already included in KMRP | 4GB Memory Patch, Grass Buffer Double Free, Save Game Memory Leak Fix, Texture Bucket Memory Safety, Movie Patch, Alt Tab Patch |
| **Incompatible** | Changes the same game code as KMRP | Map Texture Patch, Expanded Keyboard Control |
| **Incompatible** with High FPS Fix on | Fix already included in High FPS Fix | Post-Combat Movement Fix |
| **Incompatible** with Modern Driver Compatibility on | Fix already included in Modern Driver Compatibility | Cube Map Fix, Soft Shadows Fix |
| **Not needed** | Installed by KMRP itself (Marked Empty Containers, on by default) | K1 Marked Empty Containers |
| **Not needed** | Included in KMRP: Display Mode has Borderless Window. Works beside KMRP on GOG and CD | Borderless Fullscreen |
| **Compatible** | No shared code with KMRP; most not yet played beside it | Additional Console Commands, AurPostString Enabled, Expanded Vanilla Options, Fair Pazaak Turn Order, K1 Alternate Pazaak Turn Order, KOTOR 1 Pazaak KOTOR 2 Speed, Frame Limiter, Grass Rendering Fix, K2-Style Party Transition Rule, Security and Demolitions XP Rewards, Security Spikes, Skill Points INT Modifier Fix, Max Level Increase, Mods Options GUI, More Appearance Body Variations, Numbered Dialogue Replies Past 9, Party Roster Limit 32 (beta), Placeables 2DA Row Limit Expansion, Max Planets Limit Increase, Referenced Model Stealth Fix, Saber Throw Flight SFX, Lane's KotOR Script Extender, ShipBuild False, Semi-Transparent Letterbox |
| **Compatible**, one of the two | No shared code with KMRP; the two change the same store prompt | Stores: 2500-Credit Confirmation Threshold, Stores: No Confirmation Prompts |
| **Compatible** | Test and debug patches, no shared code with KMRP | GUI Tests, Shader Debug, Snake |

On the European build 514081 (the Polish translation, KGMP, Allard's Russian translation)
no KPM patch can be added: KPM's app does not know that executable.

#### KPM for macOS

The 10 KOTOR 1 patches for Aspyr's Mac game. KMRP for macOS is one patch of its own,
`KMRP-macOS.kpatch`.

| | Reason | KPM patches |
| --- | --- | --- |
| **Incompatible** | Fix already included in KMRP, which is built on them | Widescreen Patch (beta), Stray Bug Fixes |
| **Not needed** | Installed by KMRP's Mac installer | K1 Shader Fixes, MP3 Playback Fix, Anti-Crash Prophylactics |
| **Incompatible** with Marked Empty Containers on | Fix already included in KMRP | K1 Marked Empty Containers |
| **Incompatible** with High FPS Fix on | Fix already included in High FPS Fix (read from the code, not played together) | Post-Combat Movement Fix |
| **Not checked** | Not yet checked on the Mac | Semi-Transparent Letterbox, Stores: 2500-Credit Confirmation Threshold, Stores: No Confirmation Prompts |

### Headless Mode

New in 1.6.1, on Windows: the same `KMRP-Windows-1.6.1.exe` also runs from a command line,
without its window, for modpacks and scripts. It has four commands, `detect`, `install`,
`verify` and `uninstall`, every Advanced Setting as an option, presets, JSON output and exit
codes that say what went wrong. It makes the same install as the window and never changes
the player's saved settings.

```bat
KMRP-Windows-1.6.1.exe install --game-dir "C:\Games\KOTOR"
```

In PowerShell, write `.\KMRP-Windows-1.6.1.exe ... | Out-Host`, or it neither waits nor
shows anything.

* **[Headless install guide](docs/headless-install-guide.md)**: the short how-to, with the
  options, the exit codes and a modpack script.
* [docs/headless-installer.md](docs/headless-installer.md): the full reference, with the JSON
  output and config files. `--help` ends with its address.

### Other platforms

**macOS (Steam and Mac App Store), since KMRP 1.5.** A separate installer,
`KMRP-macOS-1.6.0.dmg`, for Aspyr's game on Steam and, since 1.6, from the Mac App Store
(which KMRP leaves unchanged, starting it through a "KOTOR with KMRP" app of its own),
made from the same resources as this one: the same interface for
every resolution, fonts, art and engine fixes, and controller support, which the Mac game
does not have on its own. How to install it is in the package's own README
([macos/PLAYER-README.md](macos/PLAYER-README.md)); what it writes, byte for byte, and what
was and was not tested is in [macos/README.md](macos/README.md). Tested on Apple
Silicon and on Intel Macs.
Its two patch files, `KMRP-macOS.kpatch` and
`KOTOR 1 Native Controller Mod + Xbox HUD (macOS).kpatch`, work on the Mac game only, and
the Windows files named above on Windows only. It builds on FTD's Widescreen Patch and
Stray Bug Fixes, and since 1.6 also installs K1 Shader Fixes, the MP3 Playback Fix and
Anti-Crash Prophylactics from KotOR Patch Manager.

**Linux with Proton, native installer (new in 1.6).** `KMRP-Linux-1.6.1-x86_64.AppImage`:
make it executable and run it. It finds the Steam game, installs and restores as the
Windows installer does, and prepares KMRP's art under the game's Proton before the first
start ([design and test record](docs/linux-appimage-installer.md)). Apply New Settings is
Windows only for now.

**Linux with Proton, the Windows installer.** Launch it inside the game's Proton
environment with `protontricks-launch --appid 32370`, and use the same route for restore.
**SteamOS: tested and working with 1.5.1.** The maintainer ran it on SteamOS 3.8
on a desktop PC (NVIDIA RTX 3080, Proton 11.0, 3440x1440) on 2026-10-11 and
2026-10-12: the installer found the game, the game started and was played with a
controller through Steam Input, the resolution was changed in the game with a save
loaded, and Restore Original completed. Set KOTOR's controller layout in Steam to
**Gamepad**; the installer says so. Ubuntu was tested with a development build of 1.5,
with the stable Proton and with Proton Experimental. **The 1.5.0 release does not
start under Proton** (issue 30); use 1.5.1. Other distributions are untested.

**Steam Deck.** Not tested on the device. It runs SteamOS and the same Proton, so
the same steps apply. The commands and the test record for both are in
the [Linux, Proton, and Steam Deck guide](docs/linux-proton-steam-deck.md).

### What the installer touches

| Where | What |
| --- | --- |
| Beside `swkotor.exe` | KOTOR Patch Manager's runtime, laid out as KPM's own proxy deployment: KPM's `binkw32.dll` proxy in place of the game's (renamed `binkw32Hooked.dll`), `KotorPatcher.dll` and `patch_config.toml`. |
| `patches\` | `kmrp.dll`, KMRP's module, with the engine changes, the interface artwork and each resolution's HUD files (the menus are laid out as the game runs); `kmrp-controller.dll` while Native Controller Support is on; `high-fps-fixes.dll` while High FPS Fix is on; and `k1-modern-driver-compatibility.dll` while Modern Driver Compatibility is on (except on Windows 7 and 8). |
| `configs\` | `kmrp.ini` and `kmrp-controller.ini`, the options the patches were installed with. |
| `KMRP\` | KMRP's own files, in one folder since 2026-10-20 (until then loose beside the game; patching again moves them): `controller.ini`, the rumble, HUD style and button layout, yours to edit and written only when it is not there; `logs\`, the installer's `install.log` and the game's diagnostic logs; `backups\`, the verified copy of `swkotor.ini`; the manifests Restore Original works from; and KOTOR Patch Manager's licence. |
| `swkotor.ini` | The starting resolution, and the game's own frame-rate lines: `AllowHighMonitorFrequency` and `RefreshRate` (the display's highest with High FPS Fix; 60 without it, with `V-Sync=1`). Its prior contents are kept in a verified backup, `KMRP\backups\swkotor.ini`. |
| `swkotor.exe` | On GOG's and the editable build, the standard Large Address Aware flag: one bit, with a backup of the unmodified file in KPM's own format. **Steam's is never changed.** |
| `Override` | Nothing. |
| Windows | A per-user compatibility value that marks the game DPI-aware ([details](docs/windows-dpi-scaling.md)). |
| NVIDIA driver | Nothing set since 1.6. The **Prefer native** for `swkotor.exe` that 1.5 set where the global present method would show half-drawn frames is removed again, if it is still KMRP's ([details](docs/nvidia-present-method.md)). |
| Optional | *Modern Driver Compatibility* adds its patch to `patches\` and `patch_config.toml`; on Windows 7 and 8, its loader (`dinput8.dll`) and payload beside the game. While the game runs it writes its own `K1DriverCompat.ini` and `logs\K1DriverCompat.log` beside the game; from 1.6.1 Restore Original removes them when they were not there before KMRP. |

Every change is recorded with hashes in manifests in the `KMRP` folder (beside the
game until 2026-10-20), and **Restore Original** reverses each from those records. In a game folder where KOTOR Patch
Manager's runtime is already installed, the installer installs no runtime and does
not touch `swkotor.exe`: KPM applies KMRP's patches.

<details>
<summary><b>Command line</b> (same operations, no window)</summary>

```
KMRP-Windows-1.6.1.exe --in-place <game.exe> [WIDTHxHEIGHT]
KMRP-Windows-1.6.1.exe --restore  <game.exe>
KMRP-Windows-1.6.1.exe --apply-settings <game.exe>
KMRP-Windows-1.6.1.exe --export-kpm-patches <folder>
```

The resolution given to `--in-place` is where `swkotor.ini` starts the game.
`--apply-settings` is Apply New Settings. `--apply`, which wrote a patched copy of the
executable, was removed in 1.6. From 1.6.1 the commands `detect`, `install`, `verify` and
`uninstall` do the same with exit codes and JSON for scripts
([Headless Mode](#headless-mode)); these
switches stay as they are.

</details>

<details>
<summary><b>On the version number</b></summary>

The current release is **KMRP 1.6.1**, published on 2026-12-09 and tagged
[v1.6.1](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.6.1),
for Windows and Linux; their installers report 1.6.1. It follows **KMRP 1.6**, published on
2026-11-13 and tagged
[v1.6.0](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.6.0),
for Windows, for Linux with its own installer for the first time, and for macOS, whose
three installers report 1.6.0, and a Linux-only pre-release, 1.6.1-beta.1, for the Steam
Deck (issue 102). Before them, **KMRP 1.5** was published on 2026-10-09 and
tagged
[v1.5.0](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.5.0),
for Windows and, for the first time, for macOS; its installers report 1.5.0.
**KMRP 1.5.1**, a hotfix for Windows and for Linux with Proton, was published on
2026-10-12 and tagged
[v1.5.1](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.5.1);
its installer reports 1.5.1, and the macOS installer stays 1.5.0. The
first public release was **KMRP 1.0**, published on 2026-09-04 and tagged
[v1.0.0](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v1.0.0).
Internal development numbers appear in [`CHANGELOG.md`](CHANGELOG.md): 2.0.0 to
2.9.x were private builds, 2.10.0 is 1.0 (that tag remains on the same commit, and
1.0's Properties report 2.7.0.0, a mislabel), and 2.11.0 was 1.5's number until it
was relabelled 1.5.0. One 2.0.0 build left the machine before 1.0; its hash is
recorded in [`releases/universal-v2.0.0/`](releases/universal-v2.0.0/).

</details>

---

## What it fixes

The full list of what changes is under [Features](#features) above. The table
below is the engine defects: every entry was diagnosed against the executable, and each links to
the full trace. Several are vanilla BioWare bugs that only become visible once the
interface is scaled.

| Symptom | Cause | Where |
| --- | --- | --- |
| **Text unreadably small** at high resolution | UI text renders at a fixed pixel size regardless of resolution | [font-scaling](docs/font-scaling.md) |
| **Inventory crash** on items with long descriptions | The line-breaker restarts an unbreakable line at the position it began at, comparing against the start of the *string* rather than the current *line* -- it loops until the allocator fails | [font-atlases](reverse-engineering/font-atlases.md) |
| **List rows grow** every time a list is repopulated | `CAurGUIListBox` adds a row *count* to a row *height*, then writes the inflated rect back into reused controls. A vanilla bug, reproduced with an unmodified `.gui` | [listbox-geometry](reverse-engineering/listbox-geometry.md) |
| **Rows and icons stay vanilla-sized** | Row and icon sizes are hardcoded constants, unreachable from any `.gui` | [inventory-item-rows](reverse-engineering/inventory-item-rows.md) |
| **Stack-count numbers vanish** when the font grows | The label is built in the inventory row's `SetRect`, bottom-right-aligned inside the icon box, so scaling the icon leaves it behind | [inventory-item-rows](reverse-engineering/inventory-item-rows.md) |
| **Description text runs under the scrollbar** | The engine truncates each glyph advance and under-measures a line by ~3%; vanilla also left the listbox gutter at 0 on six panes | [listbox-geometry](reverse-engineering/listbox-geometry.md) |
| **Dialogue letterbox too small** on ultrawide | Bar height derived from screen *width* | [font-scaling](docs/font-scaling.md) |
| **HUD minimap not zoomed** to the player | The minimap pans the map under a centre-pinned marker with no clamping | [map](reverse-engineering/map.md) |
| **Message popups clipped** mid-word | An auto-fit loop widens the popup only while it is narrower than a cap authored for 640×480 | [message-popup](reverse-engineering/message-popup.md) |
| **HUD notifications oversized at 4K**, and **Feedback option circles on the scrollbar** | Short-lived HUD controls were scaled from screen width instead of the common height rule; the Feedback list drew each circle at the row's very edge, which is where its left scrollbar ends, and now keeps a gutter | [universal resolution math](docs/universal-resolution-math.md#reported-4k-layout-repairs) |
| **Out-of-memory failures near the 2 GB process ceiling** | The 32-bit executable did not declare that it can use addresses above 2 GB; KMRP now sets the standard PE Large Address Aware bit | [large-address-aware](reverse-engineering/large-address-aware.md) |
| **Movies trigger a 640×480 mode switch, minimize, or lose focus** | Full-screen Bink playback has two resolution pairs independent of the normal render size; KMRP writes the resolution the game is running at into both, and since 2026-10-20 into a third, the check after a movie, so the game no longer rebuilds its renderer and sets the display mode after every movie | [movies](reverse-engineering/movies.md) |
| **Movies cropped** on wide screens: a 640×480 logo drawn 3440×2580 at 3440×1440 | Retail scales a movie by the screen *width* alone; KMRP fits it by whichever of width and height runs out first, inside a 16:9 area of the screen since 2026-10-20 (a movie as large as the screen still fills it) | [movies](reverse-engineering/movies.md) |
| **Map marker click offset** from where it is drawn | The hit test centred the map canvas in the window, while the control that crops it is placed by the marker overlay -- 141px out horizontally | [map-markers](reverse-engineering/map-markers.md) |
| **Unfogged strip** down the right of the area map | The map picture is drawn onto a canvas wider than the overlay the fog grid covers, and nothing cropped the surplus | [area-map-surface](reverse-engineering/area-map-surface.md) |
| **250 map notes in the wrong place** | A 2003 content bug: the notes' stored world positions do not match their subjects | [map-markers](reverse-engineering/map-markers.md) |

---

## What it looks like

**New in 1.6:** the original Xbox controls with remapping, Pazaak and swoop racing with
a pad, the Text Size and Font, Icon Size and HUD Size pages, and the menus laid out as
the game runs.

<img src="releases/v1.6.0/press-kit/02-controller-xbox-controls.png" alt="The original Xbox controls on the Controller Layout screen, KMRP 1.6 at 1920x1080" width="100%">

<img src="releases/v1.6.0/press-kit/03-controller-layout.png" alt="The Controller Layout screen with the Xbox layout, KMRP 1.6 at 3440x1440" width="100%">

<img src="releases/v1.6.0/press-kit/04-pazaak.png" alt="Pazaak with a controller, KMRP 1.6 at 1920x1080" width="100%">

<img src="releases/v1.6.0/press-kit/05-swoop-racing.png" alt="Swoop racing with a controller, KMRP 1.6 at 1920x1080" width="100%">

<img src="releases/v1.6.0/press-kit/06-text-hud-icon-size.png" alt="Text Size and Font, Icon Size and HUD Size, KMRP 1.6 at 1920x1080" width="100%">

<img src="releases/v1.6.0/press-kit/07-live-adaptive-layout.png" alt="Live Adaptive Layout: the menus laid out as the game runs" width="100%">

The whole 1.6 set is the release's press kit:
[`releases/v1.6.0/press-kit/`](releases/v1.6.0/press-kit/).

The original game beside KMRP 1.5, every frame whole and uncropped. The original
is shown at the largest size it offers on that monitor.

<img src="releases/v1.5.0/press-kit/05-inventory-1080p.png" alt="Inventory: the original game at 1280x960 beside KMRP 1.5 at 1920x1080" width="100%">

Rows, icons and stack counts scale with the text, and the screen is used.

<img src="releases/v1.5.0/press-kit/06-equipment-1080p.png" alt="Equipment: the original game at 1280x960 beside KMRP 1.5 at 1920x1080" width="100%">

Every slot and every row has its place, and the whole screen is used.

It holds at 21:9 as well: every resolution is made from the same rules, not
hand-tuned one at a time.

<img src="releases/v1.5.0/press-kit/07-inventory-ultrawide.png" alt="Inventory: the original game at 1600x1200 above KMRP 1.5 at 3440x1440" width="100%">

**New in 1.5: controller support.** With a pad the display is laid out like the
Xbox game's, every menu shows the buttons of the pad in your hands, and a new
screen under Options, Gameplay shows what each one does.

<img src="releases/v1.5.0/press-kit/09-controller-xbox-hud.png" alt="The Xbox-style HUD with a controller, KMRP 1.5 at 1920x1080" width="100%">

<img src="releases/v1.5.0/press-kit/12-controller-layout.png" alt="The Controller Layout screen, KMRP 1.5 at 3440x1440" width="100%">

<img src="releases/v1.5.0/press-kit/11-controller-menus.png" alt="Controller button pictures on the Inventory, Character, Journal and Area Map screens" width="100%">

**New in 1.5: macOS.** The Steam version of the game on the Mac has its own
installer and the same menus, text and controller support.

<img src="releases/v1.5.0/press-kit/02-new-platform-macos.png" alt="New platform: macOS support, with the KMRP 1.5 installer on macOS" width="100%">

<img src="releases/v1.5.0/press-kit/03-macos-character.png" alt="The Character screen with controller buttons, KMRP 1.5 on macOS at 1512x982" width="100%">

The whole 1.5 set, with the cover, is the release's press kit:
[`releases/v1.5.0/press-kit/`](releases/v1.5.0/press-kit/). The 1.0 pictures are in
[`assets/screenshots/`](assets/screenshots/).

---

## How it works

KMRP builds its engine fixes from tracked source and ships them, with its artwork
and fonts, inside one module. It ships no menu layout: the menus are laid out as the
game runs (Live Adaptive Layout, below). The only layout files it carries are the
HUD's, whose controls the module places itself, and its own Controller Layout screen.

```text
 source patch sites + x86 assembly builders
     -> Windows engine template --------------------.
 override-common.zip + the HUD's files -> bank -----+-> kmrp-native.dll -> KMRP.kpatch
 game starts -> KPM proxy/runtime -> patches\kmrp.dll
     -> verifies original instructions -> applies fixes in memory for the size in use
     -> unpacks that size's files to a private cache the game reads
     -> lays out each menu for that size from the game's file or a mod's
     -> a resolution change in the game: all three again, for the new size
```

The Windows build uses [`tools/build_windows_engine.py`](tools/build_windows_engine.py)
to assemble the injected code and its original-byte guards. It needs neither a
clean 1.03 executable nor a patched gold snapshot. KMRP's module fills the
template in for the resolution the game is running at, and validates the decrypted
game instructions before applying any memory changes. This serves the supported Steam,
GOG and editable CD 1.03 variants through the same patch recipe.

The eleven code/data pages retain their existing layout and relocations. The
[historical byte inventory](reverse-engineering/binary-inventory.md) records the
sites; the [source build reference](docs/windows-engine-source.md) explains the
new build and verification. Original game files remain hash-validated during
installation, and backup/restore ownership remains unchanged. On the editable
executable the installer still manages the existing 4 GB header flag; Steam's
executable stays unchanged.

**Each interface file is stored once.** The module embeds its files as one bank
of distinct files, compressed, with an index per resolution, and unpacks what the
size in use needs. Since 2026-10-30 a resolution's index names only the HUD's layout
files, KMRP's Controller Layout screen and one text file; the 73 menu screens of Live
Adaptive Layout are in no index, because the module lays them out itself. Since
2026-12-05 the HUD's files there are only the two the game loads (`mipc28x6.gui` and
`mipc210x7.gui`), so each index names four files. The bank
also leaves out every file the module can write itself, exactly, from its blend
table, and checks each file it writes against the size's index. The installer carries the module once, inside
`KMRP.kpatch`, and the controller patch beside it, and is about 140 MB.

**One scaling rule, everywhere.** Font metrics, list rows, icon sizes and popup
geometry all scale by `max(1.0, height / 720)` -- 1.00× at 720p, 1.50× at 1080p,
2.00× at 1440p, 3.00× at 2160p. Live Adaptive Layout's rules and the executable
constants follow that same rule, so they cannot drift apart.

**Fonts are rendered, not shipped.** All 18 atlases are rasterised from vector
outlines at build time, once per resolution at that resolution's own scale, so
one atlas texel lands on one screen pixel and nothing is resampled. 15360×8640
is the one exception: its scale-12.0 atlas is larger than the baker can produce.
No font file is redistributed -- see
[Licence and attribution](#licence-and-attribution).

---

## What else it installs

Alongside its own fixes, KMRP bundles work by other authors, each with that
author's permission. All of it is optional or deferential -- none of it silently
overwrites a mod you installed yourself.

| Component | Author | Licence | Optional |
| --- | --- | --- | --- |
| [K1 Modern Driver Compatibility](https://codeberg.org/Synchro/kotor-modern-driver-compatibility) 2.0.1 | Synchro | MPL-2.0 | **Yes** -- Advanced Settings |
| Area map marker corrections (250 notes) | Derslok | GPL-3.0 | **Yes** -- Advanced Settings |
| Controller support, based on [KPM – Xbox Controls for KOTOR 1](https://github.com/scopeking0117-alt/KPM-Xbox-Controls-K1) 1.2 | Saul0097 / KMRP | MIT, inherited from KOTOR Patch Manager, with each author's permission (his own licence file pending); SDL zlib | **Yes, on by default** -- Advanced Settings |
| Party Portraits | MadDerp | -- | No |
| KOTOR 1 HD Icon Pack 1.0 | JackInTheBox | -- | **Yes** -- Advanced Settings |
| [High FPS Fixes](https://github.com/gnw-d3m0/D3M0s-KPatches) 1.0.1 | D3M0 | MIT | **Yes, on where the display runs above 60 Hz** -- Advanced Settings |
| [K1 Marked Empty Containers](https://deadlystream.com/files/file/3006-k1-marked-empty-containers/) 1.0.0, the KOTOR Patch Manager patch | ShaeMyName | MIT, as part of KOTOR Patch Manager, with the author's permission | **Yes, on by default**, Advanced Settings |

**Advanced Settings**, the button beside *Start Patching*, is seven tiles: Native
Controller Support, Modern Driver Compatibility, Area Map Marker Fixes, HD Item
Icons, High FPS Fix, Marked Empty Containers and Debug Logs. Two rows are in view;
the scrollbar beside them or the mouse wheel brings up the third. All but High FPS
Fix and Debug Logs are on by default, each can be turned off on its own, and
*Restore Defaults* puts every tile back. *High FPS Fix* installs D3M0's High
FPS Fixes as a third patch beside KMRP's two (timing and animation fixes for play
above 60 frames per second); it is on by itself where your display runs above
60 Hz and off on a 60 Hz display, until you set it yourself. *Debug Logs* is off
by default: it makes KMRP write diagnostic log files, in `KMRP\logs` in the game
folder (beside the game until 2026-10-20). The choices
are remembered in `%LOCALAPPDATA%\KMRP\settings.json`.

**Updates.** When its window opens, the installer asks GitHub whether a newer
KMRP has been released. If one has, it offers the Deadly Stream page or a skip.
*Don't remind me again for* that version silences it, and only it. What the
request sends is in
[SECURITY.md](SECURITY.md).

**Driver compatibility** is its author's KOTOR Patch Manager patch, installed beside
KMRP's (on Windows 7 and 8, his standalone build's two files beside `swkotor.exe`); it
never edits the executable, and KMRP removes it on restore. What it changes, and the
check showing its 28 patch sites do not collide with anything KMRP writes, is in
[docs/third-party-driver-compat.md](docs/third-party-driver-compat.md).

**KMRP's runtime** is KOTOR Patch Manager's (MIT), built from the
[submodule](third_party/Kotor-Patch-Manager) and loaded through KPM's own
`binkw32.dll` proxy, with KMRP's two KPM patches -- the same ones the
installer carries as `.kpatch` files for KPM's app. KMRP's own patch is installed
every time: KMRP's engine changes, three memory-safety fixes, mouse confinement,
the movies, the movie bars and the status summary's layout.
**Controller support** is the second patch, `kmrp-controller`, installed while
Native Controller Support is on: its module, its hooks in `patch_config.toml` after
KMRP's, and `configs\kmrp-controller.ini`. The marker option and debug logs are
the two options of KMRP's patch, `map-notes` and `debug-logs`; the installer writes
the two choices into `configs\kmrp.ini` in the game folder (the `[Patch Options]`
section), where a KOTOR Patch Manager with patch options records them too.
Xbox devices retain XInput; SDL3/HIDAPI supplies mapped non-Xbox devices to the
same normalized state. Input still travels through KOTOR's retained controller
events rather than synthetic keys. Options → Gameplay also gains a live
Controller Layout screen. An existing `patch_config.toml`, `KotorPatcher.dll` or
`binkw32Hooked.dll` that KMRP did not write -- KOTOR Patch Manager's own install
-- is left alone, and KMRP is installed for KPM instead. Exact files, mappings, hooks,
dynamic prompt families, layout screen, and the remaining hardware/Proton test
matrix are in [docs/controller-support.md](docs/controller-support.md) and
[docs/controller-layout.md](docs/controller-layout.md).

**KMRP's files take precedence, and replace nothing.** The module's files are
read from its own cache ahead of `Override`, so no file of yours is overwritten
or moved, and removing KMRP leaves `Override` exactly as it was. Measured for the
main menu's layout on 2026-10-04; a content mod's portrait or icon of the same
name has not been compared.

**Tested against** KOTOR 1 Community Patch 1.10.0 and KOTOR 1 Restoration 1.2:
neither ships `.gui` files, neither touches `swkotor.exe`, and neither patches
`tutorial.2da`, the only 2DA KMRP supplies (made from the game's own table by the
module when the game starts). K1CP replaces two icons the HD Icon Pack
also provides. The order in which you install content mods and KMRP no longer
matters, since KMRP writes nothing into `Override`. Do not also install UniWS, High Resolution
Menus, or a separate 4 GB patch. KOTORganizer users should finish Sync and then
run KMRP manually against the real game folder; see the full
[mod-build compatibility and install-order guide](docs/mod-build-compatibility.md).

---

## Build from source

Building is only needed to develop KMRP; players just run the released
executable.

**Prerequisites**

- Windows with .NET Framework 4.x (`csc.exe` from `v4.0.30319`)
- Python 3 with `pykotor`, `capstone`, and `Pillow` + `numpy` for the asset tools
  (`pip install -r requirements.txt`)
- Visual Studio Build Tools (MSVC, x86) for the controller module and KOTOR
  Patch Manager's runtime, which the build compiles from the submodule
  (`git submodule update --init`; [src/kpm-runtime](src/kpm-runtime/README.md))
- Network access on the first build: `tools/prepare_sdl3.ps1` downloads the
  pinned SDL 3 SDK into `build/deps` and checks its hash
- `TexturePacks/swpc_tex_gui.erf` from your own game, placed in
  [`build-inputs/`](build-inputs/README.md). Steam's texture pack is sufficient;
  no game executable is a build input.
- The game's own 84 layout files in `build-inputs/vanilla-gui`, for the controller
  patch the installer carries since 2026-10-05: written once by
  `python tools\build_controller_assets.py --extract <game folder>` from an
  unmodified game.

```powershell
.\build_kmrp.ps1
```

That regenerates all 66 resource archives and compiles the patcher to
`dist/`. Add `-ReuseResources` to skip regenerating the interface archives;
engine assembly, native compilation, pooling and KPM packaging still run.

The build assembles the Windows engine template and compiles KMRP's module, the
controller patch's module and KPM's runtime itself.

The source-only engine regression can run without game files:

```powershell
python testing/regression/Test-WindowsEngineSource.py --csc C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe
```

**The project folder is self-contained.** The texture pack and the extracted
layout files are the only required game-derived files supplied from outside, and
are never committed. The build
creates its engine template and native modules inside the project.

> [!NOTE]
> **Game binaries and game resources are never committed.** `.gitignore` blocks
> `*.exe`, `*.erf`, `*.bif`, `*.key` and friends. The gold snapshots live only on
> the build machine; the chain of hashes that identifies them is recorded in
> [docs/font-scaling.md](docs/font-scaling.md) so any of them can be rebuilt and
> verified.

See [CONTRIBUTING.md](CONTRIBUTING.md) for the working rules this project holds
itself to -- verifying before and after every executable edit, measuring rather
than eyeballing, and recording what was disproved alongside what worked.

---

## Repository layout

```
.github/              CI workflow, issue and pull request templates, Dependabot
assets/               Build inputs
  branding/           Logo, favicon, and the patcher's UI icons
  hd-original-fonts/  KMRP Original HD's atlases (the module's HD font)
  override-*/         Artwork the patch's module carries, and the 3440x1440 layouts
                      the build measures Live Adaptive Layout's rules and the HUD from
docs/                 Build and design documentation
reverse-engineering/  Engine analysis, one document per subsystem
  patch-records/      Machine-readable descriptions of confirmed patches
src/patcher/          The Windows patcher application (C#)
src/controller-native/ KMRP's module and the controller patch's (C++), loaded by KOTOR Patch Manager
src/kpm-runtime/      Builds KOTOR Patch Manager's runtime and proxy from the submodule
tools/                Python tools that build the engine recipe, the patches and resources
testing/              Regression tests, controller harnesses, virtual-display profiles
build-inputs/         Files from your own game copy (never committed)
third_party/          Upstream inputs: GUI layouts, bundled mods, glyph art, a font
archive/              Superseded assets, kept only for reference
releases/             Notes and hashes for past releases
```

## Documentation

| | |
| --- | --- |
| [docs/](docs/) | Build and design documentation -- start at [docs/README.md](docs/README.md) |
| [reverse-engineering/](reverse-engineering/) | Engine analysis, one document per subsystem -- index at [reverse-engineering/README.md](reverse-engineering/README.md) |
| [CHANGELOG.md](CHANGELOG.md) | What changed, per release |
| [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) | Upstream work this builds on, and the licensing position |

The reverse-engineering notes are written to be read by someone who was not
there: they record the addresses, the measurements, and -- deliberately -- the
theories that turned out to be **wrong**, so the same dead ends are not explored
twice.

---

## Community and media coverage

Thank you to everyone who wrote about KMRP, showed it or played with it.

| | By | | KMRP |
| --- | --- | --- | --- |
| Video | **LucianDarth** | [Patch KOTOR with 1 Installer \| KOTOR Modern Restoration Patch](https://www.youtube.com/watch?v=IRK-3XjTKjU) | 1.0 |
| Video | **LucianDarth** | [Remaster KOTOR in 2026 With 3 Mods](https://www.youtube.com/watch?v=cqFz6O2Kwlk), an earlier guide whose description now points to the video above | 1.0 |
| Video | **InvictusR6 Gaming Channel** | [Star Wars: Knights of the Old Republic + DLSS 5 \| 4k 60fps](https://www.youtube.com/watch?v=-mfIhwQH1Wo), with a description of the setup: KMRP for the resolution, menus and maps, then DLSS 5 on top | 1.0 |
| Article | **SWTOR Strategies** | [While We Wait for the KOTOR Remake, Modders Just Fixed the Original for Modern PCs](https://swtorstrategies.com/2026/09/kotor-modern-restoration-patch.html) | 1.0 |
| Let's play | **CrispyJeb** | [Star Wars: Knights of the Old Republic with KOTOR Modern Restoration Patch 1.5, part 1](https://www.youtube.com/watch?v=_NdufAa1KZM) and [part 2](https://www.youtube.com/watch?v=Dw5im5NxXYw) | 1.5 |

What has changed since each was made is under [Features](#features).

---

## Licence and attribution

KMRP is distributed under the **GNU General Public License v3.0** -- see
[LICENSE](LICENSE). Live Adaptive Layout's rules, the 3440x1440 layouts they are
measured against and the HUD's layout files derive from *KOTOR High Resolution
Menus 1.5* by **ndix UR**, which is GPL-3.0, and that licence carries forward.

It also redistributes, with permission: **K1 Modern Driver Compatibility** by
**Synchro** (MPL-2.0), the map-note correction table from **K1 Area Map Fixes** by
**Derslok** (GPL-3.0), **Party Portraits** by **MadDerp**, the **KOTOR 1 HD
Icon Pack** by **JackInTheBox**, and the controller module built on
**Saul0097**'s KPM Xbox Controls with the **KOTOR Patch Manager** runtime (MIT).
The driver files, the note table and the portraits ship unmodified; the 351
icons are downscaled from 192 to 160 px and compressed to DXT5 at build time.
**SDL 3** (zlib) ships unmodified with its licence.

Interface artwork derives from **JackInTheBox**'s **HD Menus and UI Assets**. Full credits, links, and the reasoning behind each decision
are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) -- including one
point that is now closed: the *Old Republic* typeface, marked "free for personal
use" by its author, drew the old HD font's menu text. KMRP has not shipped that font
since 1.6 (2026-10-31), and its files left the repository on 2026-12-06: KMRP's two
fonts are the game's own and KMRP Original HD, drawn from KMRP's own OFL fonts.

*Star Wars: Knights of the Old Republic* is © 2003 BioWare Corp. / LucasArts.
This is an unofficial community patch, not affiliated with or endorsed by
BioWare, LucasArts, Lucasfilm, or Disney. You must own the game.
