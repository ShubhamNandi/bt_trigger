# Tool Configuration & State Management Guide

## Where Tool State is Stored

### Current Implementation (Phase 1)

**Tool state is stored IN-MEMORY ONLY** - it is NOT persisted to disk.

| Location | What's Stored | Persistence |
|----------|--------------|-------------|
| `active_tool_id_` (atomic variable) | Current active tool ID | No - Lost on restart |
| `blackboard_->get("active_tool_id")` | Current tool ID (for BT) | No - Lost on restart |
| `previous_tool_id` | Previous tool ID | No - Only in service response message |
| `default_tool_id` | Startup tool ID | Yes - From `config/tools.yaml` |

**Important:** When the node restarts, it always starts with `default_tool_id: -1` (idle).

### Code Locations

```52:54:include/bt_trigger/bt_executor_node.hpp
  // Thread-safe state (shared with blackboard via reference)
  std::atomic<int32_t> active_tool_id_;
  std::atomic<bool> tool_changed_;
```

```123:133:src/bt_executor_node.cpp
  // Update atomic state (thread-safe)
  int32_t previous_tool_id = active_tool_id_.exchange(requested_tool_id);
  tool_changed_.store(true);

  // Also update blackboard for BT nodes that read from it
  blackboard_->set("active_tool_id", requested_tool_id);
  blackboard_->set("tool_changed", true);

  response->success = true;
  response->message = "Tool changed from " + std::to_string(previous_tool_id) +
                      " to " + std::to_string(requested_tool_id);
```

---

## Where to Change Tool IDs

### 1. Tool ID Range (Validation)

**File:** `config/tools.yaml`

```yaml
min_tool_id: -1   # Minimum allowed tool ID
max_tool_id: 2    # Maximum allowed tool ID
```

**What it does:** Defines the valid range for tool IDs. Service calls with IDs outside this range will be rejected.

**Example:** To allow tools 0-5:
```yaml
min_tool_id: -1
max_tool_id: 5
```

---

### 2. Tool ID Checks in Behavior Tree

**File:** `trees/main_tree.xml`

Each tool has a condition check with a hardcoded `tool_id`:

```xml
<!-- Tool 0 -->
<Sequence name="Tool0Sequence">
  <IsTool tool_id="0" name="CheckTool0"/>
  <SubTree ID="Tool0Behavior"/>
</Sequence>

<!-- Tool 1 -->
<Sequence name="Tool1Sequence">
  <IsTool tool_id="1" name="CheckTool1"/>
  <SubTree ID="Tool1Behavior"/>
</Sequence>
```

**To add a new tool (e.g., Tool 3):**

1. **Update `config/tools.yaml`:**
   ```yaml
   max_tool_id: 3  # Change from 2 to 3
   ```

2. **Add to `trees/main_tree.xml`:**
   ```xml
   <!-- Tool 3 -->
   <Sequence name="Tool3Sequence">
     <IsTool tool_id="3" name="CheckTool3"/>
     <SubTree ID="Tool3Behavior"/>
   </Sequence>
   ```

3. **Add subtree definition:**
   ```xml
   <BehaviorTree ID="Tool3Behavior">
     <Sequence name="Tool3Actions">
       <AlwaysSuccess name="Tool3Placeholder"/>
     </Sequence>
   </BehaviorTree>
   ```

---

### 3. Default Tool on Startup

**File:** `config/tools.yaml`

```yaml
default_tool_id: -1  # -1 = idle, or use 0, 1, 2, etc.
```

**What it does:** Sets the initial tool when the node starts.

---

## Quick Reference: Changing Tool IDs

### Scenario 1: Change Tool ID Range

**Example:** Allow tools 0-10 instead of 0-2

1. Edit `config/tools.yaml`:
   ```yaml
   max_tool_id: 10
   ```

2. Rebuild:
   ```bash
   colcon build --packages-select bt_trigger
   source install/setup.bash
   ```

---

### Scenario 2: Add a New Tool

**Example:** Add Tool 3

1. **Update `config/tools.yaml`:**
   ```yaml
   max_tool_id: 3
   ```

2. **Update `trees/main_tree.xml`:**
   - Add tool sequence in `ReactiveFallback`
   - Add tool subtree definition

3. **Rebuild and restart:**
   ```bash
   colcon build --packages-select bt_trigger
   source install/setup.bash
   ros2 launch bt_trigger bt_trigger.launch.py
   ```

---

### Scenario 3: Change Default Startup Tool

**Example:** Start with Tool 1 instead of idle

1. Edit `config/tools.yaml`:
   ```yaml
   default_tool_id: 1  # Change from -1 to 1
   ```

2. Restart node (no rebuild needed)

---

## Adding Persistence (Future Enhancement)

Currently, tool state is **NOT persisted**. If you need persistence:

### Option 1: Save to File on Change

Add to `handleSetTool()` in `src/bt_executor_node.cpp`:

```cpp
// After updating tool
std::ofstream file("/tmp/current_tool.txt");
file << requested_tool_id;
file.close();
```

### Option 2: Load from File on Startup

Add to `BTExecutorNode()` constructor:

```cpp
// Try to load previous tool from file
std::ifstream file("/tmp/current_tool.txt");
if (file.is_open()) {
  int32_t saved_tool;
  file >> saved_tool;
  if (isValidToolId(saved_tool)) {
    active_tool_id_.store(saved_tool);
  }
  file.close();
}
```

### Option 3: ROS 2 Parameters (Recommended for Phase 2)

Use ROS 2 parameter persistence (requires parameter server support).

---

## Checking Current Tool State

### Method 1: Service Response

When you call the service, the response includes the previous tool:

```bash
ros2 service call /bt/set_active_tool bt_trigger/srv/SetTool "{tool_id: 1}"
# Response: "Tool changed from -1 to 1"
```

### Method 2: Add a Get Service (Future)

You could add a `GetTool` service to query current state:

```cpp
// In bt_executor_node.hpp
rclcpp::Service<bt_trigger::srv::GetTool>::SharedPtr get_tool_service_;

// In service callback
response->current_tool_id = active_tool_id_.load();
response->previous_tool_id = previous_tool_id_;  // Need to store this
```

---

## Summary

| What | Where | Persists? |
|------|-------|-----------|
| **Current Tool ID** | `active_tool_id_` (atomic) | No |
| **Previous Tool ID** | Only in service response | No |
| **Tool ID Range** | `config/tools.yaml` | Yes |
| **Tool Definitions** | `trees/main_tree.xml` | Yes |
| **Default Tool** | `config/tools.yaml` | Yes |

**Key Points:**
- Tool IDs are defined in **config file** and **XML**
- Current tool state is **NOT persisted** (in-memory only)
- Node always starts with `default_tool_id` on restart
- To change tool IDs: Edit `config/tools.yaml` and `trees/main_tree.xml`

