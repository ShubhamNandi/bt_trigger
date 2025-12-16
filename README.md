# BT Trigger Package

Behavior Tree executor with ROS 2 service trigger for tool switching.

## Prerequisites

### Install BehaviorTree.CPP

```bash
# For ROS 2 Humble
sudo apt install ros-humble-behaviortree-cpp

```

**Note:** If the package is not available via apt, you may need to build BehaviorTree.CPP from source. See [BehaviorTree.CPP documentation](https://www.behaviortree.dev/).

## Building

```bash
( go inside the workspace and build the package)
colcon build --packages-select bt_trigger
source install/setup.bash
```

## Running

### Launch file
```bash
ros2 launch bt_trigger bt_trigger.launch.py
```


## Testing
(make sure the launch file is running)

### Test service call
```bash
# Set tool to ID 1
ros2 service call /bt/set_active_tool bt_trigger/srv/SetTool "{tool_id: 1}"

# Set to idle
ros2 service call /bt/set_active_tool bt_trigger/srv/SetTool "{tool_id: -1}"

# Invalid tool (should fail)
ros2 service call /bt/set_active_tool bt_trigger/srv/SetTool "{tool_id: 99}"
```

### Check service is available
```bash
ros2 service list | grep bt
```

### View logs
```bash
ros2 topic echo /rosout
```

## Configuration

Edit `config/tools.yaml` to:
- Adjust tick rate
- Change tool ID range
- Configure state file path (`state_file_path`)
- Update tool definitions

### State Persistence

Tool state (current and previous tool IDs) is automatically persisted to a JSON file:
- **Location:** `state/tool_state.json` (in source package by default)
- **Path:** Configured via `state_file_path` in `config/tools.yaml`
- **Format:** JSON with `current_tool_id` and `previous_tool_id`
- **Behavior:** State is loaded on startup and saved on each tool change

The state file path is logged on startup. Relative paths resolve to the source package directory.

## Behavior Tree

Edit `trees/main_tree.xml` to:
- Add new tool subtrees
- Modify tool behaviors
- Change tree structure

## Architecture

See `IMPLEMENTATION.md` for detailed design documentation.



