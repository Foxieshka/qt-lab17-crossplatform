#include "pathsdialog.h"

#include <QClipboard>
#include <QDir>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

PathsDialog::PathsDialog(QWidget *parent)
    : QDialog(parent)
    , m_table(nullptr)
    , m_osLabel(nullptr)
    , m_hint(nullptr)
{
    setWindowTitle(QStringLiteral("Кроссплатформенные пути — ЛР17"));
    resize(980, 560);
    setSizeGripEnabled(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("<b>Пути приложения: QStandardPaths и QDir</b>"), this);
    title->setStyleSheet(QStringLiteral("font-size: 14pt;"));
    root->addWidget(title);

    m_osLabel = new QLabel(this);
    m_osLabel->setWordWrap(true);
    m_osLabel->setStyleSheet(QStringLiteral("color: #444;"));
    root->addWidget(m_osLabel);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({QStringLiteral("Назначение"),
                                        QStringLiteral("Ключ QStandardPaths"),
                                        QStringLiteral("Путь"),
                                        QStringLiteral("Есть"),
                                        QStringLiteral("Запись")});
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    m_table->setWordWrap(false);
    m_table->setTextElideMode(Qt::ElideMiddle);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->setColumnWidth(0, 210);
    m_table->setColumnWidth(1, 220);
    root->addWidget(m_table, 1);

    auto *note = new QLabel(QStringLiteral(
        "Пути получены из QStandardPaths и QCoreApplication::applicationDirPath(). "
        "Для отображения применён QDir::toNativeSeparators(): на Windows — «\\», на Linux — «/». "
        "Жёлтым выделена строка, где сработал fallback."),
        this);
    note->setWordWrap(true);
    note->setStyleSheet(QStringLiteral("color: #555;"));
    root->addWidget(note);

    auto *buttons = new QHBoxLayout();
    m_hint = new QLabel(this);
    m_hint->setStyleSheet(QStringLiteral("color: #2d6cdf;"));
    buttons->addWidget(m_hint, 1);

    auto *copyButton = new QPushButton(QStringLiteral("Копировать в буфер"), this);
    auto *closeButton = new QPushButton(QStringLiteral("Закрыть"), this);
    buttons->addWidget(copyButton);
    buttons->addWidget(closeButton);
    root->addLayout(buttons);

    connect(copyButton, &QPushButton::clicked, this, &PathsDialog::copyToClipboard);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

void PathsDialog::setEntries(const QVector<PathEntry> &entries, const QString &osSummary)
{
    m_entries = entries;
    m_osLabel->setText(QStringLiteral("Текущая ОС: %1. Строк в таблице: %2.")
                           .arg(osSummary)
                           .arg(entries.size()));
    m_hint->clear();

    m_table->setRowCount(entries.size());
    for (int row = 0; row < entries.size(); ++row) {
        const PathEntry &entry = entries.at(row);

        auto *titleItem = new QTableWidgetItem(entry.title);
        auto *keyItem = new QTableWidgetItem(entry.standardKey);
        auto *pathItem = new QTableWidgetItem(QDir::toNativeSeparators(entry.path));
        pathItem->setToolTip(QDir::toNativeSeparators(entry.path));
        auto *existsItem = new QTableWidgetItem(entry.exists ? QStringLiteral("да")
                                                            : QStringLiteral("нет"));
        auto *writeItem = new QTableWidgetItem(entry.writable ? QStringLiteral("да")
                                                              : QStringLiteral("нет"));
        existsItem->setTextAlignment(Qt::AlignCenter);
        writeItem->setTextAlignment(Qt::AlignCenter);

        if (entry.fallback) {
            const QColor background(QStringLiteral("#fff4d6"));
            for (QTableWidgetItem *item : {titleItem, keyItem, pathItem, existsItem, writeItem})
                item->setBackground(background);
            pathItem->setForeground(QColor(QStringLiteral("#9a5b00")));
            pathItem->setToolTip(QStringLiteral("Сработал fallback: %1")
                                     .arg(QDir::toNativeSeparators(entry.path)));
        }

        m_table->setItem(row, 0, titleItem);
        m_table->setItem(row, 1, keyItem);
        m_table->setItem(row, 2, pathItem);
        m_table->setItem(row, 3, existsItem);
        m_table->setItem(row, 4, writeItem);
    }
}

void PathsDialog::copyToClipboard()
{
    QStringList lines;
    lines << QStringLiteral("Пути приложения (ЛР17)");
    for (const PathEntry &entry : m_entries) {
        lines << QStringLiteral("%1 [%2]: %3 (есть: %4, запись: %5)")
                     .arg(entry.title, entry.standardKey,
                          QDir::toNativeSeparators(entry.path),
                          entry.exists ? QStringLiteral("да") : QStringLiteral("нет"),
                          entry.writable ? QStringLiteral("да") : QStringLiteral("нет"));
    }
    QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    m_hint->setText(QStringLiteral("Скопировано строк: %1").arg(m_entries.size()));
}
