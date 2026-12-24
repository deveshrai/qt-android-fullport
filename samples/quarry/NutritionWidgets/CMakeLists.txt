cmake_minimum_required(VERSION 3.21)
project(NutritionWidgets VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup(REQUIRES 6.5)
set(CMAKE_AUTOUIC ON)

qt_add_executable(NutritionWidgets
    main.cpp
    charts.h charts.cpp
    factslabel.h factslabel.cpp
    foodspage.h foodspage.cpp
    goalspage.h goalspage.cpp goals.ui ai.ui
    historypage.h historypage.cpp
    nutrition.h nutrition.cpp
    planpage.h planpage.cpp
    todaypage.h todaypage.cpp
    kit.h kit.cpp
)
qt_add_resources(NutritionWidgets data PREFIX / FILES data/foods.txt data/recipes.txt)
target_link_libraries(NutritionWidgets PRIVATE Qt6::Widgets Qt6::Network)
set_target_properties(NutritionWidgets PROPERTIES MACOSX_BUNDLE ON WIN32_EXECUTABLE ON)
