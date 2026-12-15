cmake_minimum_required(VERSION 3.16)
project(vehicle-maintenance-tracking-system)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(car_gui gui_main.cpp ui/GarageWindow.cpp ui/GarageDialogs.cpp ui/GarageArtwork.cpp ui/garage.qrc)
set_target_properties(car_gui PROPERTIES AUTORCC ON)
target_link_libraries(car_gui PRIVATE car Qt6::Widgets)

add_library(car CarManagement.hpp
    Car.cpp
    Owner.hpp
    Owner.cpp
    ServiceOrder.hpp
    ServiceOrder.cpp
    Material.hpp
    Material.cpp
    Work.hpp
    Work.cpp
    MaintenancePlan.hpp
    MaintenancePlan.cpp)
target_sources(car PRIVATE Database.cpp)
target_include_directories(car PRIVATE ${SQLite3_INCLUDE_DIRS})
target_link_libraries(car PRIVATE ${SQLite3_LIBRARIES})

add_executable(car_demo main.cpp)
target_link_libraries(car_demo car)
target_compile_features(car PUBLIC cxx_std_20)

include(CTest)
if(BUILD_TESTING)
    add_executable(car_tests tests/car_tests.cpp)
    target_include_directories(car_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${SQLite3_INCLUDE_DIRS})
    target_link_libraries(car_tests PRIVATE car Qt6::Core)
    add_dependencies(car_tests car_demo)
    foreach(scenario IN ITEMS orders plans history rollback catalog schedule demo)
        add_test(NAME ${scenario} COMMAND car_tests ${scenario} $<TARGET_FILE:car_demo>)
    endforeach()
endif()
