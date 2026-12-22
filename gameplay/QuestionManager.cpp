// Nagłówki i konstruktor

#include "QuestionManager.h"
#include <QRandomGenerator>

QuestionManager::QuestionManager() = default;

// Walidacja, inicjalizacja i resetowanie puli pytań

// Wymaga dokładnie 4 niepustych odpowiedzi i indeksu poprawnej w zakresie 0..3.
bool QuestionManager::isValidQuestion(const Question& question) {
    if (question.id <= 0 ||
        question.category.trimmed().isEmpty() ||
        question.text.trimmed().isEmpty() ||
        question.answers.size() != 4 ||
        question.correctAnswer < 0 ||
        question.correctAnswer > 3) {
        return false;
    }

    for (const QString& answer : question.answers) {
        if (answer.trimmed().isEmpty()) {
            return false;
        }
    }

    return true;
}

// Nadpisuje pulę i zeruje historię użycia; duplikaty ID są pomijane.
void QuestionManager::loadQuestions(const QList<Question>& questions) {
    m_questions.clear();
    m_usedQuestionIds.clear();

    QSet<int> seenIds;
    for (const Question& question : questions) {
        if (isValidQuestion(question) && !seenIds.contains(question.id)) {
            seenIds.insert(question.id);
            m_questions.append(question);
        }
    }
}

// Liniowy skan po ID wystarcza przy rozmiarach puli quizowych, ale przy dużym imporcie warto to mieć na uwadze.
bool QuestionManager::addQuestion(const Question& question) {
    if (!isValidQuestion(question)) {
        return false;
    }

    for (const Question& existing : m_questions) {
        if (existing.id == question.id) {
            return false;
        }
    }

    m_questions.append(question);
    return true;
}

void QuestionManager::reset() {
    m_usedQuestionIds.clear();
}

// Losowanie, dostępność i wyszukiwanie pytań

Question QuestionManager::getNextQuestion() {
    return getNextQuestion(QString());
}

// Pusta kategoria oznacza losowanie z całej puli; brak dostępnych pytań zwraca Question{}.
Question QuestionManager::getNextQuestion(const QString& category) {
    QList<Question> available;
    available.reserve(m_questions.size());

    for (const Question& question : m_questions) {
        if (!m_usedQuestionIds.contains(question.id) &&
            (category.isEmpty() || question.category == category)) {
            available.append(question);
        }
    }

    if (available.isEmpty()) {
        return Question{};
    }

    // Losowanie pytania z dostępnej puli i oznaczenie go jako zużyte.
    const int index = QRandomGenerator::global()->bounded(available.size());
    const Question chosen = available.at(index);
    m_usedQuestionIds.insert(chosen.id);

    return chosen;
}

bool QuestionManager::hasMoreQuestions() const {
    return hasMoreQuestions(QString());
}

bool QuestionManager::hasMoreQuestions(const QString& category) const {
    return remainingQuestionsCount(category) > 0;
}

int QuestionManager::remainingQuestionsCount() const {
    return remainingQuestionsCount(QString());
}

int QuestionManager::remainingQuestionsCount(const QString& category) const {
    int count = 0;
    for (const Question& question : m_questions) {
        if (!m_usedQuestionIds.contains(question.id) &&
            (category.isEmpty() || question.category == category)) {
            ++count;
        }
    }
    return count;
}

// Zachowuje kolejność z candidateCategories, usuwa duplikaty i puste wpisy.
QStringList QuestionManager::availableCategories(const QStringList& candidateCategories) const {
    QStringList result;
    for (const QString& cat : candidateCategories) {
        if (!cat.isEmpty() && !result.contains(cat) && hasMoreQuestions(cat)) {
            result.append(cat);
        }
    }
    return result;
}

// Zwraca wskaźnik do elementu w m_questions; nie trzymać go po loadQuestions() ani destrukcji.
const Question* QuestionManager::findQuestionById(int questionId) const {
    for (const Question& question : m_questions) {
        if (question.id == questionId) {
            return &question;
        }
    }

    return nullptr;
}