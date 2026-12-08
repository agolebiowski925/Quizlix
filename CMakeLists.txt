
cmake_minimum_required(VERSION 3.19)

project(Quizlix VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()

qt_add_executable(Quizlix
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui

    shared/Player.h
    shared/Question.h
    shared/Answer.h

    network/client.cpp
    network/client.h
    network/server.cpp
    network/server.h
    network/networkmessage.cpp
    network/networkmessage.h
    network/serverdiscovery.cpp
    network/serverdiscovery.h

    gameplay/QuestionDatabase.h
    gameplay/QuestionManager.h
    gameplay/QuestionManager.cpp
    gameplay/ScoreManager.h
    gameplay/ScoreManager.cpp
    gameplay/GameManager.h
    gameplay/GameManager.cpp

    createroom.h
    createroom.cpp
    createroom.ui

    joinroom.h
    joinroom.cpp
    joinroom.ui

    lobby.h
    lobby.cpp
    lobby.ui

    game.h
    game.cpp
    game.ui

    ranking.h
    ranking.cpp
    ranking.ui

)

target_link_libraries(Quizlix
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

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
        Qt::Core
)

install(TARGETS Quizlix
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Quizlix
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})

add_executable(server_test
    tests/server_test.cpp
    network/server.h
    network/server.cpp
    network/networkmessage.h
    network/networkmessage.cpp
    network/serverdiscovery.h
    network/serverdiscovery.cpp
)

target_link_libraries(server_test
    Qt6::Core
    Qt6::Network
)

add_executable(client_test
    tests/client_test.cpp
    network/client.h
    network/client.cpp
    network/networkmessage.h
    network/networkmessage.cpp
    network/serverdiscovery.h
    network/serverdiscovery.cpp
)

target_link_libraries(client_test
    Qt6::Core
    Qt6::Network
)
