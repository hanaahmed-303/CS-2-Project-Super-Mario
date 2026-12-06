#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <QSettings>
#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QPushButton>
#include <QList>
#include <algorithm>

class Leaderboard
{
public:
    static void saveScore(const QString &name, int score)
    {
        QSettings settings("CS2Team", "SuperMario");

        QString key = "leaderboard/" +
            QString::fromLatin1(name.toUtf8().toHex());

        int previous = settings.value(key + "/score", 0).toInt();

        settings.setValue(key + "/name", name);

        if (score > previous || !settings.contains(key + "/score"))
            settings.setValue(key + "/score", score);

        settings.sync();
    }

    static void show(QWidget *parent = nullptr)
    {
        struct Entry {
            QString name;
            int score;
        };

        QList<Entry> entries;

        QSettings settings("CS2Team", "SuperMario");
        settings.beginGroup("leaderboard");

        for (const QString &key : settings.childGroups()) {
            entries.append(Entry{
                settings.value(key + "/name").toString(),
                settings.value(key + "/score").toInt()
            });
        }

        std::sort(entries.begin(), entries.end(),
            [](const Entry &a, const Entry &b) {
                if (a.score != b.score)
                    return a.score > b.score;
                return a.name < b.name;
            });

        QDialog dialog(parent);
        dialog.setWindowTitle("SUPER MARIO - HIGH SCORES");
        dialog.resize(500, 400);

        QVBoxLayout *layout = new QVBoxLayout(&dialog);

        QTableWidget *table =
            new QTableWidget(entries.size(), 3, &dialog);

        table->setHorizontalHeaderLabels(
            {"RANK", "PLAYER", "SCORE"});

        table->setEditTriggers(
            QAbstractItemView::NoEditTriggers);

        table->verticalHeader()->hide();
        table->horizontalHeader()->setSectionResizeMode(
            QHeaderView::Stretch);

        for (int i = 0; i < entries.size(); i++) {
            table->setItem(i, 0,
                new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1,
                new QTableWidgetItem(entries[i].name));
            table->setItem(i, 2,
                new QTableWidgetItem(
                    QString::number(entries[i].score)));
        }

        QPushButton *close = new QPushButton("BACK", &dialog);

        layout->addWidget(table);
        layout->addWidget(close);

        QObject::connect(close, &QPushButton::clicked,
                         &dialog, &QDialog::accept);

        dialog.exec();
    }
};

#endif
