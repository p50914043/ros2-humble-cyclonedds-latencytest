cmake_minimum_required(VERSION 3.8)
project(consumer_dog)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -Wall -Wextra -Wpedantic")
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

include_directories(include)

add_library(comms_nodes_lib STATIC
  src/comms_nodes.cpp
)

target_include_directories(comms_nodes_lib PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(comms_nodes_lib
  rclcpp
  std_msgs
)

# 生成自定义消息
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/LatencyTest.msg"
  DEPENDENCIES builtin_interfaces std_msgs
)

rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME} "rosidl_typesupport_cpp")

target_link_libraries(comms_nodes_lib "${cpp_typesupport_target}")

add_executable(publisher_node
  src/publisher_main.cpp
)
target_link_libraries(publisher_node comms_nodes_lib)
ament_target_dependencies(publisher_node
  rclcpp
  std_msgs
)

add_executable(subscriber_node
  src/subscriber_main.cpp
)
target_link_libraries(subscriber_node comms_nodes_lib)
ament_target_dependencies(subscriber_node
  rclcpp
  std_msgs
)

add_executable(comms_multithread_node
  src/comms_multithread_main.cpp
)
target_link_libraries(comms_multithread_node comms_nodes_lib)
ament_target_dependencies(comms_multithread_node
  rclcpp
  std_msgs
)

# Latency test executables
add_executable(latency_publisher_node
  src/latency_publisher_main.cpp
)
target_link_libraries(latency_publisher_node comms_nodes_lib)
ament_target_dependencies(latency_publisher_node
  rclcpp
  std_msgs
)

add_executable(latency_subscriber_node
  src/latency_subscriber_main.cpp
)
target_link_libraries(latency_subscriber_node comms_nodes_lib)
ament_target_dependencies(latency_subscriber_node
  rclcpp
  std_msgs
)

install(
  TARGETS
    publisher_node
    subscriber_node
    comms_multithread_node
    latency_publisher_node
    latency_subscriber_node
  DESTINATION lib/${PROJECT_NAME}
)

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_export_dependencies(rosidl_default_runtime)

ament_package()

