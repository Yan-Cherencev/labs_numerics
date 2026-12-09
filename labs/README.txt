КАК ПОЛЬЗОВАТЬСЯ

1. Один раз: скопируй vcpkg_installed\x86-windows из старого проекта
   в third_party\x86-windows (см. third_party\README.txt) и закоммить.
2. Visual Studio: File -> Open -> Folder -> корень этого репозитория.
   Пресет win32 выберется сам. Дождись "CMake generation finished".
3. В выпадающем списке запуска выбери лабу (lab0_smoke, lab2_optimization...) и жми запуск.
   Первым делом запусти lab0_smoke: если окно с графиком синуса открылось, всё подключено.

НОВАЯ ЛАБА
- Создай папку labN_название с файлом main.cpp (остальные .cpp и .h рядом подхватятся сами).
- Конфиги кладутся в labN_название\data\ (они копируются рядом с exe).
- Нажми Ctrl+S на CMakeLists.txt (или Project -> Configure Cache): папка добавится.
- В коде: #include "paths.h" и labs::find_file("config.txt") найдёт файл сам.
- Исходники сохраняй в UTF-8.

ГОТОВЫЕ EXE ДЛЯ ПЕРЕНОСА
- Запусти build_release.bat. В папке dist\<лаба>\ лежит всё нужное (exe, dll, конфиги).
  Эту папку можно копировать на флешку и запускать на любом Windows без установки.

В УНИВЕРСИТЕТЕ
- git clone, открыть папку в Visual Studio 2022, запустить. vcpkg и интернет не нужны.
