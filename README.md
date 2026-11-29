# CrossPlatform — адаптация приложения под две ОС (условная компиляция)

Лабораторная работа №17 по дисциплине «Основы кроссплатформенного
программирования». Приложение показывает, как один и тот же код на Qt 6
собирается и работает на Windows и Linux: платформенные ветки выбираются
директивами `#ifdef Q_OS_WIN` / `#ifdef Q_OS_LINUX`, пути строятся через
`QStandardPaths` и `QDir`, а горячие клавиши — через
`QKeySequence::StandardKey`.

В окне ведётся журнал платформенных решений: какая ветка препроцессора
активна, какая ОС и архитектура, доступен ли системный трей, какой канал
уведомлений выбран, какой разделитель пути используется и какие сочетания
клавиш назначены. Все решения видны пользователю и продублированы в
`qDebug()` и в файл журнала UTF-8.

## Что реализовано

* **Условная компиляция.** `#ifdef Q_OS_WIN` — создание `QSystemTrayIcon`,
  контекстное меню иконки, уведомления `showMessage()`. Ветка
  `#elif defined(Q_OS_LINUX)` — журнал и заглушка вызова DBus
  `org.freedesktop.Notifications.Notify`; `Q_OS_MACOS` и прочие платформы
  получают ветку только с журналом.
* **Проверка доступности трея.** Перед созданием иконки вызывается
  `QSystemTrayIcon::isSystemTrayAvailable()`; при `false` иконка не
  создаётся, а «Свернуть в трей» честно сворачивает окно в панель задач.
  Закрытие окна при работающем трее перехватывается, приложение остаётся
  в области уведомлений, выход — через меню иконки.
* **Горячие клавиши.** `QAction` с `QKeySequence(QKeySequence::Save)`,
  `New`, `Find`: на Windows/Linux это Ctrl+S / Ctrl+N / Ctrl+F, на macOS
  Qt сам подставляет Cmd. Дополнительно `eventFilter` с
  `QKeyEvent::matches()` обрабатывает программно отправленные клавиши в
  демонстрационном сценарии.
* **Кроссплатформенные пути.** Ни одного ручного `C:\...` или `/home/...`:
  `QStandardPaths::AppDataLocation`, `AppConfigLocation`, `CacheLocation`,
  `DocumentsLocation`, `TempLocation`, `HomeLocation`, а для сборки пути —
  `QDir::separator()` и `QDir::cleanPath()`. Для отображения применяется
  `QDir::toNativeSeparators()`.
* **Fallback каталога данных.** Если штатный `AppDataLocation` недоступен
  (нет прав, песочница, съёмный носитель), приложение пробует
  `data/` рядом с исполняемым файлом, затем временный каталог ОС. Проверка
  записи делается пробным файлом; диалогов об ошибке нет, приложение
  продолжает работать.
* **Светлая тема Fusion.** Палитра задаётся программно, поэтому снимки
  экрана и внешний вид не зависят от тёмной/светлой темы ОС и одинаковы
  на Windows и Linux.

## Кнопки и режимы

| Элемент | Действие |
|---|---|
| «Свернуть в трей» | Windows: `hide()` + иконка в области уведомлений; при недоступном трее — `showMinimized()` с записью `[FALLBACK]` |
| «Уведомление» | Windows: `QSystemTrayIcon::showMessage()`; Linux: DBus-заглушка и запись в журнал; иначе — только журнал |
| «Показать пути» | Немодальный диалог с таблицей путей `QStandardPaths`, флагами «есть/запись» и подсветкой строки fallback |
| «Эмуляция Linux-ветки» | Печатает в журнал ровно те строки, которые выводит сборка с `Q_OS_LINUX` (демонстрация без второй ОС) |
| «Очистить журнал» | Очищает панель журнала; файл журнала не изменяется |
| «Найти» / «Закрыть» | Поиск по журналу и закрытие строки поиска |

| Горячая клавиша | Действие |
|---|---|
| Ctrl+S (`QKeySequence::Save`) | сохранить журнал в `dataDir/journal_<дата>_<время>.txt` |
| Ctrl+N (`QKeySequence::New`) | новый сеанс: очистить панель и заново напечатать платформенные решения |
| Ctrl+F (`QKeySequence::Find`) | открыть строку поиска по журналу |

На macOS те же `StandardKey` дают Cmd+S, Cmd+N, Cmd+F — код не меняется.

## Различия Windows и Linux

| Решение | Windows | Linux |
|---|---|---|
| Ветка препроцессора | `Q_OS_WIN` | `Q_OS_LINUX` |
| Системный трей | `QSystemTrayIcon` + меню иконки | иконка не создаётся |
| Уведомления | `QSystemTrayIcon::showMessage()` | заглушка DBus + журнал |
| Каталог данных | `%APPDATA%\SKFU\CrossPlatform` | `~/.local/share/SKFU/CrossPlatform` |
| Разделитель пути | `\` (`QDir::separator()`) | `/` |
| Горячие клавиши | Ctrl+S/N/F | Ctrl+S/N/F |
| Закрытие окна | скрывается в трей | обычное закрытие |
| Консоль `qDebug()` | локальная кодовая страница при перенаправлении | UTF-8 |

Кодировки: исходники компилируются как UTF-8 (`/utf-8` для MSVC), внутри
`QString` хранит UTF-16, файл журнала и копия журнала пишутся в UTF-8 без
BOM через `QTextStream::setEncoding(QStringConverter::Utf8)`.

## Требования

* Qt 6.x (модуль `widgets`), подойдёт и Qt 5.15;
* компилятор с C++17 (MSVC 2019/2022, MinGW, GCC, Clang);
* qmake.

## Сборка

### Qt Creator

1. `Файл → Открыть файл или проект…` → `CrossPlatform.pro`.
2. Выбрать kit с Qt 6 и C++17.
3. `Сборка → Очистить проект`, затем `Сборка → Пересобрать проект`.

### Командная строка, Windows (MSVC)

```bat
call "C:\Qt\6.8.3\msvc2022_64\bin\qmake.exe" CrossPlatform.pro
nmake
```

### Linux/macOS

```sh
qmake CrossPlatform.pro
make -j4
```

## Запуск

```bat
build\CrossPlatform.exe
```

Данные приложения по умолчанию лежат в стандартном каталоге. Для
демонстрации внутри проекта каталог можно переопределить:

```bat
set APP_DATA_DIR=%CD%\data
build\CrossPlatform.exe
```

```sh
APP_DATA_DIR="$PWD/data" ./CrossPlatform
```

Переменная `APP_DATA_DIR` — это удобный override для тестов и песочницы;
при её отсутствии работает обычный `QStandardPaths` с fallback.

## Пример журнала

```
[SESSION] старт ЛР17, журнал платформенных решений
[PLATFORM] активная ветка препроцессора: Q_OS_WIN
[PLATFORM] ОС: Windows 11 Version 25H2, ядро: winnt 10.0.26200, архитектура: x86_64
[PLATFORM] сборка: Qt 6.8.3 · MSVC 1952 · x86_64
[PLATFORM] разделитель пути QDir::separator(): "\"
[PLATFORM] системный трей: доступен, сообщения поддерживаются
[PLATFORM] канал уведомлений: QSystemTrayIcon::showMessage (Windows)
[HOTKEY] Сохранить журнал: Ctrl+S (QKeySequence::Save, portable: Ctrl+S)
[HOTKEY] Новый сеанс: Ctrl+N (QKeySequence::New, portable: Ctrl+N)
[HOTKEY] Поиск по журналу: Ctrl+F (QKeySequence::Find, portable: Ctrl+F)
[ENCODING] исходники UTF-8 (/utf-8), строки QString — UTF-16, файл журнала — UTF-8 без BOM
[DATA] источник каталога: APP_DATA_DIR
[DATA] каталог данных: C:\...\Лабораторная 17\crossplatform\data
[DATA] каталог доступен для записи (проверено пробным файлом)
[TRAY] QSystemTrayIcon создан, иконка показана
[NOTIFY] Windows: показано системное уведомление через трей
[TRAY] окно скрыто, иконка осталась в области уведомлений
[TRAY] окно восстановлено из трея
[PATHS] Рабочий каталог данных [dataDir() с fallback]: C:\...\crossplatform\data (fallback)
[SAVE] Ctrl+S (QKeySequence::Save): журнал сохранён: C:\...\data\journal_20261129_122934.txt (3525 байт)
[LINUX] активна ветка Q_OS_LINUX: QSystemTrayIcon не создаётся
[LINUX][DBUS] org.freedesktop.Notifications.Notify(app_name="CrossPlatform", summary="ЛР17: проверка Linux-ветки", body="Уведомление из эмуляции")
```

Если штатный каталог недоступен, в журнале появляется:

```
[DATA] источник каталога: QStandardPaths::AppDataLocation
[FALLBACK] штатный каталог недоступен, использован локальный data/ рядом с исполняемым файлом
```

## Структура проекта

```
crossplatform/
├── .gitignore
├── README.md
├── CrossPlatform.pro
├── main.cpp
├── platformsupport.h
├── platformsupport.cpp
├── pathsdialog.h
├── pathsdialog.cpp
├── mainwindow.h
└── mainwindow.cpp
```

## Замечания

* `PlatformSupport` — единственное место, где код зависит от ОС. Остальные
  классы работают с уже готовыми решениями (строки, пути, канал
  уведомлений), поэтому платформенных `#ifdef` в окне почти нет.
* На Linux модуль QtDBus в учебной сборке не подключён, поэтому ветка
  `Q_OS_LINUX` пишет вызов `org.freedesktop.Notifications.Notify` в журнал:
  это заглушка, полностью повторяющая формат реального вызова.
* `QSystemTrayIcon::isSystemTrayAvailable()` проверяется ещё до создания
  иконки: на серверах без панели задач и в некоторых RDP-сессиях трея нет,
  и приложение не должно падать.
* `QDir::separator()` нужен только там, где путь склеивается вручную; для
  остальных случаев достаточно `QDir::filePath()` — он сам подставляет
  правильный разделитель.
* Артефакты сборки (`build/`, `data/`), папки `shots/` и `_harness/` в
  репозиторий не входят.
