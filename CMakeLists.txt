cmake_minimum_required(VERSION 3.16...3.24)
project(vehicle-maintenance-tracking-system LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()
include(cmake/Dependencies.cmake)

add_library(car
    src/CarManagement.hpp
    src/domain/Car.hpp
    src/domain/Owner.hpp
    src/domain/Material.hpp
    src/domain/Work.hpp
    src/domain/ServiceOrder.hpp
    src/domain/MaintenanceCriterion.hpp
    src/domain/MaintenancePlan.hpp
    src/domain/MaintenancePlan.cpp
    src/storage/Database.hpp
    src/storage/Database.cpp
)
target_include_directories(car PUBLIC src)
target_link_libraries(car PRIVATE ${sqlite_target})

add_executable(car_gui
    src/gui_main.cpp
    src/DemoData.hpp
    src/ui/GarageWindow.hpp
    src/ui/GarageWindow.cpp
    src/ui/GarageDialogs.cpp
    src/ui/GarageArtwork.hpp
    src/ui/GarageArtwork.cpp
    src/ui/garage.qrc
)
set_target_properties(car_gui PROPERTIES AUTORCC ON)
target_link_libraries(car_gui PRIVATE car Qt6::Widgets)
if(TARGET qt_runtime)
    add_dependencies(car_gui qt_runtime)
endif()

add_executable(car_demo src/main.cpp src/DemoData.hpp)
target_link_libraries(car_demo PRIVATE car)

include(CTest)
if(BUILD_TESTING)
    add_executable(car_tests tests/car_tests.cpp)
    target_link_libraries(car_tests PRIVATE car Qt6::Core ${sqlite_target})
    add_dependencies(car_tests car_demo)
    if(TARGET qt_runtime)
        add_dependencies(car_tests qt_runtime)
    endif()
    foreach(scenario IN ITEMS orders plans history rollback catalog schedule demo)
        add_test(NAME ${scenario} COMMAND car_tests ${scenario} $<TARGET_FILE:car_demo>)
    endforeach()
endif()
