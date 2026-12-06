cmake_minimum_required(VERSION 3.10)
project(vehicle-maintenance-tracking-system)


add_library(car CarManagement.hpp
    Car.cpp
    Owner.hpp
    Owner.cpp
    ServiceOrder.hpp
    ServiceOrder.cpp
    Material.hpp
    Material.cpp
    Work.hpp
    Work.cpp)
add_executable(car_demo main.cpp)
target_link_libraries(car_demo car)
