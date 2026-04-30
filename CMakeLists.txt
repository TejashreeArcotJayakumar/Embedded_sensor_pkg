cmake_minimum_required(VERSION 3.22)
project(embedded_sensor_pkg)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ROS2 dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# sensor_driver executable
add_executable(sensor_driver
  src/rolling_mean.cpp
  src/frame_parser.cpp
  src/serial_reader.cpp
  src/sensor_driver.cpp
)

# Headers to be included
target_include_directories(sensor_driver PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_compile_features(sensor_driver PUBLIC cxx_std_17)

# Link ROS2 dependencies
ament_target_dependencies(sensor_driver
  rclcpp
  std_msgs
)

# Binaries are placed where ros2 run can find it
install(TARGETS sensor_driver
  DESTINATION lib/${PROJECT_NAME}
)

# Launch file enables ros2 to launch
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

# Headers are placed where other packages can find them
install(DIRECTORY include/
  DESTINATION include
)

ament_package()