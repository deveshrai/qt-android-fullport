cmake_minimum_required(VERSION 3.16)
project(ManualSamples VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
qt_standard_project_setup()

qt_add_executable(appManualSamples main.cpp mainwindow.h mainwindow.cpp samples.h samples.cpp snippets.h snippets.cpp)
# The samples' own source goes into the app, so each page shows the code that runs.
qt_add_resources(appManualSamples "sources" PREFIX "/src" FILES samples.cpp)
qt_add_resources(appManualSamples "data" PREFIX "/" FILES data/hello.txt)
target_link_libraries(appManualSamples PRIVATE Qt6::Widgets Qt6::Sql)
set_target_properties(appManualSamples PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON
    QT_ANDROID_PACKAGE_NAME org.quarry.manualsamples
    QT_ANDROID_APP_NAME "Manual Samples")
