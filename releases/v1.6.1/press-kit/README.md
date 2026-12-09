# KMRP 1.6.1 press kit

Release art for KMRP 1.6.1 (Windows, Linux and macOS): the cover and the pages for mod
pages, posts and articles, and the Nexus Mods banner. Use them as they are; please do not
crop a frame out of its page without saying what it shows.

Fifteen pages, in the order to show them, each 1920x1080. Pages 02 to 04 are new in 1.6.1;
the rest show what 1.6 brought and KMRP's earlier work.

| File | What |
| --- | --- |
| [`01-cover.png`](01-cover.png) | Cover: KMRP 1.6.1, its headline features, Windows, Linux and macOS |
| [`02-sound.png`](02-sound.png) | New: room reverb on any sound device, KMRP Reverb and Headphones 3D; Advanced Sound Options, 2560x1440 |
| [`03-display-mode.png`](03-display-mode.png) | New: Fullscreen, Borderless Window or Windowed; Advanced Graphics Options, 2560x1440 |
| [`04-languages.png`](04-languages.png) | New: international localization support, 16 languages with their flags |
| [`05-controller-xbox-controls.png`](05-controller-xbox-controls.png) | Controller: the original Xbox controls, with the Controller Layout screen's remapping, 2560x1440 |
| [`06-controller-layout.png`](06-controller-layout.png) | The Controller Layout screen with the Xbox layout, Default and Remap, 2560x1440 |
| [`07-pazaak.png`](07-pazaak.png) | Pazaak with a pad: the table, the side deck and the wager, 2560x1440 |
| [`08-swoop-racing.png`](08-swoop-racing.png) | Swoop racing with a pad, 2560x1440 |
| [`09-text-hud-icon-size.png`](09-text-hud-icon-size.png) | Text Size and Font (with Icon Size), and HUD Size for mouse and keyboard and for a controller, 2560x1440 |
| [`10-live-adaptive-layout.png`](10-live-adaptive-layout.png) | Live Adaptive Layout: the menus laid out as the game runs |
| [`11-inventory-1080p.png`](11-inventory-1080p.png) | Inventory: the original game at 1280x960 beside KMRP at 1920x1080 (1.5 frames) |
| [`12-inventory-ultrawide.png`](12-inventory-ultrawide.png) | Inventory, ultrawide: the original at 1600x1200 above KMRP at 3440x1440 (1.5 frames) |
| [`13-4k.png`](13-4k.png) | 4K: in the game, 3840x2160 (a 1.5 frame) |
| [`14-installing.png`](14-installing.png) | Installing: one installer, Upgrade, Apply New Settings, Headless Mode, Restore Original |
| [`15-platforms.png`](15-platforms.png) | Platforms: Windows, Linux and macOS |
| [`nexusmods-banner-1300x372.png`](nexusmods-banner-1300x372.png) | The Nexus Mods page banner, 1300x372 (also one folder up) |

## How they were made

- **The pages** are drawn by `tools/build_release_kit_161.py` (`python tools/build_release_kit_161.py`,
  or with a page name's start, such as `04`, for one page). It uses the 1.6 kit's builders
  (`tools/build_release_kit_16.py`, `tools/build_nexus_banner_16.py`) with the version set
  to 1.6.1, so the look, the lettering and the colours are the 1.6 kit's, as the maintainer
  asked on 2026-12-09.
- **Nothing inside a frame is retouched or cropped:** each frame is the whole screen, scaled
  down, with its own resolution under it.
- **The 1.6.1 frames** (pages 02, 03 and 05 to 09) were taken on 2026-12-09 in a test copy
  of the GOG game with the 1.6.1 installer built from `9db7548`, at 2560x1440, with the
  English `dialog.tlk` and the shipped defaults (EAX On, KMRP Reverb, Headphones 3D Auto,
  every size at 50%). The Pazaak frames are a game against Crattis on Dantooine, reached
  with a script that opens the table; the swoop frame is the Tatooine track at the moment
  the A cue lights. They are kept in `build/kit161-shots`, not tracked, as the 1.6 kit's
  sources were not.
- **The flags** (page 04) are drawn from each flag's own geometry in the builder, in the
  frames' holo edge with a polished sheen; the Union Flag on its 60 x 30 grid with the red
  saltire counterchanged, the Turkish crescent and star at the proportions of Turkey's flag
  law. The languages are the game's own five, the code pages KMRP's HD font covers since
  1.6.1 (issue 122): Central European, Cyrillic, Greek, Turkish and Baltic, and Arabic, whose
  translation by NovaQuest brings its own font and was played with KMRP by the maintainer
  (issue 133). Saudi Arabia's flag, whose Shahada and sword are calligraphy rather than
  geometry, is the public-domain SVG from Wikimedia Commons in `assets/branding/flags`,
  drawn with resvg.
- **Pages 11 to 13 reuse frames from the 1.5 kit** (`build/controller-standalone/shots`); each
  frame's label says "KMRP 1.5".

## Not shown

- **Translated games in play.** Page 04 shows the languages, not a translated game's screens.
- **No 1.6.1 frame of the Xbox-style HUD in play**, as in the 1.6 kit.

What 1.6.1 changes is listed in [`CHANGELOG.md`](../../../CHANGELOG.md) under 1.6.1.
