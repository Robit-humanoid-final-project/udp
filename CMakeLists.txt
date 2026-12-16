cmake_minimum_required(VERSION 3.8)
project(udp)
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(humanoid_interfaces REQUIRED)
add_executable(udp_node
  src/main.cpp
  src/udp_node.cpp
  src/udp_sender.cpp
  src/udp_receiver.cpp
)
target_compile_features(udp_node PRIVATE cxx_std_17)
target_include_directories(udp_node PRIVATE include)
ament_target_dependencies(udp_node rclcpp ament_index_cpp geometry_msgs humanoid_interfaces)
find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
add_executable(udp_gui
  src/udp_gui.cpp
  src/udp_node.cpp
  src/udp_sender.cpp
  src/udp_receiver.cpp
)
target_compile_features(udp_gui PRIVATE cxx_std_17)
target_include_directories(udp_gui PRIVATE include)
ament_target_dependencies(udp_gui rclcpp ament_index_cpp geometry_msgs humanoid_interfaces)
target_link_libraries(udp_gui Qt6::Widgets Qt6::Network)
install(TARGETS udp_node udp_gui DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config DESTINATION share/${PROJECT_NAME})
ament_package()
