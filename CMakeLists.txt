cmake_minimum_required(VERSION 3.10)
project(vehicle-maintenance-tracking-system)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
add_executable(car_demo main.cpp)
target_link_libraries(car_demo car)
target_compile_features(car PUBLIC cxx_std_20)
