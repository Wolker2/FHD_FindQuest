# FHD_FindQuest (Space Rangers HD: A War Apart)

**Версия / Version:** `0.5.18`  
**Автор / Author:** `Prolog_D`  
**Совместимость / Target:** Space Rangers HD: A War Apart — Steam `2.1.2500` (`Rangers.exe` `0x6ac53b97`)  
**Языки / Languages:** Russian (`Rus`) & English (`Eng`)

---

## RUS — Описание

Мод добавляет в космосе кнопку `?` у внешнего левого нижнего угла миникарты. По клику открывается адаптивная таблица всех доступных правительственных заданий в открытых системах Коалиции в пределах **35 парсеков**:

- Первой в списке идёт ваша текущая система, остальные отсортированы по алфавиту.
- Отображаются система, расстояние в парсеках, планета, тип задания (доставка, уничтожение, квест, охрана, планетарный бой), награда и пункт назначения.
- Клик ЛКМ по голубому пункту назначения (`>`) или кнопке выбора открывает галактическую карту и ставит анимированную метку на целевую систему (метка исчезает после закрытия карты).
- Кнопка `?` автоматически привязывается к **внешнему левому нижнему углу миникарты** на любом разрешении экрана (`1024×768` … `4K` / ультраширокие) и подстраивается под любые сторонние моды на увеличение миникарты (включая `NotSoMinimapX1.5`, `X2.0`, `X2.5`).
- Мод **не использует `.scr`-скрипты** и полностью безопасен для подключения/отключения в уже начатых сохранениях (SAV).

### Установка (RUS)
1. Удалите старую папку `Mods\FHD_MODS\FHD_FindQuest` (если стояла предыдущая версия).
2. Скопируйте папку `Mods` из релиза в корневой каталог игры.
3. Включите `FHD_FindQuest` в менеджере модов.

---

## ENG — Description

Adds a `?` button anchored to the outer bottom-left corner of the space minimap. Clicking it opens an adaptive table of all currently available government missions in explored Coalition systems within **35 parsecs**:

- Your current system is listed first; remaining systems are sorted alphabetically.
- Shows system, distance in parsecs, planet, mission type (Delivery, Destroy, Quest, Protection, Planetary battle), reward, and destination.
- Left-clicking a blue destination (`>`) or row button opens the galactic map with an animated marker on the target system (cleared automatically when closing the map).
- The `?` button dynamically tracks the **outer bottom-left corner of the minimap** at any screen resolution and with any third-party minimap enlargement mod (`NotSoMinimapX1.5`, `X2.0`, `X2.5`, etc.).
- Uses **no `.scr` scripts** — 100% safe to enable or disable mid-playthrough on existing saves.

### Installation (ENG)
1. Remove any previous `Mods\FHD_MODS\FHD_FindQuest` folder.
2. Extract `Mods` into your Space Rangers HD root directory.
3. Enable `FHD_FindQuest` in the Mod Manager.

---

## Структура репозитория / Repository Layout

- `Mods/FHD_MODS/FHD_FindQuest/` — готовый к установке релиз мода (`ModuleInfo.txt`, `CFG/*.dat`, `Data/Image/*`, `Native/FHDFindQuest.dll`).
- `SOURCE/build_dat.py` — скрипт сборки `Main.dat`, `Rus/Lang.dat`, `Eng/Lang.dat` и `CacheData.dat` из `SOURCE/CFG/*.txt` одной командой (`python3 SOURCE/build_dat.py`).
- `SOURCE/CFG/` — текстовые исходники `Main.txt`, `CacheData.txt`, `Rus_Lang.txt`, `Eng_Lang.txt`.
- `SOURCE/Native/` — исходный код `find_quest.c`, `find_quest.def`, `kernel32.def` и скрипт сборки `build.sh` (Zig `0.17.1`, target `x86-windows-msvc`, freestanding PE32).
- `CHANGELOG.md` — список изменений.
- `SHA256SUMS.txt` — контрольные суммы SHA-256 релизных файлов.

## Сборка DLL из исходников / Building DLL from Source

```bash
cd SOURCE/Native
./build.sh
```
