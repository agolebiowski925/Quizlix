// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU ROZGRYWKI
// ============================================================================

#include "game.h"
#include "ui_game.h"


#include "responsiveui.h"
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QResizeEvent>
#include <QRandomGenerator>
#include <QList>

Game::Game(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Game)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // ------------------------------------------------------------------------
    // PODPIĘCIE PRZYCISKÓW ODPOWIEDZI (A, B, C, D)
    // ------------------------------------------------------------------------

    connect(ui->answerAButton, &QPushButton::clicked, this, [this]()
            {
                handleAnswer(0);
            });

    connect(ui->answerBButton, &QPushButton::clicked, this, [this]()
            {
                handleAnswer(1);
            });

    connect(ui->answerCButton, &QPushButton::clicked, this, [this]()
            {
                handleAnswer(2);
            });

    connect(ui->answerDButton, &QPushButton::clicked, this, [this]()
            {
                handleAnswer(3);
            });

    setupResultsOverlay();

    distractionOverlay = new QLabel(this);
    distractionOverlay->setAlignment(Qt::AlignCenter);
    distractionOverlay->setWordWrap(true);

    distractionOverlay->setStyleSheet(
        "background-color: rgba(23, 25, 35, 245);"
        "color: #E5AE59;"
        "border: 2px solid #52617D;"
        "border-radius: 18px;"
        "font-size: 26px;"
        "font-weight: bold;"
        "padding: 25px;"
        );

    distractionOverlay->hide();

    distractionTimer.setSingleShot(true);

    connect(&distractionTimer, &QTimer::timeout,
            distractionOverlay, &QLabel::hide);
}

Game::~Game()
{
    delete ui;
}

// ============================================================================
// OBSŁUGA WYBORU I BLOKOWANIA ODPOWIEDZI
// ============================================================================

// Blokuje przyciski po wyborze odpowiedzi, wyszarza pozostałe opcje i emituje sygnał
void Game::handleAnswer(int answerIndex)
{
    if(clickedAnswerIndex != answerIndex) {
        clickedAnswerIndex = answerIndex;
        currentClicks = 0;
    }

    currentClicks++;

    if(currentClicks < requiredClicks) {
        setFeedback(QString("Kliknięcia: %1 / %2").arg(currentClicks).arg(requiredClicks));
        return;
    }
    QPushButton* buttons[] = {
        ui->answerAButton,
        ui->answerBButton,
        ui->answerCButton,
        ui->answerDButton
    };

    for (int i = 0; i < 4; i++)
    {
        buttons[i]->setEnabled(false);

        if (i != answerIndex)
        {
            buttons[i]->setStyleSheet(
                "background-color: #252A3A;"
                "color: #777F94;"
                "border: none;"
                "border-radius: 12px;"
                "font-size: 24px;"
                "font-weight: bold;"
                "padding: 15px;"
                );
        }
    }

    if (answerIndex == 0)
    {
        setFeedback("Wybrano odpowiedź A");
    }
    else if (answerIndex == 1)
    {
        setFeedback("Wybrano odpowiedź B");
    }
    else if (answerIndex == 2)
    {
        setFeedback("Wybrano odpowiedź C");
    }
    else if (answerIndex == 3)
    {
        setFeedback("Wybrano odpowiedź D");
    }

    ResponsiveUi::refresh(this);
    emit answerSelected(answerIndex);
}

// Przywraca domyślny wygląd i aktywność wszystkich czterech przycisków odpowiedzi
void Game::resetAnswers()
{
    QPushButton* buttons[] = {
        ui->answerAButton,
        ui->answerBButton,
        ui->answerCButton,
        ui->answerDButton
    };

    for (int i = 0; i < 4; i++)
    {
        buttons[i]->setEnabled(true);
        buttons[i]->setStyleSheet(
            "background-color: #3478F6;"
            "color: white;"
            "border: none;"
            "border-radius: 12px;"
            "font-size: 24px;"
            "font-weight: bold;"
            "padding: 15px;"
            );
    }

    ResponsiveUi::refresh(this);
    ui->feedbackLabel->clear();
}

// Blokuje wszystkie przyciski odpowiedzi (np. po upływie czasu na pytanie)
void Game::lockAnswers()
{
    QPushButton* buttons[] = {
        ui->answerAButton,
        ui->answerBButton,
        ui->answerCButton,
        ui->answerDButton
    };

    for (int i = 0; i < 4; i++)
    {
        buttons[i]->setEnabled(false);
        buttons[i]->setStyleSheet(
            "background-color: #252A3A;"
            "color: #777F94;"
            "border: none;"
            "border-radius: 12px;"
            "font-size: 24px;"
            "font-weight: bold;"
            "padding: 15px;"
            );
    }

    ResponsiveUi::refresh(this);
}

// ============================================================================
// AKTUALIZACJA TREŚCI PYTANIA, TIMERA I KOMUNIKATÓW
// ============================================================================

// Wyświetla nowe pytanie wraz z wariantami odpowiedzi i licznikiem postępu
void Game::setQuestion(const Question &question, int questionNumber, int totalQuestions)
{
    hideResults();

    originalAnswers.clear();

    for(int i = 0; i < 4; i++) {
        originalAnswers.append(question.answers.value(i));
    }

    ui->questionLabel->setText(question.text);
    ui->answerAButton->setText(question.answers.value(0));
    ui->answerBButton->setText(question.answers.value(1));
    ui->answerCButton->setText(question.answers.value(2));
    ui->answerDButton->setText(question.answers.value(3));

    ui->questionNumberLabel->setText(
        QString("PYTANIE %1 / %2").arg(questionNumber).arg(totalQuestions)
        );

    resetAnswers();
    resetPlayEffects();
}

// Czyści treść pytania i odpowiedzi z widoku
void Game::setQuestionTextVisible(bool visible)
{
    ui->questionLabel->setVisible(visible);
}

void Game::setAnswerTextsVisible(bool visible)
{
    answerTextsVisible = visible;
    updateAnswerTexts();
}

void Game::revealCorrectAnswer(int answerIndex)
{
    setAnswerTextsVisible(true);

    QPushButton* buttons[] = {
        ui->answerAButton,
        ui->answerBButton,
        ui->answerCButton,
        ui->answerDButton
    };

    for (int i = 0; i < 4; ++i) {
        buttons[i]->setEnabled(false);

        if (i == answerIndex) {
            buttons[i]->setStyleSheet(
                "background-color: #3478F6;"
                "color: white;"
                "border: 3px solid #62D99B;"
                "border-radius: 12px;"
                "font-size: 24px;"
                "font-weight: bold;"
                "padding: 15px;"
                );
        } else {
            buttons[i]->setStyleSheet(
                "background-color: #252A3A;"
                "color: #AAB2C5;"
                "border: 1px solid #505463;"
                "border-radius: 12px;"
                "font-size: 24px;"
                "font-weight: bold;"
                "padding: 15px;"
                );
        }
    }

    ResponsiveUi::refresh(this);
}

void Game::clearQuestion()
{
    hideResults();
    originalAnswers.clear();

    ui->questionLabel->clear();
    ui->answerAButton->setText("");
    ui->answerBButton->setText("");
    ui->answerCButton->setText("");
    ui->answerDButton->setText("");
    ui->questionNumberLabel->clear();

    resetAnswers();
    resetPlayEffects();
}

void Game::setFeedback(const QString &message)
{
    ui->feedbackLabel->setText(message);
}

void Game::showDistraction(int durationMs)
{
    distractionOverlay->setText(
        "ZAKŁÓCENIE KONCENTRACJI!\n\n"
        "Przeciwnik użył zagrywki!\n\n"
        "Przygotuj się do odpowiedzi..."
        );

    distractionOverlay->setGeometry(rect());
    distractionOverlay->raise();
    distractionOverlay->show();

    distractionTimer.start(durationMs);
}

void Game::setTimeRemaining(int sec)
{
    ui->timerLabel->setText(QString("Pozostały czas: %1 s").arg(sec));
}

// ============================================================================
// NAKŁADKA PODSUMOWANIA RUNDY (RESULTS OVERLAY)
// ============================================================================

// Tworzy i konfiguruje półprzezroczystą nakładkę wyświetlającą wynik po pytaniu
void Game::setupResultsOverlay()
{
    resultsOverlay = new QWidget(this);
    resultsOverlay->setStyleSheet("background-color: rgba(0, 0, 0, 160);");

    QVBoxLayout *overlayLayout = new QVBoxLayout(resultsOverlay);
    overlayLayout->setContentsMargins(20, 20, 20, 20);
    overlayLayout->addStretch();

    QHBoxLayout *centerLayout = new QHBoxLayout();
    centerLayout->addStretch();

    QFrame *panel = new QFrame();
    panel->setMinimumWidth(280);
    panel->setMaximumWidth(600);
    panel->setStyleSheet(
        "QFrame {"
        "background-color: #252A3A;"
        "border: 1px solid #52617D;"
        "border-radius: 18px"
        "}"
        );

    QVBoxLayout *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(25, 25, 25, 25);
    panelLayout->setSpacing(15);

    resultTitleLabel = new QLabel("Dobra odpowiedź!");
    resultTitleLabel->setWordWrap(true);
    resultTitleLabel->setAlignment(Qt::AlignCenter);
    resultTitleLabel->setStyleSheet(
        "color: #62D99B;"
        "font-size: 22px;"
        "font-weight: bold;"
        "border: none;"
        "background: transparent;"
        );

    pointsGainedLabel = new QLabel("+1000 pkt");
    pointsGainedLabel->setAlignment(Qt::AlignCenter);
    pointsGainedLabel->setStyleSheet(
        "color: white;"
        "font-size: 28px;"
        "font-weight: bold;"
        "border: none;"
        "background: transparent;"
        );

    totalPointsLabel = new QLabel("Twoje punkty: 1000");
    totalPointsLabel->setAlignment(Qt::AlignCenter);
    totalPointsLabel->setStyleSheet(
        "color: #AAB2C5;"
        "font-size: 17px;"
        "font-weight: bold;"
        "border: none;"
        "background: transparent;"
        );

    panelLayout->addWidget(resultTitleLabel);
    panelLayout->addWidget(pointsGainedLabel);
    panelLayout->addWidget(totalPointsLabel);

    centerLayout->addWidget(panel);
    centerLayout->addStretch();

    overlayLayout->addLayout(centerLayout);
    overlayLayout->addStretch();

    resultsOverlay->hide();
}

// Dopasowuje rozmiar nakładki wyników przy zmianie wymiarów okna
void Game::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    if (resultsOverlay != nullptr)
    {
        resultsOverlay->setGeometry(rect());
    }

    if (distractionOverlay != nullptr)
    {
        distractionOverlay->setGeometry(rect());
    }
}

// Uzupełnia dane o zdobytych punktach i wyświetla nakładkę na wierzchu ekranu
void Game::showResults(const QString &result, int pointsGained, int totalPoints)
{
    resultTitleLabel->setText(result);
    pointsGainedLabel->setText(QString("+ %1 pkt").arg(pointsGained));
    totalPointsLabel->setText(QString("Twoje punkty: %1").arg(totalPoints));

    if (result.contains("Niepoprawna", Qt::CaseInsensitive)) {
        resultTitleLabel->setStyleSheet(
            "color: #FF4D4D;"
            "font-size: 22px;"
            "font-weight: bold;"
            "border: none;"
            "background: transparent;"
            );
    }
    else {
        resultTitleLabel->setStyleSheet(
            "color: #62D99B;"
            "font-size: 22px;"
            "font-weight: bold;"
            "border: none;"
            "background: transparent;"
            );
    }

    resultsOverlay->setGeometry(rect());
    resultsOverlay->raise();
    resultsOverlay->show();
}

void Game::hideResults()
{
    resultsOverlay->hide();
}

QString Game::hideLetters(const QString &text, int lettersCount) {
    QString result = text;

    QList<int> letterPositions;

    for(int i = 0; i < result.length(); i++) {
        if(result.at(i).isLetter()) {
            letterPositions.append(i);
        }
    }

    int count = qBound(0, lettersCount, qMax(0, int(letterPositions.size()) - 1));

    for(int i = 0; i < count; i++) {
        int randomIndex = QRandomGenerator::global()->bounded(int(letterPositions.size()));
        int position = letterPositions.takeAt(randomIndex);
        result[position] = QChar('_');
    }

    return result;
}

void Game::applyHiddenLetters(int lettersCount) {
    for(int i = 0; i < 4; i++) {
        modifiedAnswers[i] = hideLetters(modifiedAnswers.at(i), lettersCount);

        if(!activePlayNames.contains("Usunięcie liter")) {
            activePlayNames.append("Usunięcie liter");
        }

        updateAnswerTexts();
        updatePlayFeedback();
    }
}

void Game::applyEveryNthLetter(int step) {
    if (step < 2 || modifiedAnswers.size() != 4) return;
    for (int answerIndex = 0; answerIndex < modifiedAnswers.size(); ++answerIndex) {
        QString value = modifiedAnswers.at(answerIndex);
        int letterNumber = 0;
        for (int i = 0; i < value.size(); ++i) {
            if (value.at(i).isLetter()) {
                ++letterNumber;
                if (letterNumber % step == 0) value[i] = QChar('_');
            }
        }
        modifiedAnswers[answerIndex] = value;
    }
    if (!activePlayNames.contains("Usunięcie co czwartej litery")) {
        activePlayNames.append("Usunięcie co czwartej litery");
    }
    updateAnswerTexts();
    updatePlayFeedback();
}

void Game::resetPlayEffects() {
    requiredClicks = 1;
    currentClicks = 0;
    clickedAnswerIndex = -1;

    activePlayNames.clear();

    modifiedAnswers = originalAnswers;

    updateAnswerTexts();
    updatePlayFeedback();
}

void Game::applyMultipleClicks(int clicksRequired) {
    if (clicksRequired <= 1) {
        return;
    }

    requiredClicks += clicksRequired - 1;

    currentClicks = 0;
    clickedAnswerIndex = -1;

    if (!activePlayNames.contains("Kilkukrotne kliknięcie")) {
        activePlayNames.append("Kilkukrotne kliknięcie");
    }

    updatePlayFeedback();
    }

QString Game::coverAnswer(const QString &text, int charactersCount) {
    QString result = text;

    int count = qBound(0, charactersCount, qMax(0, int(result.length()) - 1));

    if(count == 0) {
        return result;
    }

    int startPosition = QRandomGenerator::global()->bounded(int(result.length()) - count + 1);

    for(int i = startPosition; i < startPosition + count; i++) {
        result[i] = QChar(0x2588);
    }

    return result;
}

void Game::applyCoveredAnswers(int charactersCount) {
    if (modifiedAnswers.size() != 4 || charactersCount <= 0) {
        return;
    }

    for (int i = 0; i < 4; i++) {
        modifiedAnswers[i] = coverAnswer(modifiedAnswers.at(i), charactersCount);
    }

    if (!activePlayNames.contains("Zasłonięcie odpowiedzi")) {
        activePlayNames.append("Zasłonięcie odpowiedzi");
    }

    updateAnswerTexts();
    updatePlayFeedback();
}

void Game::updateAnswerTexts()
{
    QPushButton* buttons[] = {
        ui->answerAButton,
        ui->answerBButton,
        ui->answerCButton,
        ui->answerDButton
    };

    for (int i = 0; i < 4; i++) {
        if (answerTextsVisible) {
            buttons[i]->setText(modifiedAnswers.value(i));
        } else {
            buttons[i]->setText("");
        }
    }
}

void Game::updatePlayFeedback() {
    if(activePlayNames.isEmpty()) {
        ui->feedbackLabel->clear();
        return;
    }

    setFeedback("Aktywne zagrywki: " + activePlayNames.join(", "));
}
