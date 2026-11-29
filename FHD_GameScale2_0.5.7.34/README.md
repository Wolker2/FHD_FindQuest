# FHD_GameScale2 (NoBH)

Модификация **FHD_GameScale2 0.5.7.34** для **Space Rangers HD: A War Apart (Космические рейнджеры HD)** с отключением масштабирования интерфейса, шрифтов и всплывающих подсказок внутри чёрных дыр (аркадный бой).

---

## Что изменено

* В исходном коде `SOURCE/global_ui.inc` (функция `native_screen_layout`) добавлены исключения для форм чёрных дыр **`AB`** и **`LoadAB`**.
* Плагин `Native/FHD_GameScale2.XenoPlugin.dll` пересобран напрямую из исходников через `SOURCE/build.sh`.
* Пока игрок находится в чёрной дыре, интерфейс, нижняя панель, шрифты и всплывающие подсказки остаются в исходном масштабе **100%**.
* После выхода из чёрной дыры масштабирование интерфейса, диалогов, правительства и миникарты продолжает работать штатно.

---

## Структура мода

* `Mods/FHD_MODS/FHD_GameScale2/CFG/` — `CacheData.dat`
* `Mods/FHD_MODS/FHD_GameScale2/DATA/` — шрифты (`Fonts/`) и графика радара (`Radar/`)
* `Mods/FHD_MODS/FHD_GameScale2/Native/` — собранный плагин `FHD_GameScale2.XenoPlugin.dll` и `FHD_GameScale2.XenoPlugin.ini`
* `Mods/FHD_MODS/FHD_GameScale2/SOURCE/` — полный исходный код плагина, шрифтов и скрипты сборки (`build.sh`)
* `Mods/FHD_MODS/FHD_GameScale2/ModuleInfo.txt` — метаданные мода

---

## Установка

> **Требование:** установленный **XenoNativeLoader** (в этот репозиторий не включён).

1. Скопируйте папку `Mods/FHD_MODS/FHD_GameScale2/` в папку `Mods/FHD_MODS/` вашей игры с заменой файлов.
2. Включите **`FHD_GameScale2`** в лаунчере/менеджере модов.
3. Запустите игру.

---

## Сборка из исходников

```bash
cd Mods/FHD_MODS/FHD_GameScale2/SOURCE
./build.sh
```

---

## Контрольная сумма (SHA-256)

| Файл | SHA-256 |
| :--- | :--- |
| `Mods/FHD_MODS/FHD_GameScale2/Native/FHD_GameScale2.XenoPlugin.dll` | `01ea3d47a58ff43a23438d0c96dfda5d125294a375fb8e450c2b1e58defe2a62` |
