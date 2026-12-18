# Showcase Utilities (автор: wolyxx)

Мод для Geometry Dash на Geode SDK: Show Hitboxes (с трейлом и независимым Trail TPS), No End Screen, No End Shake.

## Структура
- `mod.json`, `CMakeLists.txt`, `.github/workflows/build.yml`
- `src/Config.*` — кэш настроек (горячие пути не ходят в Mod::getSettingValue)
- `src/Hitboxes.cpp` — хитбоксы, трейл по накопителю времени (`m_trailAccumulator`, интервал `1 / trailTPS`)
- `src/NoEnd.cpp` — No End Screen и No End Shake
- `src/ui/*` — GUI в стиле ванильной GD (главное окно, окно настроек по шестерёнке)
- `src/PauseHook.cpp` — кнопка `Showcase` в паузе
- `src/Main.cpp` — открытие GUI из настроек Geode

## Сборка локально
1. Установить Geode CLI и SDK (`geode sdk install`, `geode sdk install-binaries`).
2. `geode build` в корне проекта. Готовый `.geode` лежит в `build/`.

## Сборка на GitHub
Запушить репозиторий — `.github/workflows/build.yml` соберёт Windows / macOS / Android и положит `.geode` в артефакт "Build Output".

## Проверка в игре
1. Пауза -> кнопка `Showcase` (или Geode -> мод -> Settings -> `Open Showcase GUI` -> Apply).
2. Show Hitboxes ON, шестерёнка -> Trail: включить Hitbox Trail, ввести Trail TPS (например 5000) и длину.
3. No End Screen / No End Shake: пройти уровень и убедиться, что окно скрыто и камера не трясётся, а иконка всё так же затягивается в стенку.
