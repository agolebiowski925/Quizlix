cmake_minimum_required(VERSION 3.19)

project(Quizlix VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

qt_standard_project_setup()

add_executable(QuizlixGameplayTest
    tests/gameplay_test.cpp
    shared/Player.h
    shared/Question.h
    shared/Answer.h
    gameplay/QuestionDatabase.h
    gameplay/QuestionManager.h
    gameplay/QuestionManager.cpp
    gameplay/ScoreManager.h
    gameplay/ScoreManager.cpp
    gameplay/GameManager.h
    gameplay/GameManager.cpp
)

target_link_libraries(QuizlixGameplayTest
    PRIVATE
        Qt6::Core
)