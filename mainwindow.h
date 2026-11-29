#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QStringList>
#include <QWidget>

class PlatformSupport;
class PathsDialog;
class QCloseEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSystemTrayIcon;

// Главное окно ЛР17: журнал платформенных решений, кнопки «Свернуть в трей»,
// «Уведомление», «Показать пути», эмуляция Linux-ветки и горячие клавиши.
class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Демонстрационный сценарий возвращает окно из трея тем же методом,
    // который вызывается по двойному щелчку на иконке.
    void restoreFromTray();

public slots:
    void log(const QString &line);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void minimizeToTray();
    void sendNotification();
    void openPathsDialog();
    void emulateLinuxBranch();
    void saveJournal();
    void newSession();
    void clearJournal();
    void showFindBar();
    void findNext();

private:
    void setupUi();
    void setupShortcuts();
    void setupTray();
    void updatePlatformHeader();
    void writeLogFileLine(const QString &line);

    PlatformSupport *m_platform;
    QLabel *m_osLabel;
    QLabel *m_familyLabel;
    QLabel *m_versionLabel;
    QLabel *m_trayLabel;
    QLabel *m_notifyLabel;
    QLabel *m_separatorLabel;
    QLabel *m_buildLabel;
    QPushButton *m_trayButton;
    QPushButton *m_notifyButton;
    QPushButton *m_pathsButton;
    QPushButton *m_linuxButton;
    QPushButton *m_clearButton;
    QWidget *m_findBar;
    QLineEdit *m_findEdit;
    QPushButton *m_findButton;
    QPushButton *m_findCloseButton;
    QPlainTextEdit *m_log;
    QLabel *m_status;
    PathsDialog *m_pathsDialog;
    QSystemTrayIcon *m_tray;
    QStringList m_pendingLog;
    QString m_logFile;
    bool m_logFileFailed;
    bool m_forceQuit;
};

#endif // MAINWINDOW_H
