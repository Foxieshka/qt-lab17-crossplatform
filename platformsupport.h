#ifndef PLATFORMSUPPORT_H
#define PLATFORMSUPPORT_H

#include <QKeySequence>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

class QApplication;
class QSystemTrayIcon;

// Единая светлая тема Fusion. Нужна, чтобы вид приложения и снимки экрана не
// зависели от тёмной или светлой темы конкретной ОС: Fusion есть во всех
// сборках Qt, а палитра задаётся программно.
void applyApplicationTheme(QApplication &app);

// Одна запись таблицы кроссплатформенных путей: человекочитаемое назначение,
// стандартный ключ QStandardPaths, сам путь и его состояние.
struct PathEntry
{
    QString title;
    QString standardKey;
    QString path;
    bool exists = false;
    bool writable = false;
    bool fallback = false;
};

// Описание одной платформенной горячей клавиши: QKeySequence::StandardKey
// автоматически даёт Ctrl в Windows/Linux и Cmd в macOS.
struct HotkeyEntry
{
    QString action;
    QString standardKey;
    QString nativeText;
    QString portableText;
};

// Платформенный слой приложения. Здесь собраны все решения, зависящие от ОС:
// определение платформы, доступность трея, канал уведомлений, каталог данных
// с обязательным fallback и текст горячих клавиш.
class PlatformSupport : public QObject
{
    Q_OBJECT

public:
    struct NotificationResult
    {
        bool systemDelivered = false;
        QString channel;
        QStringList trace;
    };

    explicit PlatformSupport(QObject *parent = nullptr);

    QString osFamily() const;
    QString osVersion() const;
    QString kernelVersion() const;
    QString buildSummary() const;
    bool trayAvailable() const;
    QString trayStatus() const;
    QString notificationBackend() const;

    // Каталог данных: QStandardPaths -> локальный data/ рядом с exe -> temp.
    // Путь кэшируется, повторные вызовы не создают каталог заново.
    QString dataDir();
    QString logFilePath();

    QVector<PathEntry> pathEntries();
    QVector<HotkeyEntry> hotkeys() const;

    // Журнал платформенных решений, который печатается при старте.
    QStringList startupTrace();

    // Текст, который выдаёт ветка Q_OS_LINUX. На Windows он же используется
    // для демонстрации «как повела бы себя Linux-сборка» без второй ОС.
    QStringList linuxBranchTrace(const QString &summary, const QString &body);

    // Отправка уведомления: на Windows — QSystemTrayIcon::showMessage,
    // на Linux — заглушка DBus с записью в журнал, в остальных случаях — журнал.
    NotificationResult notify(const QString &title, const QString &body,
                              QSystemTrayIcon *trayIcon);

signals:
    void logMessage(const QString &line);

private:
    QString resolveDataDir();

    QString m_dataDir;
    bool m_dataDirResolved = false;
};

#endif // PLATFORMSUPPORT_H
