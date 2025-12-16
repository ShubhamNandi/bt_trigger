#include "bt_trigger/bt_executor_node.hpp"
#include "bt_trigger/bt_nodes/is_tool_condition.hpp"

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>

namespace bt_trigger
{

BTExecutorNode::BTExecutorNode(const rclcpp::NodeOptions & options)
: Node("bt_executor_node", options),
  active_tool_id_(-1),
  previous_tool_id_(-1),
  tool_changed_(false)
{
  // Declare parameters
  this->declare_parameter("tick_rate", 10.0);
  this->declare_parameter("tree_file", "trees/main_tree.xml");
  this->declare_parameter("default_tool_id", -1);
  this->declare_parameter("min_tool_id", -1);
  this->declare_parameter("max_tool_id", 2);
  this->declare_parameter("state_file_path", std::string("state/tool_state.json"));

  // Get parameters
  tick_rate_ = this->get_parameter("tick_rate").as_double();
  tree_file_ = this->get_parameter("tree_file").as_string();
  default_tool_id_ = this->get_parameter("default_tool_id").as_int();
  min_tool_id_ = this->get_parameter("min_tool_id").as_int();
  max_tool_id_ = this->get_parameter("max_tool_id").as_int();
  std::string state_path_param = this->get_parameter("state_file_path").as_string();
  
  // Resolve state file path from config
  // Simple: relative paths resolve to source package, absolute paths used as-is
  if (state_path_param.find("/") == 0) {
    // Absolute path - use as-is
    state_file_path_ = state_path_param;
  } else if (state_path_param.find("~/") == 0) {
    // Expand ~ to home directory
    const char* home = getenv("HOME");
    if (home) {
      state_file_path_ = std::string(home) + state_path_param.substr(1);
    } else {
      state_file_path_ = state_path_param;
      RCLCPP_WARN(this->get_logger(), "HOME environment variable not set, using path as-is");
    }
  } else {
    // Relative path - resolve relative to source package directory
    // Get workspace root from package share directory
    std::string package_share = ament_index_cpp::get_package_share_directory("bt_trigger");
    std::filesystem::path share_path(package_share);
    // package_share = /workspace/install/bt_trigger/share/bt_trigger
    // Go up 4 levels to get workspace root
    std::filesystem::path workspace_path = share_path.parent_path().parent_path().parent_path().parent_path();
    state_file_path_ = (workspace_path / "src" / "bt_trigger" / state_path_param).string();
  }
  
  // Always log the state file path on startup
  RCLCPP_INFO(this->get_logger(), "State JSON file path: %s", state_file_path_.c_str());

  // Try to load persisted state
  loadState();
  
  // Check if valid state was loaded
  int32_t loaded_current = active_tool_id_.load();
  int32_t loaded_previous = previous_tool_id_.load();
  bool state_loaded = (isValidToolId(loaded_current) && isValidToolId(loaded_previous));
  
  // If no persisted state was loaded, use default
  if (!state_loaded) {
    active_tool_id_.store(default_tool_id_);
    previous_tool_id_.store(default_tool_id_);
    RCLCPP_INFO(this->get_logger(), "Using default tool ID: %d", default_tool_id_);
  }

  RCLCPP_INFO(this->get_logger(), "Initializing BT Executor Node");
  RCLCPP_INFO(this->get_logger(), "  Tick rate: %.1f Hz", tick_rate_);
  RCLCPP_INFO(this->get_logger(), "  Tree file: %s", tree_file_.c_str());
  RCLCPP_INFO(this->get_logger(), "  Default tool ID: %d", default_tool_id_);
  RCLCPP_INFO(this->get_logger(), "  Valid tool range: [%d, %d]", min_tool_id_, max_tool_id_);

  // Register custom nodes and initialize BT
  registerCustomNodes();
  initializeBehaviorTree();

  // Create service
  set_tool_service_ = this->create_service<bt_trigger::srv::SetTool>(
    "/bt/set_active_tool",
    std::bind(&BTExecutorNode::handleSetTool, this,
              std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(), "Service created: /bt/set_active_tool");

  // Create timer for BT ticking
  auto tick_period = std::chrono::duration<double>(1.0 / tick_rate_);
  tick_timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::milliseconds>(tick_period),
    std::bind(&BTExecutorNode::tickTree, this));

  RCLCPP_INFO(this->get_logger(), "BT Executor Node initialized and running");
}

void BTExecutorNode::registerCustomNodes()
{
  // Register IsTool condition node using a builder function
  // We pass atomic references to allow thread-safe access
  factory_.registerBuilder<IsToolCondition>(
    "IsTool",
    [this](const std::string& name, const BT::NodeConfig& config) {
      return std::make_unique<IsToolCondition>(
        name, config,
        std::ref(active_tool_id_),
        std::ref(tool_changed_));
    });

  RCLCPP_INFO(this->get_logger(), "Registered custom BT nodes");
}

void BTExecutorNode::initializeBehaviorTree()
{
  // Get package share directory
  std::string package_share = ament_index_cpp::get_package_share_directory("bt_trigger");
  std::string tree_path = package_share + "/" + tree_file_;

  RCLCPP_INFO(this->get_logger(), "Loading behavior tree from: %s", tree_path.c_str());

  // Create blackboard
  blackboard_ = BT::Blackboard::create();
  
  // Initialize blackboard values
  blackboard_->set("active_tool_id", active_tool_id_.load());
  blackboard_->set("tool_changed", tool_changed_.load());

  // Create tree from file
  try {
    tree_ = std::make_unique<BT::Tree>(factory_.createTreeFromFile(tree_path, blackboard_));
    RCLCPP_INFO(this->get_logger(), "Behavior tree loaded successfully");
  } catch (const std::exception & e) {
    RCLCPP_ERROR(this->get_logger(), "Failed to load behavior tree: %s", e.what());
    throw;
  }
}

bool BTExecutorNode::isValidToolId(int32_t tool_id) const
{
  return tool_id >= min_tool_id_ && tool_id <= max_tool_id_;
}

void BTExecutorNode::handleSetTool(
  const std::shared_ptr<bt_trigger::srv::SetTool::Request> request,
  std::shared_ptr<bt_trigger::srv::SetTool::Response> response)
{
  int32_t requested_tool_id = request->tool_id;

  RCLCPP_INFO(this->get_logger(), "Received set_tool request: tool_id=%d", requested_tool_id);

  // Validate tool ID
  if (!isValidToolId(requested_tool_id)) {
    response->success = false;
    response->message = "Invalid tool_id: " + std::to_string(requested_tool_id) +
                        ". Valid range: [" + std::to_string(min_tool_id_) +
                        ", " + std::to_string(max_tool_id_) + "]";
    RCLCPP_WARN(this->get_logger(), "%s", response->message.c_str());
    return;
  }

  // Update atomic state (thread-safe)
  int32_t previous_tool_id = active_tool_id_.exchange(requested_tool_id);
  previous_tool_id_.store(previous_tool_id);
  tool_changed_.store(true);

  // Also update blackboard for BT nodes that read from it
  blackboard_->set("active_tool_id", requested_tool_id);
  blackboard_->set("tool_changed", true);

  // Persist state to JSON file
  saveState();

  response->success = true;
  response->message = "Tool changed from " + std::to_string(previous_tool_id) +
                      " to " + std::to_string(requested_tool_id);

  RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
}

void BTExecutorNode::tickTree()
{
  if (!tree_) {
    RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 5000,
                         "Behavior tree not initialized");
    return;
  }

  // Tick the tree
  BT::NodeStatus status = tree_->tickOnce();

  // Log status changes (throttled to avoid spam)
  static BT::NodeStatus last_status = BT::NodeStatus::IDLE;
  if (status != last_status) {
    RCLCPP_DEBUG(this->get_logger(), "BT status: %s",
                 BT::toStr(status).c_str());
    last_status = status;
  }

  // Reset tool_changed flag after tick processes it
  if (tool_changed_.load()) {
    tool_changed_.store(false);
    blackboard_->set("tool_changed", false);
  }

  // Handle tree completion (if tree finishes, it restarts)
  if (status == BT::NodeStatus::SUCCESS || status == BT::NodeStatus::FAILURE) {
    RCLCPP_DEBUG(this->get_logger(), "Tree completed with status: %s. Resetting for next tick.",
                 BT::toStr(status).c_str());
    tree_->haltTree();
  }
}

void BTExecutorNode::saveState() const
{
  try {
    // Create directory if it doesn't exist
    std::filesystem::path state_path(state_file_path_);
    std::filesystem::path state_dir = state_path.parent_path();
    if (!state_dir.empty() && !std::filesystem::exists(state_dir)) {
      std::filesystem::create_directories(state_dir);
      RCLCPP_DEBUG(this->get_logger(), "Created state directory: %s", state_dir.c_str());
    }

    std::ofstream file(state_file_path_);
    if (!file.is_open()) {
      RCLCPP_WARN(this->get_logger(), "Failed to open state file for writing: %s", 
                  state_file_path_.c_str());
      return;
    }

    int32_t current = active_tool_id_.load();
    int32_t previous = previous_tool_id_.load();

    // Write simple JSON format
    file << "{\n";
    file << "  \"current_tool_id\": " << current << ",\n";
    file << "  \"previous_tool_id\": " << previous << "\n";
    file << "}\n";

    file.close();
    RCLCPP_DEBUG(this->get_logger(), "State saved: current=%d, previous=%d", current, previous);
  } catch (const std::exception & e) {
    RCLCPP_ERROR(this->get_logger(), "Error saving state: %s", e.what());
  }
}

void BTExecutorNode::loadState()
{
  try {
    std::ifstream file(state_file_path_);
    if (!file.is_open()) {
      RCLCPP_INFO(this->get_logger(), "No persisted state file found at: %s. Using defaults.", 
                  state_file_path_.c_str());
      return;
    }

    // Simple JSON parser for our format
    std::string line;
    int32_t current = -1;
    int32_t previous = -1;

    while (std::getline(file, line)) {
      // Remove whitespace
      line.erase(0, line.find_first_not_of(" \t"));
      line.erase(line.find_last_not_of(" \t") + 1);

      // Parse current_tool_id
      if (line.find("\"current_tool_id\"") != std::string::npos) {
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
          std::string value = line.substr(colon_pos + 1);
          value.erase(0, value.find_first_not_of(" \t,"));
          value.erase(value.find_last_not_of(" \t,") + 1);
          current = std::stoi(value);
        }
      }

      // Parse previous_tool_id
      if (line.find("\"previous_tool_id\"") != std::string::npos) {
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
          std::string value = line.substr(colon_pos + 1);
          value.erase(0, value.find_first_not_of(" \t,"));
          value.erase(value.find_last_not_of(" \t,") + 1);
          previous = std::stoi(value);
        }
      }
    }

    file.close();

    // Validate and set loaded values
    if (isValidToolId(current) && isValidToolId(previous)) {
      active_tool_id_.store(current);
      previous_tool_id_.store(previous);
      RCLCPP_INFO(this->get_logger(), "Loaded persisted state: current=%d, previous=%d", 
                  current, previous);
    } else if (current != -1 || previous != -1) {
      RCLCPP_WARN(this->get_logger(), "Loaded invalid tool IDs from state file (current=%d, previous=%d). Using defaults.", 
                  current, previous);
    }
  } catch (const std::exception & e) {
    RCLCPP_WARN(this->get_logger(), "Error loading state: %s. Using defaults.", e.what());
  }
}

}  // namespace bt_trigger

