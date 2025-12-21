cmake_minimum_required(VERSION 3.8)
project(bt_trigger)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_srvs REQUIRED)
# Find BehaviorTree.CPP
# Install with: sudo apt install ros-${ROS_DISTRO}-behaviortree-cpp
find_package(behaviortree_cpp REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)

# Generate service interfaces
rosidl_generate_interfaces(${PROJECT_NAME}
  "srv/SetTool.srv"
)

# Get typesupport target for generated interfaces
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")

# Include directories
include_directories(include)

# BT Executor Node executable
add_executable(bt_executor_node
  src/main.cpp
  src/bt_executor_node.cpp
  src/bt_nodes/is_tool_condition.cpp
  src/bt_nodes/placeholder_node.cpp
)

ament_target_dependencies(bt_executor_node
  rclcpp
  std_srvs
  behaviortree_cpp
  ament_index_cpp
)

# Link filesystem library for directory creation
target_link_libraries(bt_executor_node stdc++fs)

target_link_libraries(bt_executor_node "${cpp_typesupport_target}")

# Install targets
install(TARGETS
  bt_executor_node
  DESTINATION lib/${PROJECT_NAME}
)

# Install config files
install(DIRECTORY
  config
  trees
  behavior_trees
  launch
  state
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
