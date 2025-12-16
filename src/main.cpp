#include "bt_trigger/bt_executor_node.hpp"
#include <rclcpp/rclcpp.hpp>

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<bt_trigger::BTExecutorNode>();

  RCLCPP_INFO(node->get_logger(), "Starting BT Executor Node...");

  rclcpp::spin(node);

  rclcpp::shutdown();
  return 0;
}

