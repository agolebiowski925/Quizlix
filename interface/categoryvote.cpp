#include "categoryvote.h"
#include "ui_categoryvote.h"

#include "responsiveui.h"
#include <QStyle>

CategoryVote::CategoryVote(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CategoryVote)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);
    connect(ui->category1Button, &QPushButton::clicked, this, [this]() {
        handleVote(0);
    });

    connect(ui->category2Button, &QPushButton::clicked, this, [this]() {
        handleVote(1);
    });

    connect(ui->category3Button, &QPushButton::clicked, this, [this]() {
        handleVote(2);
    });

    connect(ui->category4Button, &QPushButton::clicked, this, [this]() {
        handleVote(3);
    });

    connect(ui->counterButton, &QPushButton::clicked, this, &CategoryVote::handleCounter);

}

CategoryVote::~CategoryVote()
{
    delete ui;
}

void CategoryVote::setCategories(const QStringList &categories) {
    availableCategories = categories;
    hasVoted = false;
    votingLocked = false;
    counterPending = false;

    QPushButton *buttons[] = {
        ui->category1Button,
        ui->category2Button,
        ui->category3Button,
        ui->category4Button
    };

    for (int i = 0; i < 4; i++) {
        buttons[i]->setProperty("selected", false);
        buttons[i]->style()->unpolish(buttons[i]);
        buttons[i]->style()->polish(buttons[i]);
        buttons[i]->update();

        if (i < availableCategories.size()) {
            buttons[i]->setText(availableCategories[i]);
            buttons[i]->setEnabled(!isHost);
            buttons[i]->show();
        } else {
            buttons[i]->hide();
        }
    }

    if (isHost) {
        ui->feedbackLabel->setText("Oczekiwanie na głosy graczy...");
    } else {
        ui->feedbackLabel->setText("Nie oddano jeszcze głosu");
    }
    ui->counterButton->setEnabled(false);
    ui->voteProgressBar->setRange(0, 100);
    ui->voteProgressBar->setValue(0);
}

void CategoryVote::handleVote(int index) {
    if (hasVoted || votingLocked || isHost) {
        return;
    }

    if (index < 0 || index >= availableCategories.size()) {
        return;
    }

    hasVoted = true;

    QPushButton *buttons[] = {
        ui->category1Button,
        ui->category2Button,
        ui->category3Button,
        ui->category4Button
    };

    for (int i = 0; i < 4; i++) {
        buttons[i]->setProperty("selected", i == index);
        buttons[i]->setEnabled(false);

        buttons[i]->style()->unpolish(buttons[i]);
        buttons[i]->style()->polish(buttons[i]);
        buttons[i]->update();
    }

    QString category = availableCategories[index];

    ui->feedbackLabel->setText("Wybrano kategorię: " + category);

    emit categorySelected(category);

    ui->counterButton->setEnabled(counterAvailable && !counterPending && !votingLocked && !isHost);
}

void CategoryVote::setTimeRemaining(int seconds) {
    ui->timerLabel->setText(QString::number(seconds) + " s");
}

void CategoryVote::lockVoting() {
    votingLocked = true;

    ui->category1Button->setEnabled(false);
    ui->category2Button->setEnabled(false);
    ui->category3Button->setEnabled(false);
    ui->category4Button->setEnabled(false);

    ui->counterButton->setEnabled(false);

    ui->feedbackLabel->setText("Głosowanie zakończone");
}

void CategoryVote::clearTime() {
    ui->timerLabel->setText("-- s");
}

void CategoryVote::setHost(bool host) {
    isHost = host;

    ui->counterButton->setVisible(!host);
    ui->counterInfoLabel->setVisible(!host);
    ui->voteProgressBar->setVisible(host);

    if (host) {
        ui->instructionLabel->setText("Gracze wybierają kategorię następnego pytania");
    }
    else {
        ui->instructionLabel->setText("Wybierz kategorię na następną rundę");
    }
}

void CategoryVote::setVoteCounts(const QMap<QString, int> &counts, int votedPlayers, int totalPlayers) {
    if (!isHost) {
        return;
    }

    QPushButton *buttons[] = {
        ui->category1Button,
        ui->category2Button,
        ui->category3Button,
        ui->category4Button
    };

    for (int i = 0; i < 4 && i < availableCategories.size(); i++) {
        QString category = availableCategories[i];
        int count = counts.value(category, 0);

        QString voteText;

        if (count == 1) {
            voteText = " głos";
        } else if (count % 10 >= 2 && count % 10 <= 4 && (count % 100 < 12 || count % 100 > 14)) {
            voteText = " głosy";
        } else {
            voteText = " głosów";
        }

        buttons[i]->setText(category + "\n" + QString::number(count) + voteText);
    }

    ui->feedbackLabel->setText("Zagłosowało: " + QString::number(votedPlayers) + " / " + QString::number(totalPlayers) + " graczy");

    ui->voteProgressBar->setRange(0, qMax(1, totalPlayers));
    ui->voteProgressBar->setValue(votedPlayers);
}

void CategoryVote::setCounterAvailable(bool available) {
    counterAvailable = available;
    counterPending = false;

    if(available) {
        ui->counterInfoLabel->setText("Pozostałe kontry: 1");
    } else {
        ui->counterInfoLabel->setText("Pozostałe kontry: 0");
    }

    ui->counterButton->setEnabled(counterAvailable && hasVoted && !votingLocked && !isHost);
}

void CategoryVote::handleCounter() {
    if(!counterAvailable || !hasVoted || votingLocked || isHost || counterPending) {
        return;
    }

    counterPending = true;

    ui->counterButton->setEnabled(false);

    ui->counterInfoLabel->setText("Oczekiwanie na potwierdzenie");

    emit counterRequested();
}

void CategoryVote::confirmCounterUsed() {
    setCounterAvailable(false);

    ui->counterInfoLabel->setText("Kontra została wykorzystana");
}

void CategoryVote::rejectCounter(const QString& reason) {
    counterPending = false;

    ui->counterInfoLabel->setText(reason);

    ui->counterButton->setEnabled(counterAvailable && hasVoted && !votingLocked && !isHost);
}