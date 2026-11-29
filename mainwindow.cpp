#include "mainwindow.h"

#include "pathsdialog.h"
#include "platformsupport.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSystemTrayIcon>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QVBoxLayout>
#include <QStringConverter>

namespace {

#if defined(Q_OS_WIN)
// Иконка трея рисуется программно, чтобы проект не зависел от бинарных
// ресурсов и одинаково собирался на любой ОС.
QIcon makeTrayIcon()
{
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#2d6cdf")));
    painter.drawRoundedRect(QRectF(2.0, 2.0, 60.0, 60.0), 14.0, 14.0);
    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(26);
    painter.setFont(font);
    painter.drawText(pixmap.rect(), Qt::AlignCenter, QStringLiteral("КП"));
    painter.end();
    return QIcon(pixmap);
}
#endif

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_platform(new PlatformSupport(this))
    , m_osLabel(nullptr)
    , m_familyLabel(nullptr)
    , m_versionLabel(nullptr)
    , m_trayLabel(nullptr)
    , m_notifyLabel(nullptr)
    , m_separatorLabel(nullptr)
    , m_buildLabel(nullptr)
    , m_trayButton(nullptr)
    , m_notifyButton(nullptr)
    , m_pathsButton(nullptr)
    , m_linuxButton(nullptr)
    , m_clearButton(nullptr)
    , m_findBar(nullptr)
    , m_findEdit(nullptr)
    , m_findButton(nullptr)
    , m_findCloseButton(nullptr)
    , m_log(nullptr)
    , m_status(nullptr)
    , m_pathsDialog(nullptr)
    , m_tray(nullptr)
    , m_logFileFailed(false)
    , m_forceQuit(false)
{
    setWindowTitle(QStringLiteral("ЛР17 — кроссплатформенное приложение"));
    resize(1000, 820);

    connect(m_platform, &PlatformSupport::logMessage, this, [this](const QString &line) {
        if (m_log)
            log(line);
        else
            m_pendingLog.append(line);
    });

    // Каталог данных разрешается до первого log(): строки [DATA] попадут в
    // буфер и окажутся в журнале после платформенных решений.
    m_platform->dataDir();

    setupUi();
    setupShortcuts();
    m_logFile = m_platform->logFilePath();

    log(QStringLiteral("[SESSION] старт ЛР17, журнал платформенных решений"));
    for (const QString &line : m_platform->startupTrace())
        log(line);
    for (const QString &line : m_pendingLog)
        log(line);
    m_pendingLog.clear();
    log(QStringLiteral("[DATA] файл журнала: %1")
            .arg(QDir::toNativeSeparators(m_logFile)));

    setupTray();
    updatePlatformHeader();
    log(QStringLiteral("[UI] окно готово: кнопки, поиск и горячие клавиши подключены"));
}

MainWindow::~MainWindow()
{
    if (m_tray)
        m_tray->hide();
    qDebug().noquote() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setMinimumSize(940, 700);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(9);

    auto *header = new QFrame(this);
    header->setObjectName(QStringLiteral("headerFrame"));
    header->setStyleSheet(QStringLiteral(
        "QFrame#headerFrame { background: #eef4ff; border: 1px solid #c7d8f5; "
        "border-radius: 8px; }"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(14, 10, 14, 10);

    auto *titleBox = new QVBoxLayout();
    titleBox->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("Кроссплатформенное приложение"), this);
    title->setStyleSheet(QStringLiteral("font-size: 17pt; font-weight: bold; color: #17325c;"));
    auto *subtitle = new QLabel(QStringLiteral(
        "ЛР17 · условная компиляция Q_OS_*, системный трей, QStandardPaths, "
        "QKeySequence::StandardKey"), this);
    subtitle->setStyleSheet(QStringLiteral("color: #446189;"));
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    headerLayout->addLayout(titleBox, 1);

    m_osLabel = new QLabel(this);
    m_osLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_osLabel->setStyleSheet(QStringLiteral("color: #17325c; font-weight: bold;"));
    headerLayout->addWidget(m_osLabel);
    root->addWidget(header);

    auto *platformBox = new QGroupBox(
        QStringLiteral("Текущая платформа и платформенные решения"), this);
    auto *grid = new QGridLayout(platformBox);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(5);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);

    auto addPair = [this, grid](int row, int column, const QString &caption, QLabel *&value) {
        auto *captionLabel = new QLabel(caption, this);
        captionLabel->setStyleSheet(QStringLiteral("color: #5a6472;"));
        value = new QLabel(this);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(captionLabel, row, column);
        grid->addWidget(value, row, column + 1);
    };
    addPair(0, 0, QStringLiteral("Семейство ОС"), m_familyLabel);
    addPair(0, 2, QStringLiteral("Системный трей"), m_trayLabel);
    addPair(1, 0, QStringLiteral("Версия ОС"), m_versionLabel);
    addPair(1, 2, QStringLiteral("Уведомления"), m_notifyLabel);
    addPair(2, 0, QStringLiteral("Разделитель пути"), m_separatorLabel);
    addPair(2, 2, QStringLiteral("Сборка"), m_buildLabel);
    root->addWidget(platformBox);

    auto *actionsBox = new QGroupBox(QStringLiteral("Действия"), this);
    auto *actions = new QGridLayout(actionsBox);
    actions->setHorizontalSpacing(8);
    actions->setVerticalSpacing(6);

    m_trayButton = new QPushButton(QStringLiteral("Свернуть в трей"), this);
    m_trayButton->setToolTip(QStringLiteral(
        "Windows: окно скрывается, иконка остаётся в области уведомлений. "
        "Если трей недоступен — окно сворачивается в панель задач."));
    m_notifyButton = new QPushButton(QStringLiteral("Уведомление"), this);
    m_notifyButton->setToolTip(QStringLiteral(
        "Windows: QSystemTrayIcon::showMessage; Linux: DBus-заглушка и запись в журнал."));
    m_pathsButton = new QPushButton(QStringLiteral("Показать пути"), this);
    m_pathsButton->setToolTip(QStringLiteral(
        "Таблица путей QStandardPaths: данные, настройки, кэш, документы, журнал."));
    m_linuxButton = new QPushButton(QStringLiteral("Эмуляция Linux-ветки"), this);
    m_linuxButton->setToolTip(QStringLiteral(
        "Печатает в журнал ровно те сообщения, которые выдаёт ветка Q_OS_LINUX."));
    m_clearButton = new QPushButton(QStringLiteral("Очистить журнал"), this);

    actions->addWidget(m_trayButton, 0, 0);
    actions->addWidget(m_notifyButton, 0, 1);
    actions->addWidget(m_pathsButton, 0, 2);
    actions->addWidget(m_linuxButton, 1, 0);
    actions->addWidget(m_clearButton, 1, 1);

    auto *hint = new QLabel(QStringLiteral(
        "Горячие клавиши назначаются через QKeySequence::StandardKey: "
        "Ctrl+S — сохранить журнал, Ctrl+N — новый сеанс, Ctrl+F — поиск. "
        "На macOS Qt автоматически подставит Cmd вместо Ctrl."), this);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color: #5a6472;"));
    actions->addWidget(hint, 2, 0, 1, 3);
    root->addWidget(actionsBox);

    auto *logBox = new QGroupBox(QStringLiteral("Журнал платформенных решений"), this);
    auto *logLayout = new QVBoxLayout(logBox);
    logLayout->setSpacing(6);

    m_findBar = new QWidget(this);
    auto *findLayout = new QHBoxLayout(m_findBar);
    findLayout->setContentsMargins(0, 0, 0, 0);
    auto *findCaption = new QLabel(QStringLiteral("Поиск:"), this);
    m_findEdit = new QLineEdit(this);
    m_findEdit->setPlaceholderText(QStringLiteral("текст для поиска по журналу (Ctrl+F)"));
    m_findButton = new QPushButton(QStringLiteral("Найти"), this);
    m_findCloseButton = new QPushButton(QStringLiteral("Закрыть"), this);
    findLayout->addWidget(findCaption);
    findLayout->addWidget(m_findEdit, 1);
    findLayout->addWidget(m_findButton);
    findLayout->addWidget(m_findCloseButton);
    logLayout->addWidget(m_findBar);
    m_findBar->setVisible(false);

    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(600);
    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(9);
    m_log->setFont(monoFont);
    m_log->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background: #101827; color: #d8e6f7; "
        "border: 1px solid #c7d8f5; border-radius: 4px; padding: 4px; "
        "selection-background-color: #2d6cdf; selection-color: #ffffff; }"));
    logLayout->addWidget(m_log, 1);
    root->addWidget(logBox, 1);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_status->setStyleSheet(QStringLiteral("color: #3b4654;"));
    root->addWidget(m_status);

    connect(m_trayButton, &QPushButton::clicked, this, &MainWindow::minimizeToTray);
    connect(m_notifyButton, &QPushButton::clicked, this, &MainWindow::sendNotification);
    connect(m_pathsButton, &QPushButton::clicked, this, &MainWindow::openPathsDialog);
    connect(m_linuxButton, &QPushButton::clicked, this, &MainWindow::emulateLinuxBranch);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::clearJournal);
    connect(m_findButton, &QPushButton::clicked, this, &MainWindow::findNext);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &MainWindow::findNext);
    connect(m_findCloseButton, &QPushButton::clicked, this,
            [this]() { m_findBar->setVisible(false); });
}

void MainWindow::setupShortcuts()
{
    auto *saveAction = new QAction(QStringLiteral("Сохранить журнал"), this);
    saveAction->setObjectName(QStringLiteral("actionSave"));
    saveAction->setShortcut(QKeySequence(QKeySequence::Save));
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveJournal);
    addAction(saveAction);

    auto *newAction = new QAction(QStringLiteral("Новый сеанс"), this);
    newAction->setObjectName(QStringLiteral("actionNew"));
    newAction->setShortcut(QKeySequence(QKeySequence::New));
    connect(newAction, &QAction::triggered, this, &MainWindow::newSession);
    addAction(newAction);

    auto *findAction = new QAction(QStringLiteral("Поиск по журналу"), this);
    findAction->setObjectName(QStringLiteral("actionFind"));
    findAction->setShortcut(QKeySequence(QKeySequence::Find));
    connect(findAction, &QAction::triggered, this, &MainWindow::showFindBar);
    addAction(findAction);

    // QAction обрабатывает настоящие нажатия, а фильтр — программно
    // отправленные QKeyEvent в демонстрационном сценарии, где окно не имеет
    // нативного фокуса. Настоящее нажатие поглощается QAction и сюда не доходит.
    installEventFilter(this);
    if (m_log)
        m_log->installEventFilter(this);
}

void MainWindow::setupTray()
{
#if defined(Q_OS_WIN)
    if (!m_platform->trayAvailable()) {
        log(QStringLiteral("[TRAY] QSystemTrayIcon::isSystemTrayAvailable() = false"));
        log(QStringLiteral("[FALLBACK] иконка трея не создаётся: «Свернуть в трей» "
                           "сворачивает окно в панель задач"));
        return;
    }

    m_tray = new QSystemTrayIcon(makeTrayIcon(), this);
    m_tray->setToolTip(QStringLiteral("ЛР17 — кроссплатформенное приложение"));

    auto *menu = new QMenu(this);
    QAction *showAction = menu->addAction(QStringLiteral("Показать окно"));
    QAction *notifyAction = menu->addAction(QStringLiteral("Уведомление"));
    menu->addSeparator();
    QAction *quitAction = menu->addAction(QStringLiteral("Выход"));
    m_tray->setContextMenu(menu);

    connect(showAction, &QAction::triggered, this, &MainWindow::restoreFromTray);
    connect(notifyAction, &QAction::triggered, this, &MainWindow::sendNotification);
    connect(quitAction, &QAction::triggered, this, [this]() {
        m_forceQuit = true;
        close();
    });
    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger
                    || reason == QSystemTrayIcon::DoubleClick) {
                    restoreFromTray();
                }
            });

    m_tray->show();
    log(QStringLiteral("[TRAY] QSystemTrayIcon создан, иконка показана"));
    log(QStringLiteral("[TRAY] меню иконки: «Показать окно», «Уведомление», «Выход»"));
    log(QStringLiteral("[TRAY] QSystemTrayIcon::supportsMessages() = %1")
            .arg(QSystemTrayIcon::supportsMessages() ? QStringLiteral("true")
                                                     : QStringLiteral("false")));
#else
    log(QStringLiteral("[TRAY] ветка Q_OS_WIN не активна: QSystemTrayIcon не создаётся"));
    log(QStringLiteral("[FALLBACK] «Свернуть в трей» сворачивает окно в панель задач"));
#endif
}

void MainWindow::updatePlatformHeader()
{
    m_osLabel->setText(QStringLiteral("<b>Текущая ОС:</b> %1").arg(m_platform->osVersion()));
    m_familyLabel->setText(m_platform->osFamily());
    m_versionLabel->setText(m_platform->osVersion());
    m_trayLabel->setText(m_platform->trayStatus());
    m_notifyLabel->setText(m_platform->notificationBackend());
    m_separatorLabel->setText(QStringLiteral("\"%1\" (QDir::separator())")
                                  .arg(QString(QDir::separator())));
    m_buildLabel->setText(m_platform->buildSummary());
    m_status->setText(QStringLiteral("Данные: %1   ·   разделитель: \"%2\"   ·   журнал: UTF-8")
                          .arg(QDir::toNativeSeparators(m_platform->dataDir()),
                               QString(QDir::separator())));
}

void MainWindow::log(const QString &line)
{
    if (!m_log)
        return;
    m_log->appendPlainText(line);
    // Журнал всегда показывает последние решения, даже если перед этим
    // пользователь прокрутил его или перешёл к результату поиска.
    m_log->verticalScrollBar()->setValue(m_log->verticalScrollBar()->maximum());
    qDebug().noquote() << line;
    if (!m_logFile.isEmpty())
        writeLogFileLine(line);
}

void MainWindow::writeLogFileLine(const QString &line)
{
    if (m_logFileFailed)
        return;
    QFile file(m_logFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        m_logFileFailed = true;
        qWarning().noquote() << "[LOG] не удалось открыть файл журнала:"
                             << m_logFile << file.errorString();
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss"))
        << QStringLiteral("  ") << line << QLatin1Char('\n');
}

void MainWindow::saveJournal()
{
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss"));
    // Путь собирается вручную с QDir::separator(): на Windows получится «\»,
    // на Linux — «/»; QDir::cleanPath убирает возможные двойные разделители.
    const QString path = QDir::cleanPath(m_platform->dataDir() + QDir::separator()
                                         + QStringLiteral("journal_%1.txt").arg(stamp));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        log(QStringLiteral("[ERROR] не удалось сохранить журнал: %1").arg(file.errorString()));
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << m_log->toPlainText();
    out.flush();
    file.close();

    log(QStringLiteral("[SAVE] %1 (QKeySequence::Save): журнал сохранён: %2 (%3 байт)")
            .arg(QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText),
                 QDir::toNativeSeparators(path))
            .arg(QFileInfo(path).size()));
    m_status->setText(QStringLiteral("Журнал сохранён: %1")
                          .arg(QDir::toNativeSeparators(path)));
}

void MainWindow::newSession()
{
    m_log->clear();
    m_findBar->setVisible(false);
    log(QStringLiteral("[SESSION] %1 (QKeySequence::New): новый сеанс, журнал очищен, "
                       "предыдущие записи остались в файле")
            .arg(QKeySequence(QKeySequence::New).toString(QKeySequence::NativeText)));
    for (const QString &line : m_platform->startupTrace())
        log(line);
    log(QStringLiteral("[DATA] файл журнала: %1")
            .arg(QDir::toNativeSeparators(m_logFile)));
}

void MainWindow::clearJournal()
{
    m_log->clear();
    m_findBar->setVisible(false);
    log(QStringLiteral("[UI] журнал очищен пользователем, файл журнала не изменялся"));
}

void MainWindow::showFindBar()
{
    m_findBar->setVisible(true);
    m_findEdit->setFocus();
    m_findEdit->selectAll();
    log(QStringLiteral("[HOTKEY] %1 (QKeySequence::Find): строка поиска открыта")
            .arg(QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
}

void MainWindow::findNext()
{
    const QString text = m_findEdit->text().trimmed();
    if (text.isEmpty()) {
        m_status->setText(QStringLiteral("Поиск: введите текст запроса"));
        return;
    }

    QTextDocument *document = m_log->document();
    QTextCursor found = document->find(text, m_log->textCursor());
    if (found.isNull()) {
        QTextCursor fromStart = m_log->textCursor();
        fromStart.movePosition(QTextCursor::Start);
        found = document->find(text, fromStart);
    }
    if (found.isNull()) {
        log(QStringLiteral("[FIND] «%1» не найдено в журнале").arg(text));
        return;
    }

    m_log->setTextCursor(found);
    m_log->ensureCursorVisible();
    m_status->setText(QStringLiteral("Поиск: «%1» найдено (строка %2)")
                          .arg(text)
                          .arg(found.blockNumber() + 1));
}

void MainWindow::minimizeToTray()
{
#if defined(Q_OS_WIN)
    if (m_tray && m_tray->isVisible()) {
        hide();
        m_tray->showMessage(QStringLiteral("Кроссплатформенное приложение"),
                            QStringLiteral("Окно свёрнуто в системный трей. "
                                           "Двойной щелчок по иконке вернёт его."),
                            QSystemTrayIcon::Information, 4000);
        log(QStringLiteral("[TRAY] окно скрыто, иконка осталась в области уведомлений"));
        return;
    }
    log(QStringLiteral("[FALLBACK] трей недоступен: окно свёрнуто в панель задач"));
#else
    log(QStringLiteral("[LINUX] сворачивание в трей не выполняется: ветка Q_OS_WIN не активна"));
    log(QStringLiteral("[FALLBACK] окно свёрнуто в панель задач (showMinimized)"));
#endif
    showMinimized();
}

void MainWindow::restoreFromTray()
{
    const bool wasHidden = !isVisible();
    showNormal();
    raise();
    activateWindow();
    if (wasHidden)
        log(QStringLiteral("[TRAY] окно восстановлено из трея"));
}

void MainWindow::sendNotification()
{
    const QString title = QStringLiteral("ЛР17: уведомление");
    const QString body = QStringLiteral("ОС: %1; канал: %2")
                             .arg(m_platform->osFamily(),
                                  m_platform->notificationBackend());

    const PlatformSupport::NotificationResult result =
        m_platform->notify(title, body, m_tray);
    for (const QString &line : result.trace)
        log(line);
    log(QStringLiteral("[NOTIFY] канал: %1, доставлено системой: %2")
            .arg(result.channel,
                 result.systemDelivered ? QStringLiteral("да") : QStringLiteral("нет")));
    m_status->setText(QStringLiteral("Последнее уведомление: %1").arg(result.channel));
}

void MainWindow::emulateLinuxBranch()
{
    log(QStringLiteral("[DEMO] эмуляция ветки Q_OS_LINUX: на этой машине активна %1")
            .arg(m_platform->osFamily()));
    const QStringList trace = m_platform->linuxBranchTrace(
        QStringLiteral("ЛР17: проверка Linux-ветки"),
        QStringLiteral("Уведомление из эмуляции"));
    for (const QString &line : trace)
        log(line);
    m_status->setText(QStringLiteral(
        "Linux-ветка эмулирована логом: ровно те же строки печатает сборка "
        "с активным Q_OS_LINUX"));
}

void MainWindow::openPathsDialog()
{
    if (!m_pathsDialog)
        m_pathsDialog = new PathsDialog(this);

    const QVector<PathEntry> entries = m_platform->pathEntries();
    m_pathsDialog->setEntries(entries, m_platform->osVersion());

    log(QStringLiteral("[PATHS] открыт диалог путей, записей: %1").arg(entries.size()));
    for (const PathEntry &entry : entries) {
        log(QStringLiteral("[PATHS] %1 [%2]: %3%4")
                .arg(entry.title, entry.standardKey,
                     QDir::toNativeSeparators(entry.path),
                     entry.fallback ? QStringLiteral(" (fallback)") : QString()));
    }
    m_status->setText(QStringLiteral(
        "Пути получены через QStandardPaths и отображены в нативном виде (QDir::toNativeSeparators)"));
    m_pathsDialog->open();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_tray && m_tray->isVisible() && !m_forceQuit) {
        hide();
        m_tray->showMessage(QStringLiteral("Кроссплатформенное приложение"),
                            QStringLiteral("Окно скрыто в трей. Выход — через меню иконки."),
                            QSystemTrayIcon::Information, 4000);
        log(QStringLiteral("[TRAY] закрытие окна перехвачено: приложение осталось в трее"));
        event->ignore();
        return;
    }
    log(QStringLiteral("[CLOSE] приложение завершает работу"));
    QWidget::closeEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->matches(QKeySequence::Save)) {
            saveJournal();
            return true;
        }
        if (keyEvent->matches(QKeySequence::New)) {
            newSession();
            return true;
        }
        if (keyEvent->matches(QKeySequence::Find)) {
            showFindBar();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
