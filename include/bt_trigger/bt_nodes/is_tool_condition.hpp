#ifndef BT_TRIGGER__BT_NODES__IS_TOOL_CONDITION_HPP_
#define BT_TRIGGER__BT_NODES__IS_TOOL_CONDITION_HPP_

#include <behaviortree_cpp/condition_node.h>
#include <atomic>

namespace bt_trigger
{

/**
 * @brief Condition node that checks if the active tool matches expected ID
 * 
 * Input Port:
 *   - tool_id (int): The tool ID to check against
 * 
 * Returns:
 *   - SUCCESS if active_tool_id == tool_id
 *   - FAILURE otherwise
 */
class IsToolCondition : public BT::ConditionNode
{
public:
  IsToolCondition(
    const std::string & name,
    const BT::NodeConfig & config,
    std::atomic<int32_t> & active_tool_id,
    std::atomic<bool> & tool_changed);

  static BT::PortsList providedPorts();

  BT::NodeStatus tick() override;

private:
  std::atomic<int32_t> & active_tool_id_;
  std::atomic<bool> & tool_changed_;
};

}  // namespace bt_trigger

#endif  // BT_TRIGGER__BT_NODES__IS_TOOL_CONDITION_HPP_

