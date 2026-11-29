#ifndef PATHSDIALOG_H
#define PATHSDIALOG_H

#include <QDialog>
#include <QVector>

#include "platformsupport.h"

class QLabel;
class QTableWidget;

// Немодальное окно-таблица со всеми путями приложения. Открывается через
// QDialog::open(): событийный цикл продолжает работать, поэтому диалог можно
// снять вместе с главным окном и он не блокирует демонстрационный сценарий.
class PathsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PathsDialog(QWidget *parent = nullptr);

    void setEntries(const QVector<PathEntry> &entries, const QString &osSummary);

private slots:
    void copyToClipboard();

private:
    QTableWidget *m_table;
    QLabel *m_osLabel;
    QLabel *m_hint;
    QVector<PathEntry> m_entries;
};

#endif // PATHSDIALOG_H
