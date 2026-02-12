# GTA5 Fast Killer (C++)

Фоновая утилита на C++ для Windows: регистрирует глобальный бинд и мгновенно завершает `GTA5.exe`.

## Что умеет

- работает фоном через WinAPI (`RegisterHotKey` + message loop);
- по нажатию бинда сразу убивает `GTA5.exe`;
- можно задать свой бинд через аргумент запуска;
- есть режим одноразового убийства процесса (`--kill-now`).

## Сборка (MSVC)

Открой **x64 Native Tools Command Prompt for VS** и выполни:

```bat
cl /EHsc /std:c++17 main.cpp /Fe:gta5_fast_killer.exe
```

## Запуск

По умолчанию бинд: `CTRL+ALT+K`

```bat
gta5_fast_killer.exe
```

С кастомным биндом:

```bat
gta5_fast_killer.exe --hotkey=CTRL+SHIFT+F10
```

Разово убить процесс (без фонового режима):

```bat
gta5_fast_killer.exe --kill-now
```

Справка:

```bat
gta5_fast_killer.exe --help
```

## Формат бинда

`MOD+MOD+KEY`, где:
- модификаторы: `CTRL`, `ALT`, `SHIFT`;
- клавиша: `A-Z`, `0-9`, `F1-F24`.

Примеры: `CTRL+ALT+K`, `CTRL+SHIFT+9`, `ALT+F4`.

## Примечания

- Если бинд не ставится — он уже занят другой программой/системой.
- В один момент времени может работать только один экземпляр утилиты.