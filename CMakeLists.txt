# ============================================================================
# PODSTAWOWA KONFIGURACJA PROJEKTU I STANDARD C++
# ============================================================================

cmake_minimum_required(VERSION 3.19)
project(Quizlix VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Automatyczna obsługa mechanizmów Qt (MOC, UIC dla plików .ui, RCC dla zasobów)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ============================================================================
# WYMAGANE BIBLIOTEKI QT
# ============================================================================

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Network)
qt_standard_project_setup()

# ============================================================================
# PLIKI ŹRÓDŁOWE GŁÓWNEJ APLIKACJI (QUIZLIX)
# ============================================================================

set(QUIZLIX_SOURCES
    # Główne okno i punkt startowy aplikacji
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui

    # Współdzielone struktury danych
    shared/Player.h
    shared/Question.h
    shared/Answer.h

    # Moduły sieciowe (klient, serwer, komunikaty, wykrywanie w sieci)
    network/client.cpp
    network/client.h
    network/server.cpp
    network/server.h
    network/networkmessage.cpp
    network/networkmessage.h
    network/serverdiscovery.cpp
    network/serverdiscovery.h
    network/phonegateway.cpp
    network/phonegateway.h
    network/qrcodegenerator.cpp
    network/qrcodegenerator.h
    network/phoneweb.qrc

    # Logika rozgrywki, baza pytań i punktacja
    gameplay/QuestionDatabase.cpp
    gameplay/QuestionDatabase.h
    gameplay/QuestionManager.cpp
    gameplay/QuestionManager.h
    gameplay/ScoreManager.cpp
    gameplay/ScoreManager.h
    gameplay/GameManager.cpp
    gameplay/GameManager.h

    # Widoki interfejsu użytkownika (ekrany gry)
    interface/createroom.cpp
    interface/createroom.h
    interface/createroom.ui
    interface/joinroom.cpp
    interface/joinroom.h
    interface/joinroom.ui
    interface/lobby.cpp
    interface/lobby.h
    interface/lobby.ui
    interface/game.cpp
    interface/game.h
    interface/game.ui
    interface/ranking.cpp
    interface/ranking.h
    interface/ranking.ui
    categoryvote.h categoryvote.cpp categoryvote.ui
    playselection.h playselection.cpp playselection.ui
    opponentselection.h opponentselection.cpp opponentselection.ui
    roundresults.h roundresults.cpp roundresults.ui
)

# ============================================================================
# BUDOWANIE GŁÓWNEGO PLIKU WYKONYWALNEGO I KOPIOWANIE ZASOBÓW
# ============================================================================

qt_add_executable(Quizlix WIN32 MACOSX_BUNDLE ${QUIZLIX_SOURCES})

target_link_libraries(Quizlix PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)

# Automatyczne kopiowanie bazy pytań (questions.json) obok pliku .exe po kompilacji
add_custom_command(TARGET Quizlix POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Quizlix>/Data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Data/questions.json"
        "$<TARGET_FILE_DIR:Quizlix>/Data/questions.json"
)

# ============================================================================
# TESTY JEDNOSTKOWE I INTEGRACYJNE
# ============================================================================

# --- Testy logiki rozgrywki ---
add_executable(QuizlixGameplayTest
    tests/gameplay_test.cpp
    shared/Player.h
    shared/Question.h
    shared/Answer.h
    shared/Trick.h
    gameplay/QuestionDatabase.h
    gameplay/QuestionDatabase.cpp
    gameplay/QuestionManager.h
    gameplay/QuestionManager.cpp
    gameplay/QuestionManager.h
    gameplay/ScoreManager.cpp
    gameplay/ScoreManager.h
    gameplay/GameManager.cpp
    gameplay/GameManager.h
    Data/questions.json
)

target_link_libraries(QuizlixGameplayTest
    PRIVATE
        Qt6::Core
)

# Kopiowanie bazy pytań do folderu testu gameplay
add_custom_command(TARGET QuizlixGameplayTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:QuizlixGameplayTest>/Data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Data/questions.json"
        "$<TARGET_FILE_DIR:QuizlixGameplayTest>/Data/questions.json"
)

# --- Testy serwera ---
add_executable(server_test
    tests/server_test.cpp
    network/server.cpp
    network/server.h
    network/networkmessage.cpp
    network/networkmessage.h
    network/serverdiscovery.cpp
    network/serverdiscovery.h
    network/phonegateway.cpp
    network/phonegateway.h
    network/qrcodegenerator.cpp
    network/qrcodegenerator.h
    network/phoneweb.qrc
)

target_link_libraries(server_test PRIVATE Qt6::Core Qt6::Gui Qt6::Network)

# --- Testy klienta ---
add_executable(client_test
    tests/client_test.cpp
    network/client.cpp
    network/client.h
    network/networkmessage.cpp
    network/networkmessage.h
    network/serverdiscovery.cpp
    network/serverdiscovery.h
)

target_link_libraries(client_test PRIVATE Qt6::Core Qt6::Network)

# --- Testy protokołu i lokalnej warstwy HTTP/QR ---
add_executable(network_module_test
    tests/network_module_test.cpp
    network/networkmessage.cpp
    network/networkmessage.h
    network/phonegateway.cpp
    network/phonegateway.h
    network/qrcodegenerator.cpp
    network/qrcodegenerator.h
    network/phoneweb.qrc
)

target_link_libraries(network_module_test PRIVATE Qt6::Core Qt6::Gui Qt6::Network)

# ============================================================================
# KONFIGURACJA INSTALACJI I WDRAŻANIA (DEPLOY)
# ============================================================================

include(GNUInstallDirs)

install(TARGETS Quizlix
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(FILES Data/questions.json DESTINATION "${CMAKE_INSTALL_BINDIR}/Data")

qt_generate_deploy_app_script(
    TARGET Quizlix
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})