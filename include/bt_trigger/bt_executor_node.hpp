#ifndef BT_TRIGGER__BT_EXECUTOR_NODE_HPP_
#define BT_TRIGGER__BT_EXECUTOR_NODE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <behaviortree_cpp/bt_factory.h>
#include <behaviortree_cpp/blackboard.h>

#include "bt_trigger/srv/set_tool.hpp"

#include <atomic>
#include <memory>
#include <string>

namespace bt_trigger
{

class BTExecutorNode : public rclcpp::Node
{
public:
  explicit BTExecutorNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  ~BTExecutorNode() override = default;

private:
  // Service callback
  void handleSetTool(
    const std::shared_ptr<bt_trigger::srv::SetTool::Request> request,
    std::shared_ptr<bt_trigger::srv::SetTool::Response> response);

  // Timer callback for BT ticking
  void tickTree();

  // Initialize behavior tree
  void initializeBehaviorTree();

  // Register custom BT nodes
  void registerCustomNodes();

  // Load all behavior trees from directory
  void loadAllBehaviorTrees();

  // Validate tool ID
  bool isValidToolId(int32_t tool_id) const;

  // Get subtree name for a given tool ID
  std::string getSubtreeNameForTool(int32_t tool_id) const;

  // State persistence
  void saveState() const;
  void loadState();

  // ROS 2 service
  rclcpp::Service<bt_trigger::srv::SetTool>::SharedPtr set_tool_service_;

  // Timer for BT ticking
  rclcpp::TimerBase::SharedPtr tick_timer_;

  // BehaviorTree.CPP components
  BT::BehaviorTreeFactory factory_;
  BT::Blackboard::Ptr blackboard_;
  std::unique_ptr<BT::Tree> tree_;

  // Thread-safe state (shared with blackboard via reference)
  std::atomic<int32_t> active_tool_id_;
  std::atomic<int32_t> previous_tool_id_;
  std::atomic<bool> tool_changed_;

  // Configuration
  double tick_rate_;
  std::string tree_file_;
  std::string state_file_path_;
  std::string behavior_trees_dir_;
  int32_t default_tool_id_;
  int32_t min_tool_id_;
  int32_t max_tool_id_;
};

}  // namespace bt_trigger

#endif  // BT_TRIGGER__BT_EXECUTOR_NODE_HPP_

