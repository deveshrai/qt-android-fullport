cmake_minimum_required(VERSION 3.16)

project(GraphingCalculator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appGraphingCalculator
    main.cpp
)

qt_add_qml_module(appGraphingCalculator
    URI GraphingCalculator
    VERSION 1.0
    QML_FILES
        Main.qml
        Card.qml
        FnField.qml
        Key.qml
        Segmented.qml
    SOURCES
        expr.h expr.cpp
        calculator.h calculator.cpp
        plotitem.h plotitem.cpp
)

set_target_properties(appGraphingCalculator PROPERTIES
    QT_ANDROID_PACKAGE_NAME org.quarry.graphingcalculator
    QT_ANDROID_APP_NAME "Graphing Calculator"
)

target_link_libraries(appGraphingCalculator
    PRIVATE Qt6::Quick
)

include(GNUInstallDirs)
install(TARGETS appGraphingCalculator
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
