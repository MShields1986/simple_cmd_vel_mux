cmake_minimum_required(VERSION 3.8)
project(simple_cmd_vel_mux)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)

include_directories(include)

add_executable(simple_cmd_vel_mux
  src/simple_cmd_vel_mux.cpp
  src/cmd_vel_sub.cpp
)
ament_target_dependencies(simple_cmd_vel_mux
  rclcpp
  geometry_msgs
)

install(TARGETS simple_cmd_vel_mux
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
