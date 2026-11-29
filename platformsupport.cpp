#include "platformsupport.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPalette>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QSystemTrayIcon>
#include <QSysInfo>

void applyApplicationTheme(QApplication &app)
{
    if (QStyle *style = QStyleFactory::create(QStringLiteral("Fusion")))
        app.setStyle(style);

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#f3f6fb")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#1b2430")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#f0f4fa")));
    palette.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#1b2430")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#1b2430")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#e6ecf5")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#1b2430")));
    palette.setColor(QPalette::BrightText, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::Link, QColor(QStringLiteral("#2d6cdf")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#2d6cdf")));
    palette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#8a95a5")));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(QStringLiteral("#9aa4b2")));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(QStringLiteral("#9aa4b2")));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(QStringLiteral("#9aa4b2")));
    app.setPalette(palette);
}

namespace {

// Проверка каталога «создан и реально доступен на запись». Одного mkpath мало:
// в песочнице каталог может создаться, а запись в него — быть запрещена.
bool ensureWritableDir(const QString &path)
{
    if (path.isEmpty())
        return false;
    if (!QDir().mkpath(path))
        return false;

    QFile probe(QDir(path).filePath(QStringLiteral(".write_probe")));
    if (!probe.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const bool written = probe.write("ok") == 2;
    probe.close();
    probe.remove();
    return written;
}

} // namespace

PlatformSupport::PlatformSupport(QObject *parent)
    : QObject(parent)
{
}

QString PlatformSupport::osFamily() const
{
#if defined(Q_OS_WIN)
    return QStringLiteral("Windows");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("Linux");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("macOS");
#elif defined(Q_OS_UNIX)
    return QStringLiteral("Unix");
#else
    return QStringLiteral("неизвестная платформа");
#endif
}

QString PlatformSupport::osVersion() const
{
    const QString pretty = QSysInfo::prettyProductName();
    if (!pretty.isEmpty())
        return pretty;
    return QSysInfo::productType() + QLatin1Char(' ') + QSysInfo::productVersion();
}

QString PlatformSupport::kernelVersion() const
{
    return QSysInfo::kernelType() + QLatin1Char(' ') + QSysInfo::kernelVersion();
}

QString PlatformSupport::buildSummary() const
{
    QString compiler;
#if defined(Q_CC_MSVC)
    compiler = QStringLiteral("MSVC %1").arg(QString::number(_MSC_VER));
#elif defined(Q_CC_CLANG)
    compiler = QStringLiteral("Clang %1").arg(QString::fromLatin1(__clang_version__));
#elif defined(Q_CC_GNU)
    compiler = QStringLiteral("GCC %1").arg(QString::fromLatin1(__VERSION__));
#else
    compiler = QStringLiteral("неизвестный компилятор");
#endif
    return QStringLiteral("Qt %1 · %2 · %3")
        .arg(QString::fromLatin1(QT_VERSION_STR), compiler,
             QSysInfo::currentCpuArchitecture());
}

bool PlatformSupport::trayAvailable() const
{
    return QSystemTrayIcon::isSystemTrayAvailable();
}

QString PlatformSupport::trayStatus() const
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return QStringLiteral("недоступен: QSystemTrayIcon::isSystemTrayAvailable() = false");
    if (!QSystemTrayIcon::supportsMessages())
        return QStringLiteral("доступен, но QSystemTrayIcon::supportsMessages() = false");
    return QStringLiteral("доступен, сообщения поддерживаются");
}

QString PlatformSupport::notificationBackend() const
{
#if defined(Q_OS_WIN)
    return QStringLiteral("QSystemTrayIcon::showMessage (Windows)");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("DBus org.freedesktop.Notifications (заглушка) + журнал");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("QSystemTrayIcon::showMessage (macOS)");
#else
    return QStringLiteral("только журнал qDebug()");
#endif
}

QString PlatformSupport::resolveDataDir()
{
    // 1. Явное переопределение для демонстрации и тестов.
    const QString override = qEnvironmentVariable("APP_DATA_DIR").trimmed();
    QString candidate = override;
    QString source = QStringLiteral("APP_DATA_DIR");

    // 2. Штатный кроссплатформенный каталог: %APPDATA% на Windows,
    //    ~/.local/share на Linux, ~/Library/Application Support на macOS.
    if (candidate.isEmpty()) {
        const QString standard = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (!standard.isEmpty()) {
            candidate = standard;
            source = QStringLiteral("QStandardPaths::AppDataLocation");
        }
    }

    // 3. Если QStandardPaths ничего не вернул, остаётся домашний каталог.
    if (candidate.isEmpty()) {
        candidate = QDir(QDir::homePath()).filePath(QStringLiteral(".local/share/SKFU/CrossPlatform"));
        source = QStringLiteral("домашний каталог (аналог XDG_DATA_HOME)");
    }

    QString result = QDir::cleanPath(candidate);
    QString note;
    bool fallback = false;

    if (!ensureWritableDir(result)) {
        // 4. Fallback рядом с исполняемым файлом: работает и в песочнице,
        //    и на флешке, и на машине без прав на %APPDATA%.
        const QString local = QDir(QCoreApplication::applicationDirPath())
                                  .filePath(QStringLiteral("data"));
        if (ensureWritableDir(local)) {
            result = QDir::cleanPath(local);
            fallback = true;
            note = QStringLiteral("штатный каталог недоступен, использован локальный data/ "
                                  "рядом с исполняемым файлом");
        } else {
            // 5. Последний рубеж — временный каталог ОС.
            const QString temp = QDir(QDir::tempPath())
                                     .filePath(QStringLiteral("crossplatform-lab17/data"));
            if (ensureWritableDir(temp)) {
                result = QDir::cleanPath(temp);
                fallback = true;
                note = QStringLiteral("локальный data/ недоступен, использован временный каталог ОС");
            } else {
                note = QStringLiteral("запись недоступна ни в один каталог, журнал ведётся только в памяти");
            }
        }
    }

    m_dataDir = result;
    m_dataDirResolved = true; // выставляем до emit: обработчик снова спросит dataDir()

    emit logMessage(QStringLiteral("[DATA] источник каталога: %1").arg(source));
    emit logMessage(QStringLiteral("[DATA] каталог данных: %1")
                        .arg(QDir::toNativeSeparators(result)));
    if (!note.isEmpty())
        emit logMessage(QStringLiteral("[FALLBACK] %1").arg(note));
    else
        emit logMessage(QStringLiteral("[DATA] каталог доступен для записи "
                                       "(проверено пробным файлом)"));
    return result;
}

QString PlatformSupport::dataDir()
{
    if (!m_dataDirResolved)
        return resolveDataDir();
    return m_dataDir;
}

QString PlatformSupport::logFilePath()
{
    return QDir(dataDir()).filePath(QStringLiteral("lab17_journal.log"));
}

QVector<PathEntry> PlatformSupport::pathEntries()
{
    QVector<PathEntry> entries;
    const QString effectiveData = QDir::cleanPath(dataDir());

    auto add = [&entries](const QString &title, const QString &standardKey,
                          const QString &path, bool fallback) {
        PathEntry entry;
        entry.title = title;
        entry.standardKey = standardKey;
        entry.path = QDir::fromNativeSeparators(path);
        entry.exists = QFileInfo(path).exists();
        entry.writable = QFileInfo(path).isWritable();
        entry.fallback = fallback;
        entries.append(entry);
    };

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    add(QStringLiteral("Данные приложения"), QStringLiteral("AppDataLocation"),
        appData, QDir::cleanPath(appData) != effectiveData);

    add(QStringLiteral("Настройки"), QStringLiteral("AppConfigLocation"),
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation), false);
    add(QStringLiteral("Кэш"), QStringLiteral("CacheLocation"),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation), false);
    add(QStringLiteral("Документы"), QStringLiteral("DocumentsLocation"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), false);
    add(QStringLiteral("Временный каталог"), QStringLiteral("TempLocation"),
        QStandardPaths::writableLocation(QStandardPaths::TempLocation), false);
    add(QStringLiteral("Домашний каталог"), QStringLiteral("HomeLocation"),
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation), false);
    add(QStringLiteral("Каталог программы"), QStringLiteral("applicationDirPath()"),
        QCoreApplication::applicationDirPath(), false);
    add(QStringLiteral("Рабочий каталог данных"), QStringLiteral("dataDir() с fallback"),
        effectiveData, QDir::cleanPath(appData) != effectiveData);
    add(QStringLiteral("Файл журнала"), QStringLiteral("dataDir() + QDir::separator()"),
        logFilePath(), false);

    return entries;
}

QVector<HotkeyEntry> PlatformSupport::hotkeys() const
{
    const struct
    {
        const char *action;
        QKeySequence::StandardKey key;
        const char *name;
    } definitions[] = {
        {"Сохранить журнал", QKeySequence::Save, "QKeySequence::Save"},
        {"Новый сеанс", QKeySequence::New, "QKeySequence::New"},
        {"Поиск по журналу", QKeySequence::Find, "QKeySequence::Find"},
    };

    QVector<HotkeyEntry> result;
    result.reserve(int(sizeof(definitions) / sizeof(definitions[0])));
    for (const auto &definition : definitions) {
        HotkeyEntry entry;
        entry.action = QString::fromUtf8(definition.action);
        entry.standardKey = QString::fromLatin1(definition.name);
        entry.nativeText = QKeySequence(definition.key).toString(QKeySequence::NativeText);
        entry.portableText = QKeySequence(definition.key).toString(QKeySequence::PortableText);
        result.append(entry);
    }
    return result;
}

QStringList PlatformSupport::startupTrace()
{
    QStringList lines;

#if defined(Q_OS_WIN)
    lines << QStringLiteral("[PLATFORM] активная ветка препроцессора: Q_OS_WIN");
#elif defined(Q_OS_LINUX)
    lines << QStringLiteral("[PLATFORM] активная ветка препроцессора: Q_OS_LINUX");
#elif defined(Q_OS_MACOS)
    lines << QStringLiteral("[PLATFORM] активная ветка препроцессора: Q_OS_MACOS");
#else
    lines << QStringLiteral("[PLATFORM] активная ветка препроцессора: другая ОС (Q_OS_UNIX)");
#endif

    lines << QStringLiteral("[PLATFORM] ОС: %1, ядро: %2, архитектура: %3")
                 .arg(osVersion(), kernelVersion(), QSysInfo::currentCpuArchitecture());
    lines << QStringLiteral("[PLATFORM] сборка: %1").arg(buildSummary());
    lines << QStringLiteral("[PLATFORM] разделитель пути QDir::separator(): \"%1\"")
                 .arg(QString(QDir::separator()));
    lines << QStringLiteral("[PLATFORM] системный трей: %1").arg(trayStatus());
    lines << QStringLiteral("[PLATFORM] канал уведомлений: %1").arg(notificationBackend());

    const QVector<HotkeyEntry> keys = hotkeys();
    for (const HotkeyEntry &entry : keys) {
        lines << QStringLiteral("[HOTKEY] %1: %2 (%3, portable: %4)")
                     .arg(entry.action, entry.nativeText, entry.standardKey, entry.portableText);
    }

    lines << QStringLiteral("[ENCODING] исходники UTF-8 (/utf-8), строки QString — UTF-16, "
                            "файл журнала — UTF-8 без BOM");
    return lines;
}

QStringList PlatformSupport::linuxBranchTrace(const QString &summary, const QString &body)
{
    // Эти же строки печатает ветка Q_OS_LINUX в notify(): демонстрация на Windows
    // показывает ровно то, что увидел бы пользователь Linux-сборки.
    QStringList lines;
    lines << QStringLiteral("[LINUX] активна ветка Q_OS_LINUX: QSystemTrayIcon не создаётся");
    lines << QStringLiteral("[LINUX][DBUS] org.freedesktop.Notifications.Notify("
                            "app_name=\"CrossPlatform\", summary=\"%1\", body=\"%2\")")
                 .arg(summary, body);
    lines << QStringLiteral("[LINUX][DBUS] заглушка: модуль QtDBus в учебной сборке не подключён, "
                            "ответ интерфейса не ожидается");
    lines << QStringLiteral("[LINUX] данные приложения: %1")
                 .arg(QDir::toNativeSeparators(
                     QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
    lines << QStringLiteral("[LINUX] журнал платформенных решений продублирован в qDebug() "
                            "(stderr), файл — UTF-8");
    return lines;
}

PlatformSupport::NotificationResult PlatformSupport::notify(const QString &title,
                                                            const QString &body,
                                                            QSystemTrayIcon *trayIcon)
{
    NotificationResult result;

#if defined(Q_OS_WIN)
    if (trayIcon && QSystemTrayIcon::supportsMessages() && trayIcon->isVisible()) {
        trayIcon->showMessage(title, body, QSystemTrayIcon::Information, 5000);
        result.systemDelivered = true;
        result.channel = QStringLiteral("QSystemTrayIcon::showMessage");
        result.trace << QStringLiteral("[NOTIFY] Windows: показано системное уведомление через трей");
    } else if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        result.channel = QStringLiteral("журнал (fallback: трей недоступен)");
        result.trace << QStringLiteral("[FALLBACK] QSystemTrayIcon::isSystemTrayAvailable() = false");
        result.trace << QStringLiteral("[FALLBACK] уведомление выведено только в журнал");
    } else {
        result.channel = QStringLiteral("журнал (fallback: иконка трея не создана)");
        result.trace << QStringLiteral("[FALLBACK] иконка трея не создана, showMessage не вызывается");
    }
#elif defined(Q_OS_LINUX)
    Q_UNUSED(trayIcon)
    result.channel = QStringLiteral("DBus (заглушка) + журнал");
    result.trace = linuxBranchTrace(title, body);
    result.trace << QStringLiteral("[LINUX] уведомление продублировано в журнал приложения");
#elif defined(Q_OS_MACOS)
    Q_UNUSED(trayIcon)
    result.channel = QStringLiteral("журнал (macOS)");
    result.trace << QStringLiteral("[MAC] ветка Q_OS_MACOS: уведомление записано в журнал, "
                                   "Cmd-сочетания подставлены QKeySequence");
#else
    Q_UNUSED(trayIcon)
    result.channel = QStringLiteral("журнал (платформа без трея)");
    result.trace << QStringLiteral("[OTHER] платформа без системного трея: уведомление в журнал");
#endif

    return result;
}
