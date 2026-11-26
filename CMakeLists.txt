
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
    network/server.h network/server.cpp
    network/client.h network/client.cpp
    network/networkmessage.h network/networkmessage.cpp
    # tests/server_test.h tests/server_test.cpp
    # tests/client_test.h tests/client_test.cpp
    # tests/network_test.h tests/network_test.cpp
)

target_link_libraries(Quizlix
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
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

add_executable(network_test
    tests/network_test.cpp

    network/Server.h
    network/Server.cpp

    network/Client.h
    network/Client.cpp

    network/NetworkMessage.h
    network/NetworkMessage.cpp
)

target_link_libraries(network_test
    Qt6::Core
    Qt6::Network
)


add_executable(server_test
    tests/server_test.cpp
    network/Server.h
    network/Server.cpp
    network/NetworkMessage.h
    network/NetworkMessage.cpp
)

target_link_libraries(server_test
    Qt6::Core
    Qt6::Network
)

add_executable(client_test
    tests/client_test.cpp
    network/Client.h
    network/Client.cpp
    network/NetworkMessage.h
    network/NetworkMessage.cpp
)

target_link_libraries(client_test
    Qt6::Core
    Qt6::Network
)
