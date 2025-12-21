#include "bt_trigger/bt_nodes/is_tool_condition.hpp"
#include <rclcpp/rclcpp.hpp>

namespace bt_trigger
{

IsToolCondition::IsToolCondition(
  const std::string & name,
  const BT::NodeConfig & config,
  std::atomic<int32_t> & active_tool_id,
  std::atomic<bool> & tool_changed)
: BT::ConditionNode(name, config),
  active_tool_id_(active_tool_id),
  tool_changed_(tool_changed)
{
}

BT::PortsList IsToolCondition::providedPorts()
{
  return {
    BT::InputPort<int>("tool_id", "Expected tool ID to match")
  };
}

BT::NodeStatus IsToolCondition::tick()
{
  // Get expected tool ID from port
  int expected_tool_id = 0;
  if (!getInput("tool_id", expected_tool_id)) {
    throw BT::RuntimeError("IsTool: missing required input [tool_id]");
  }

  // Get current active tool ID (atomic read)
  int32_t current_tool_id = active_tool_id_.load();

  // Check if they match
  if (current_tool_id == expected_tool_id) {
    // Log when tool condition matches (only log on state change to avoid spam)
    static int32_t last_logged_tool_id = -999;
    if (current_tool_id != last_logged_tool_id) {
      RCLCPP_INFO(rclcpp::get_logger("bt_executor_node"), 
                  "Tool condition matched: tool_id=%d -> Activating tool sequence", 
                  current_tool_id);
      last_logged_tool_id = current_tool_id;
    }
    return BT::NodeStatus::SUCCESS;
  }

  return BT::NodeStatus::FAILURE;
}

}  // namespace bt_trigger

