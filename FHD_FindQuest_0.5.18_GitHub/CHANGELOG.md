# Changelog

## v0.5.18 (2026-11-29)

### Added
- Full English localization (`CFG/Eng/Lang.dat`) and bilingual `ModuleInfo.txt` (`Rus` / `Eng`).
- Moved all hardcoded Russian table headers, compact title (`scale < 0.85`), and footer hint out of `CFG/Main.dat` into `Rus/Lang.dat` and `Eng/Lang.dat`.
- Live StarMap minimap anchoring in unified `Native/FHDFindQuest.dll` (`FHDFindQuest_SyncPos` + `TFormStarMap::InitLayout` vtable hook with PE verification `0x6ac53b97` / `0x461000` and clean unload restore): reads live `MapPanel` / `MapPanelA` bounds and snaps the `?` button to the outer bottom-left corner of the minimap across any screen resolution and any third-party minimap enlargement mod (`NotSoMinimapX1.5 / X2.0 / X2.5`, etc.).

### Fixed
- Fixed error code display when `FHDFindQuest_Probe` returns `-2` (`initResult` now updates to `-2` instead of showing `Code 0` / `Код 0`).
- Disabled `Choose` / `TargetClick` buttons and removed the clickable `> ` prefix on placeholder rows ("No available missions" / "Scan unavailable") and unknown destinations.
- Removed unused orphan asset `Data/Image/GNPo.gi` (not registered in `CacheData.dat`).
- Replaced em-dash `—` (U+2014) in `ModuleInfo.txt` with `-` for full SRHD font compatibility.

### Compatibility
- Steam `Rangers.exe` 2.1.2500 (`TimeDateStamp = 0x6ac53b97`, `SizeOfImage = 0x461000`).
- Zero `.scr` scripts: 100% safe to enable/disable on existing saves (`SAV` compatible).
