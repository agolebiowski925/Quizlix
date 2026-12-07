#pragma once

#include <QList>
#include "../shared/Question.h"

namespace QuestionDatabase {

inline QList<Question> defaultQuestions() {
    return {
        Question{1, "Matematyka", "Ile wynosi 2 + 2?", {"3", "4", "5", "6"}, 1},
        Question{2, "Geografia", "Jaka jest stolica Polski?", {"Kraków", "Gdańsk", "Warszawa", "Wrocław"}, 2},
        Question{3, "Informatyka", "Który kontener w Qt przechowuje listę ciągów znaków?", {"QMap", "QStringList", "QSet", "QByteArray"}, 1},
        Question{4, "Nauka", "Która planeta jest najbliżej Słońca?", {"Wenus", "Mars", "Merkury", "Jowisz"}, 2},
        Question{5, "Historia", "W którym roku odbył się chrzest Polski?", {"966", "1000", "1025", "1410"}, 0}
    };
}

} // namespace QuestionDatabase