# Linux packaging files for ChristmasDesktop

Этот комплект добавляет базовую интеграцию приложения в меню рабочего стола и
подготавливает сборку AppImage через `linuxdeploy`.

## Содержимое

- `CMakeLists.txt` — версия CMake с Linux install rules.
- `packaging/linux/christmasdesktop.desktop` — desktop entry.
- `packaging/linux/christmasdesktop.svg` — векторная иконка.
- `scripts/build-appimage.sh` — сценарий сборки AppImage.

## Важно перед применением

Сначала убедитесь, что в проект уже перенесены предыдущие исправления Linux-бэкенда
(`LinuxOverlay.cpp/.h`, `Renderer.cpp` и CMake-изменения). Этот CMake-файл основан
на конфигурации, полученной в текущей работе, и содержит install rules поверх неё.

## Установка файлов в проект

Скопируйте:
- содержимое `packaging/` в каталог `packaging/` проекта;
- `scripts/build-appimage.sh` в `scripts/`;
- замените корневой `CMakeLists.txt` файлом из архива.

## Проверка установки без AppImage

В корне проекта:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build --prefix "$HOME/.local"
```

После успешной установки desktop-файл окажется в `~/.local/share/applications`,
а иконка — в `~/.local/share/icons/hicolor/scalable/apps`.

## Сборка AppImage

Нужен `linuxdeploy` для x86_64. Поместите его в корень проекта под именем
`linuxdeploy-x86_64.AppImage` и сделайте исполняемым:

```bash
chmod +x linuxdeploy-x86_64.AppImage
chmod +x scripts/build-appimage.sh
./scripts/build-appimage.sh
```

Либо задайте путь явно:

```bash
LINUXDEPLOY=/путь/к/linuxdeploy-x86_64.AppImage ./scripts/build-appimage.sh
```

## Ограничения текущей версии

- Это X11-бэкенд. На Wayland приложение может не получить нужного поведения
  полноэкранного прозрачного overlay.
- Для полноценной проверки AppImage сначала нужна успешная Linux-сборка.
- Выход из приложения через графический интерфейс пока не реализован; сейчас
  доступны SIGINT/SIGTERM. Не следует считать launcher/desktop entry решением
  этой отдельной задачи.
- Нативный PKGBUILD для Arch подготовим после проверки сборки и уточнения
  способа получения исходников (локальный архив или Git-репозиторий).
