#ifndef BT_TRIGGER__BT_NODES__PLACEHOLDER_NODE_HPP_
#define BT_TRIGGER__BT_NODES__PLACEHOLDER_NODE_HPP_

#include <behaviortree_cpp/action_node.h>
#include <string>

namespace bt_trigger
{

class PlaceholderNode : public BT::SyncActionNode
{
public:
  PlaceholderNode(const std::string& name, const BT::NodeConfig& config)
  : BT::SyncActionNode(name, config)
  {
  }

  static BT::PortsList providedPorts()
  {
    // Accept common ports used in behavior trees
    // Add more ports as needed when new nodes are encountered
    return {
      BT::InputPort<std::string>("message_string"),
      BT::InputPort<std::string>("topic_name"),
      BT::InputPort<std::string>("action_name"),
      BT::InputPort<std::string>("motion_type"),
      BT::InputPort<std::string>("planning_group_name"),
      BT::InputPort<std::string>("target_joint_angles"),
      BT::InputPort<std::string>("target_poses"),
      BT::InputPort<std::string>("end_effector_frame"),
      BT::InputPort<std::string>("reference_frame"),
      BT::InputPort<double>("joint_max_velocity_scaling_factor"),
      BT::InputPort<double>("joint_max_acceleration_scaling_factor"),
      BT::InputPort<double>("cs_max_velocity_scaling_factor"),
      BT::InputPort<double>("cs_max_acceleration_scaling_factor"),
      BT::InputPort<double>("eef_step"),
      BT::InputPort<double>("jump_threshold"),
      BT::InputPort<bool>("avoid_collisions")
    };
  }

  BT::NodeStatus tick() override
  {
    // Placeholder: always succeed, ignore all inputs
    return BT::NodeStatus::SUCCESS;
  }
};

}  // namespace bt_trigger

#endif  // BT_TRIGGER__BT_NODES__PLACEHOLDER_NODE_HPP_

