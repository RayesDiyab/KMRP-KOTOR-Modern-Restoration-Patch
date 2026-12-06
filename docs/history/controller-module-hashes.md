# `kmrp-controller.module`: size and SHA-256 per installer

**Lab record.** The history of the four-patch edition's controller module, moved here word
for word from [`src/controller-native/README.md`](../../src/controller-native/README.md) on
2026-12-05 (audit F-09), where it described a module nothing builds any more: its build
script, `build.cmd`, went on 2026-10-04 with the last of that edition's files. The
reference for the modules built now is that README. The test-game installer it names,
`testing/controller/select_controller_path.py`, is gone too.

---

`build_kmrp.ps1` runs both scripts and embeds both patches in the installer, whose
Controller Support switch decides whether the second is installed. (From
2026-10-04 to 2026-10-05 there was one module, `kmrp-native.dll`, with controller
support as an option of the one patch.) The hook counts are what the two tools
return on 2026-10-08. What follows describes `kmrp-controller.module`,
the 245 KB module of the four-patch edition; its build script, `build.cmd`, was
removed on 2026-10-04 with the last of that edition's files, so nothing builds it
any more. The sources and the hook table are the same.


It was built with `build.cmd` (Visual Studio Build Tools, x86, and PowerShell 7).
The script prepares the pinned SDL SDK automatically. See
[the hybrid backend reference](../../docs/controller-sdl-backend.md). The output,
`kmrp-controller.module`, is what `build_kmrp.ps1` embeds in the installer as
`Kmrp.controller.module` -- in the 2026-09-24 installer, 181,248 bytes, SHA-256
`AC2C41EC4C935B19EFF4693E3FBB43D176D28C5B37DE0CDC2C706F72379652C9`; in the
2026-09-25 installer (`B599303A…`), SHA-256 `DC06F697EE284D93425DCF3FFC965104DCBCD4B9AF681EF4FDD48AEB765CE807`,
with the dialogue A and two navigation fixes; in the installer `873A01E2…`,
SHA-256 `E0B62065A20ACC8D957B081EA14F57B5CA5FE62DF1BDF21980F919D590B2B680`,
which adds BioWare's rumble table; in the hardware-test installer `C796489A…`,
204,288 bytes, SHA-256 `E52826A2724038E765DFD45B86171160A017E054E346E29CF4A1CE5D0F74DE21`,
which adds the rumble mixer and Enhanced haptics (`K1Rumble.cpp`); in the
installers `D58A2E33…`, `7C2FFF8B…` and `AD3DC07D…`, 204,800 bytes, SHA-256
`577AAE92D0FE18766EDEC669C54959A0213BA1618030F4E1B0EED92E4D9CC251`, which adds X and Y in combat and
moves the dialogue A to the end of the reply; in the installer `E5AFC981…`,
205,824 bytes, SHA-256 `32F018CFE3D93AE9C9C5F4D20DDCB85FE422DD09EECAC798F13263F03BA43E9C`,
which places that A from the drawn layout; in `EC98B10F…`, 206,336 bytes,
SHA-256 `628D4DC244535E26E4EBD81F4DC4710691A60CC19A6885735F66AF551BB10F90`, which adds the
character-creation A guard; in `1720E0C1…`, 209,408 bytes, SHA-256
`B7307208D5C2B93B86821DC9746E39EEE8C84B17D09919AD7EFD4171D37E0D59`, which adds the
character-creation badges and the Attributes/Skills navigation; in `DB9D7A08…`,
209,920 bytes, SHA-256 `B28A80F7B635595A59651458E2D35AB20145BCD62EBC5DFC3DE4CDF72696B43B`,
which adds Feats' A/X swap, the name-entry guard and the dialogue A adjustment,
and is unchanged in `4EF3C181…`; in `D407BF3A…`, 216,576 bytes, SHA-256
`36D23D9B89039E2FB16C69CF3676F919676B2DDD2482E8DFC14C7794E51819C9`,
which adds the settings screens' Y on Default, D-pad on -/+ rows and arrow
glyphs, Pazaak's wager, the dialogue A on its line and the status summary's
layout; in `80616FE6…`, 217,600 bytes, SHA-256
`CB61BF176471DA5E24E415CFFAD4B90E501D01A0FB524D9FBE9FA216AF988020`,
which adds the status summary's A, keeps the D-pad off its OK and counts the
font's spacing in its line width; in `128CDC79…`, 218,112 bytes, SHA-256
`C19CC7725DCBBDAF79E76AADA9F0139CC9A06C2D7759A259AC186F190C424A8C`, which
adds the Level Up, Auto Level Up and skill-info notice badges and keeps the
D-pad off the Character screen; in `9736B41F…`, 217,600 bytes, SHA-256
`69E1811B33EFB36284A1D4CA2CA35D972EC5BEE521E763D46051BB40A254941A`, which
adds the echo guard on every panel (`GuardPanelEchoK1`, the 33rd native hook,
and A pressing a focused button that presses its panel) and drops the D-pad
glyphs on the -/+ arrows; in `C77F7640…`, 217,600 bytes, SHA-256
`AF223C4D4542B4A983EF4D1137C08AB4AA7F6C999DD7D2C3402DE2DD3BC2D312`, which
adds `CoreGuiFrameK1` and `CoreMovieFrameK1`, the core stand-ins installed when
controller support is off (`install = "no-controller"` in `kotor1.hooks.toml`);
in `D6E40FAF…` and the KPM edition's `.kpatch` files, 236,544 bytes, SHA-256
`57E68A912782D6CDEDC083A07D29A73AF878CC99A03E03F043C98FD706DC91E0`, which
adds `K1KpmApplier.cpp` -- the KPM edition's executable changes, applied in
memory from `kmrp-kpm.dat`, and nothing in the standalone -- and SDL's second
place, the game folder ([`docs/kpm-edition.md`](../../docs/kpm-edition.md));
in `125DEA64…` and the four KPM edition patches, 241,664 bytes, SHA-256
`0C89C330245F752A303A22D5B731C2E16D19D4731078413B195F01C71972E955`, where the
applier reads which KMRP patches KPM installed and applies the Movies and Map
Notes parts only when ticked, and `CoreGuiFrameK1` and `CoreMovieFrameK1` hand
their site to KMRP Controller's frames when that patch is loaded; in `603DC45D…`
and its KPM patches, 245,248 bytes, SHA-256
`4B1131DABC4550D5F4F18B2C52EE93291E8350C2B35FA2A5215660A0F4C13AD3`, where the
applier also accepts Steam's executable and pauses the game's other threads while
it writes
-- and what `testing/controller/select_controller_path.py` installed into a test game.
