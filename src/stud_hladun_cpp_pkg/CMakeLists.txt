cmake_minimum_required(VERSION 3.8)
project(stud_hladun_cpp_pkg)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

add_executable(stud_hladun_publisher src/main.cpp src/student_publisher.cpp)
target_include_directories(stud_hladun_publisher PRIVATE include)
ament_target_dependencies(stud_hladun_publisher rclcpp std_msgs)

install(TARGETS stud_hladun_publisher DESTINATION lib/${PROJECT_NAME})

ament_package()
