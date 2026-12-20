# One Hundred and One Monochrome Mazes

Перенос игры [John Vaughn и IBM, 1983](https://www.old-games.ru/game/5418.html) на C99 и Lua 5.4.8. Карты 101 лабиринта взяты из версии 1.00. Скорость, звуки и длительность анимаций приближены к оригиналу.

## Сборка в Windows 10/11 x64

Распакуйте ZIP полностью. Откройте папку с Makefile в Проводнике, в адресной строке введите cmd и нажмите Enter. Для сборки и запуска выполните одну команду

```cmd
.\mingw64\bin\mingw32-make.exe windows
```

Команда собирает программу из исходников и запускает её. Первой сборке нужен доступ к GitHub. Штатные curl.exe, Windows PowerShell и tar.exe скачивают [w64devkit 1.23.0 x64](https://github.com/skeeto/w64devkit/releases/tag/v1.23.0) (77 МБ), сверяют SHA-256 и распаковывают компилятор в mingw64/w64devkit. Последующие сборки используют локальный GCC. Для автономной подготовки можно заранее распаковать w64devkit-1.23.0.zip в mingw64, чтобы появился mingw64/w64devkit/bin/gcc.exe.

GNU Make, заголовки и библиотека SDL2 2.32.8, Lua и игровые данные уже в репозитории. Make собирает tools/embed.c для преобразования карт, шрифта и сценариев в data.h. Затем GCC компилирует ядро и интерпретатор. Оставьте SDL2.dll рядом с program.exe.

```cmd
.\mingw64\bin\mingw32-make.exe test
.\mingw64\bin\mingw32-make.exe run
.\mingw64\bin\mingw32-make.exe clean
```

Чтобы только собрать игру, выполните `.\mingw64\bin\mingw32-make.exe all`. После сборки игру можно открыть командой `.\program.exe`.

## macOS и Linux

Нужны компилятор C99, GNU Make, ar, Python 3 и SDL2. Для macOS установите Command Line Tools и SDL2 через brew install sdl2. В Debian или Ubuntu выполните sudo apt install build-essential python3 libsdl2-dev.

```sh
make
make run
make test
```

Также доступны make unix и make macos для сборки на текущей системе. Для терминала UTF-8 размером 80 × 25 выполните make terminal и ./build/terminal. Для выхода нажмите Ctrl+C.

## WebAssembly

На macOS или Linux добавьте Zig 0.14.1 в PATH и выполните make web. Откройте build/web/Mazes.html в браузере. Для проверки запустите node tests/web.mjs с Node.js 20 или новее.

## Управление

Нажмите пробел, подождите три секунды и последовательно нажмите 1, 1, 3, N, 1 и Enter. Это тренировка одного игрока на минимальной скорости в первом лабиринте. При появлении стрелки нажмите ↓, затем сразу →. Маркер движется сам. Повтор направления вызывает прыжок. Избегайте воды и доберитесь до выхода справа внизу. Esc до начала движения открывает настройки.

## Код и проверки

- src/core.c связывает C с Lua и строит кадр из 2000 ячеек. Окно и звук используют SDL2, терминал работает через POSIX, браузер использует Canvas и Web Audio.
- game/rules.lua декодирует карты, обрабатывает препятствия и считает очки. game/session.lua управляет меню, временем, очередностью игроков и рекордами.
- tests/check.c проверяет взаимодействие ядра и Lua. tests/check.lua проверяет правила, 101 маршрут и 50 500 действий в тестах свойств.
- tools/import_disk.py позволяет повторно получить данные из оригинального образа FAT12. Материалы игры © IBM Corp. и John Vaughn. Шрифт MDA9.F14 из [коллекции VileR](https://github.com/viler-int10h/vga-text-mode-fonts/tree/master/FONTS/PC-IBM).
- Условия распространения компонентов приведены в vendor/lua/lua.h, vendor/SDL2-win64/LICENSE.txt и mingw64/NOTICE.txt.
