# Dextro Gen3 System Documentation

## Table of Contents
1. [Getting Started (New Engineers)](#getting-started-new-engineers)
2. [Package Integration Guide (For Existing Packages)](#package-integration-guide-for-existing-packages)
3. [System Overview](#system-overview)
4. [Architecture](#architecture)
5. [Core Components](#core-components)
6. [Behavior Tree System](#behavior-tree-system)
7. [Integration Patterns](#integration-patterns)
8. [Configuration System](#configuration-system)
9. [Communication Architecture](#communication-architecture)
10. [File Structure](#file-structure)
11. [Development Workflows](#development-workflows)
12. [Troubleshooting Guide](#troubleshooting-guide)

---

## 1. Getting Started (New Engineers)

### 1.1 Prerequisites

**Required Software**:
- **ROS 2 Humble** (Ubuntu 22.04)
- **Python 3.10+**
- **CMake 3.10+**
- **Git**
- **Docker/Podman** (for containerized applications)

**System Requirements**:
- Ubuntu 22.04 (or WSL2 with Ubuntu 22.04)
- Minimum 8GB RAM (16GB recommended)
- Network access for robot communication

**Verify Prerequisites**:
```bash
# Check ROS 2 installation
ros2 --version
source /opt/ros/humble/setup.bash

# Check Python
python3 --version

# Check CMake
cmake --version

# Check Git
git --version
```

### 1.2 First-Time Setup

**Step 1: Clone/Navigate to Workspace**
```bash
cd /root/dextro_gen3  # Or your workspace location
```

**Step 2: Install Dependencies**
```bash
cd ws_ros2
rosdep update
rosdep install --ignore-src --from-paths src -y
```

**Step 3: Build the Workspace**
```bash
# Build all packages (first time - may take 15-30 minutes)
colcon build --symlink-install

# If build fails, try building individual packages:
colcon build --packages-select dextro_orchestrator_node
```

**Step 4: Source the Workspace**
```bash
source install/setup.bash

# Add to ~/.bashrc for persistence:
echo "source /root/dextro_gen3/ws_ros2/install/setup.bash" >> ~/.bashrc
```

**Step 5: Verify Installation**
```bash
# Check if packages are available
ros2 pkg list | grep dextro

# Verify key executables
ros2 run dextro_orchestrator_node dextro_orchestrator_node --help
```

### 1.3 Running the System for the First Time

**Option 1: Using Startup Script (Recommended)**
```bash
cd /root/dextro_gen3
./start_dextro.sh
```

**Option 2: Manual Launch**
```bash
# Terminal 1: Start orchestrator
source /opt/ros/humble/setup.bash
source /root/dextro_gen3/ws_ros2/install/setup.bash
ros2 run dextro_orchestrator_node dextro_orchestrator_node

# Terminal 2: Activate lifecycle
ros2 lifecycle set /dextro_orchestrator_node configure
ros2 lifecycle set /dextro_orchestrator_node activate
```

**What to Expect**:
- Orchestrator node starts in "unconfigured" state
- After activation, WebSocket server starts on port 8080
- System logs appear in terminal
- Check for any error messages

### 1.4 Verify System is Running

**Check Nodes**:
```bash
ros2 node list
# Should see: /dextro_orchestrator_node
```

**Check Topics**:
```bash
ros2 topic list
# Should see: /dextro/log, /pose/..., etc.
```

**Check Services**:
```bash
ros2 service list
# Should see lifecycle services, etc.
```

**Check Lifecycle State**:
```bash
ros2 lifecycle get /dextro_orchestrator_node
# Should show: active [3]
```

**Monitor Logs**:
```bash
ros2 topic echo /dextro/log
```

### 1.5 Common First Tasks

**Task 1: Explore the Codebase**
```bash
# Key directories to understand:
cd /root/dextro_gen3
ls -la                    # Root structure
ls ws_ros2/src/          # All ROS packages
cat dextro_config/main_config.json  # Main configuration
```

**Task 2: Build a Single Package**
```bash
cd ws_ros2
colcon build --packages-select camera_node
source install/setup.bash
```

**Task 3: Run a Test Node**
```bash
# Example: Run camera node
ros2 run camera_node camera_node

# Check if it's running
ros2 node list
```

**Task 4: View Behavior Trees**
```bash
# List available BT packages
ls ws_ros2/src/*/behavior_trees/

# View a sample tree
cat ws_ros2/src/bt_task_planner/behavior_trees/movej.xml
```

**Task 5: Test a Service**
```bash
# List available services
ros2 service list

# Get service type
ros2 service type /service_name

# Call a service (example)
ros2 service call /service_name package/srv/ServiceType "{}"
```

### 1.6 Understanding the System Flow

**Startup Sequence**:
1. Orchestrator node starts → reads `main_config.json`
2. Configures lifecycle nodes → activates them
3. WebSocket server starts → HMI can connect
4. BT Executor loads → plugins and trees discovered
5. System ready → can execute tasks

**Typical Workflow**:
1. **Configure**: Edit `dextro_config/main_config.json`
2. **Build**: `colcon build --packages-select your_package`
3. **Run**: Start orchestrator or specific nodes
4. **Monitor**: Use `ros2 topic echo`, `ros2 node list`
5. **Debug**: Check logs, verify services/nodes

### 1.7 Development Environment Setup

**VS Code Setup** (Recommended):
1. Install extensions:
   - ROS (by ms-iot or foxglove)
   - Python
   - CMake Tools
   - C/C++

2. Open workspace:
   ```bash
   cd /root/dextro_gen3
   code .
   ```

3. Configure Python interpreter:
   ```bash
   which python3
   # Use this path in VS Code settings
   ```

**Useful Commands for Development**:
```bash
# Build with verbose output
colcon build --event-handlers console_direct+

# Build specific package with debug
colcon build --packages-select your_pkg --cmake-args -DCMAKE_BUILD_TYPE=Debug

# Clean build
rm -rf build install log
colcon build

# Check for build errors
colcon build 2>&1 | grep -i error
```

### 1.8 Next Steps

After completing setup:
1. ✅ Read [System Overview](#system-overview) - Understand what the system does
2. ✅ Read [Architecture](#architecture) - Understand how components connect
3. ✅ Read [Core Components](#core-components) - Learn about key nodes
4. ✅ Read [Behavior Tree System](#behavior-tree-system) - If working with BTs
5. ✅ Read [Development Workflows](#development-workflows) - Learn common tasks
6. ✅ Bookmark [Troubleshooting Guide](#troubleshooting-guide) - For when things go wrong

**Recommended Learning Path**:
- **Day 1**: Setup, run system, explore codebase
- **Day 2**: Understand orchestrator, config system
- **Day 3**: Learn BT system, create simple node
- **Day 4**: Integrate your first BT package
- **Week 2**: Deep dive into specific components you'll work with

---

## 2. Package Integration Guide (For Existing Packages)

> **For Engineers**: If you have an existing ROS2 package and need to integrate it into Dextro Gen3, this section is for you.

### 2.1 Integration Decision Tree

**First, determine your package type:**

1. **Is it a Behavior Tree package?** → Go to [Section 2.2](#22-integrating-bt-packages)
2. **Is it a ROS node/service/action?** → Go to [Section 2.3](#23-integrating-ros-nodes)
3. **Is it a sensor driver?** → Go to [Section 2.4](#24-integrating-sensor-nodes)
4. **Is it a manipulation component?** → Go to [Section 2.5](#25-integrating-manipulation-components)

### 2.2 Integrating BT Packages

**Your package has BT nodes and trees? Follow these steps:**

#### Step 1: Verify Package Structure
```bash
your_package/
├── CMakeLists.txt
├── package.xml
├── include/your_pkg/your_node.hpp
├── src/your_node.cpp
└── behavior_trees/  # OR bt_trees/
    └── your_tree.xml
```

#### Step 2: Check BT Node Registration
**Your `.cpp` files MUST end with:**
```cpp
#include "behaviortree_cpp/bt_factory.h"
BT_REGISTER_NODES(factory)
{
    factory.registerNodeType<YourNode>("YourNodeName");
    // OR for ROS nodes:
    // factory.registerBuilder<YourROSNode>("YourROSNode", builder);
}
```

**If missing, add it!**

#### Step 3: Update CMakeLists.txt
**Ensure plugins are built as SHARED libraries:**
```cmake
add_library(your_node_plugin SHARED src/your_node.cpp)
target_compile_definitions(your_node_plugin PRIVATE BT_PLUGIN_EXPORT)
install(TARGETS your_node_plugin
  LIBRARY DESTINATION share/${PROJECT_NAME}/bt_plugins
  ARCHIVE DESTINATION share/${PROJECT_NAME}/bt_plugins
  RUNTIME DESTINATION share/${PROJECT_NAME}/bt_plugins
)
```

#### Step 4: Install Behavior Trees
```cmake
install(DIRECTORY behavior_trees
  DESTINATION share/${PROJECT_NAME}/behavior_trees
)
```

#### Step 5: Add to BT Executor Config
**Edit**: `ws_ros2/src/dextro_task_planner/dextro_task_executor/config/bt_executor.yaml`

```yaml
plugins:
  - your_package/bt_plugins  # Add this line

behavior_trees:
  - your_package/behavior_trees  # Add this line
```

#### Step 6: Build and Verify
```bash
cd /root/dextro_gen3/ws_ros2
colcon build --packages-select your_package
source install/setup.bash

# Verify plugins installed
ls install/your_package/share/your_package/bt_plugins/
# Should see .so files

# Verify trees installed
ls install/your_package/share/your_package/behavior_trees/
# Should see .xml files
```

#### Step 7: Test Integration
```bash
# Start BT executor
ros2 launch dextro_task_executor bt_executor.launch.py

# Check logs for:
# [INFO] Loading plugins from directory: .../your_package/bt_plugins
# [INFO] Loaded plugin: .../your_node.so
```

**Common Issues:**
- ❌ Plugin not loading → Check `BT_PLUGIN_EXPORT` and install path
- ❌ Node not found → Check `BT_REGISTER_NODES` macro
- ❌ Tree not found → Check tree install path and YAML config

### 2.3 Integrating ROS Nodes

**Your package has ROS nodes/services/actions? Follow these steps:**

#### Step 1: Determine Node Type
- **Standard Node**: Regular ROS2 node
- **Lifecycle Node**: Managed lifecycle (configure/activate/deactivate)
- **Action Server**: Provides actions
- **Service Server**: Provides services

#### Step 2: Add to Configuration
**Edit**: `dextro_config/main_config.json`

```json
{
  "nodes": [
    {
      "name": "your_node_name",
      "type": "ros",  // or "standard" for launch files
      "package": "your_package",
      "executable": "your_executable",
      "required": true,
      "config": {
        "parameters": [
          {
            "name": "param_name",
            "type": "string",
            "value": "param_value"
          }
        ]
      }
    }
  ]
}
```

#### Step 3: Create Launch File (Optional)
**If using launch files, create**: `your_package/launch/your_node.launch.py`

```python
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='your_package',
            executable='your_executable',
            name='your_node_name',
            parameters=[{'param': 'value'}]
        )
    ])
```

#### Step 4: Build and Test
```bash
colcon build --packages-select your_package
source install/setup.bash

# Test node
ros2 run your_package your_executable

# Verify it's running
ros2 node list
ros2 topic list
ros2 service list  # If provides services
```

### 2.4 Integrating Sensor Nodes

**Your package is a sensor driver? Follow these steps:**

#### Step 1: Use Lifecycle Management
**Recommended**: Make it a lifecycle node for proper startup/shutdown

```python
from rclpy.lifecycle import LifecycleNode

class YourSensorNode(LifecycleNode):
    def on_configure(self, state):
        # Initialize sensor
        return TransitionCallbackReturn.SUCCESS
    
    def on_activate(self, state):
        # Start sensor data acquisition
        return TransitionCallbackReturn.SUCCESS
```

#### Step 2: Add to Sensor Config
**Edit**: `dextro_config/dextro_ext_sensors.json`

```json
{
  "nodes": [
    {
      "node": {
        "name": "your_sensor_node",
        "type": "ros",
        "package": "your_package",
        "executable": "your_sensor_node",
        "required": true,
        "config": {
          "ip_address": "192.168.1.10",
          "parameters": [...]
        }
      }
    }
  ]
}
```

#### Step 3: Publish Standard Topics
**Follow existing sensor patterns:**
- Camera: `/camera_*/image_raw` (sensor_msgs/Image)
- Laser: `/laser_*/scan` (sensor_msgs/LaserScan)
- Use appropriate message types

### 2.5 Integrating Manipulation Components

**Your package extends manipulation capabilities?**

#### Option A: Add BT Plugins
- Follow [Section 2.2](#22-integrating-bt-packages)
- Add to `manipulation_bt_plugins` or create new package
- Register in `bt_executor.yaml`

#### Option B: Add Action Server
- Create action definition in `dextro_manipulation_interfaces/`
- Implement action server
- Add to manipulation launch files

### 2.6 Integration Checklist

**Before Integration:**
- [ ] Package builds successfully in isolation
- [ ] All dependencies are in `package.xml`
- [ ] No hardcoded paths (use `ament_index_cpp`)
- [ ] ROS2 Humble compatible
- [ ] Follows ROS2 naming conventions

**For BT Packages:**
- [ ] `BT_REGISTER_NODES` macro present
- [ ] `BT_PLUGIN_EXPORT` in CMakeLists.txt
- [ ] Plugins install to `share/package_name/bt_plugins/`
- [ ] Trees install to `share/package_name/behavior_trees/`
- [ ] Added to `bt_executor.yaml`

**For ROS Nodes:**
- [ ] Added to `main_config.json` or launch file
- [ ] Parameters configurable
- [ ] Lifecycle managed (if needed)
- [ ] Error handling implemented

**After Integration:**
- [ ] Package builds in workspace
- [ ] Node starts without errors
- [ ] Services/topics/actions available
- [ ] Can communicate with other nodes
- [ ] Logs appear correctly
- [ ] Lifecycle transitions work (if applicable)

### 2.7 Common Integration Scenarios

#### Scenario 1: Tool Change Package
**You have**: BT package for tool changing
**Integration**:
1. Follow BT package integration (Section 2.2)
2. Add service for tool ID (if needed)
3. Create tool-specific subtrees
4. Add to `bt_executor.yaml`

#### Scenario 2: New Sensor Driver
**You have**: Camera/Laser/Sensor driver
**Integration**:
1. Make it lifecycle-managed
2. Add to `dextro_ext_sensors.json`
3. Publish standard message types
4. Handle errors gracefully

#### Scenario 3: Custom Action Server
**You have**: Action server for specific task
**Integration**:
1. Define action in appropriate interface package
2. Implement action server
3. Add BT node to call action (if needed)
4. Register in BT executor

#### Scenario 4: Configuration-Driven Node
**You have**: Node that needs configuration
**Integration**:
1. Add config to `main_config.json`
2. Use `ConfigManager` to load config
3. Make parameters configurable
4. Validate configuration on startup

### 2.8 Testing Your Integration

**Step 1: Build and Verify**
```bash
colcon build --packages-select your_package
source install/setup.bash
```

**Step 2: Test in Isolation**
```bash
# Run your node
ros2 run your_package your_executable

# Verify it works
ros2 node list
ros2 topic list
ros2 service list
```

**Step 3: Test with System**
```bash
# Start full system
./start_dextro.sh

# Or start specific components
ros2 launch your_package your_launch_file.launch.py
```

**Step 4: Verify Integration Points**
- ✅ Can other nodes see your topics/services?
- ✅ Can BT executor load your plugins?
- ✅ Does configuration load correctly?
- ✅ Do lifecycle transitions work?
- ✅ Are logs appearing in `/dextro/log`?

### 2.9 Troubleshooting Integration Issues

**Issue: Package builds but node doesn't start**
- Check: Executable name matches `package.xml`
- Check: Dependencies installed
- Check: Configuration correct

**Issue: BT plugin not loading**
- Check: `BT_PLUGIN_EXPORT` present
- Check: Install path correct
- Check: Added to `bt_executor.yaml`
- Check: `.so` file exists in install directory

**Issue: Service/Action not found**
- Check: Service/Action server node running
- Check: Service/Action name correct
- Check: Interface package built

**Issue: Configuration not loading**
- Check: JSON syntax valid
- Check: Config path correct
- Check: Config manager can find file

**See Section 12 (Troubleshooting Guide) for more details.**

### 2.10 Quick Integration Reference

| Package Type | Config File | Install Path | Integration Steps |
|-------------|-------------|--------------|------------------|
| BT Package | `bt_executor.yaml` | `share/pkg/bt_plugins/` | Add to plugins + trees |
| ROS Node | `main_config.json` | Standard ROS install | Add node config |
| Sensor | `dextro_ext_sensors.json` | Standard ROS install | Add sensor config |
| Action/Service | Interface package | Standard ROS install | Define + implement |

---

## 3. System Overview

---

## 1. System Overview

### 1.1 Purpose
- ROS 2 (Humble) robotic manipulation system for industrial automation
- Universal Robots UR5e with sensor integration
- Behavior tree-based task execution
- Centralized orchestration

### 1.2 Key Technologies
- **ROS 2 Humble**: Core framework
- **BehaviorTree.CPP**: Task execution engine
- **MoveIt**: Motion planning
- **Universal Robots ROS2 Driver**: Robot control
- **Docker/Podman**: Containerization
- **WebSocket**: HMI interface (port 8080)

### 1.3 System Capabilities
- Robot manipulation (UR5e)
- Vision system (IDS cameras + liquid lens autofocus)
- 3D scanning (Micro Epsilon ScanControl)
- Height measurement (laser profiler)
- Plane teaching via ArUco markers
- Task orchestration and lifecycle management
- Web-based HMI interface

---

## 2. Architecture

### 2.1 Component Layers
1. **Orchestration Layer**: `dextro_orchestrator_node` - System coordinator
2. **Task Execution Layer**: BT Executor - Executes behavior trees
3. **Manipulation Layer**: MoveIt + BT Engine - Motion planning
4. **Sensor Layer**: Camera, Laser, Liquid Lens nodes
5. **Robot Layer**: UR Driver + Dashboard client
6. **Interface Layer**: WebSocket server for HMI

### 2.2 Key Integration Points
- Orchestrator manages all node lifecycles
- BT Executor loads plugins dynamically from `share/package_name/bt_plugins/`
- Behavior trees loaded from `share/package_name/behavior_trees/`
- Configuration-driven via JSON files

---

## 3. Core Components

### 3.1 Dextro Orchestrator Node
**Location**: `ws_ros2/src/dextro_orchestrator_node/`

**Key Files**:
- `dextro_orchestrator_node.py`: Main orchestrator (LifecycleNode)
- `ws_server.py`: WebSocket server (port 8080)
- `config_manager.py`: Configuration loader (singleton)
- `base_mo_class.py`: Base class with logging

**Services/Topics**:
- `/dextro/log`: Centralized logging
- `/pose/{pose_name}`: Pose updates (TransientLocal QoS)
- WebSocket: Real-time HMI communication

### 3.2 Behavior Tree Executor
**Location**: `ws_ros2/src/dextro_task_planner/dextro_task_executor/`

**Configuration**: `config/bt_executor.yaml`

**Key Features**:
- Dynamic plugin loading from `.so` files
- Tree loading from XML files
- Action server for tree execution
- Groot2 visualization (port 1667)
- JSON blackboard configuration

**Integration Pattern**:
```yaml
plugins:
  - your_package/bt_plugins  # Add here

behavior_trees:
  - your_package/behavior_trees  # Add here
```

### 3.3 Manipulation Stack
**Location**: `ws_ros2/src/dextro_manipulation/`

**Components**:
- `dextro_bt_engine/`: Core BT execution engine
- `manipulation_ros/`: Action server for manipulation
- `manipulation_bt_plugins/`: Custom BT nodes
- `dextro_manipulation_interfaces/`: Action/Message definitions

### 3.4 Sensor Nodes
- **Camera Node**: `camera_node/` - Lifecycle-managed camera interface
- **IDS Camera**: `ids_camera_driver_ros/` - IDS Peak SDK integration
- **Liquid Lens**: `liquid_lens_driver/` - Varioptic control (TCP/IP, 24-70V)
- **Laser Node**: `laser_node/` - Laser profiler
- **Micro Epsilon**: `micro_epsilon_scancontrol_driver/` - 3D scanning

### 3.5 Plane Teaching (ArUco)
**Location**: `ws_ros2/src/raad_cleaning/raad_transforms/`

**Services**:
- `/record_marker_pose`: Record marker positions
- `/compute_and_commit_plane`: Compute and save plane

**Configuration**: `config/planes.yaml`

**Workflow**: Place markers → Record → Compute → TF published

---

## 4. Behavior Tree System

### 4.1 BT Package Structure
```
your_bt_package/
├── CMakeLists.txt
├── package.xml
├── include/your_pkg/your_node.hpp
├── src/your_node.cpp  # Must end with BT_REGISTER_NODES
└── behavior_trees/your_tree.xml
```

### 4.2 Creating BT Nodes - Key Points
1. **Node Class**: Inherit from `BT::ActionNode` or `BT::StatefulActionNode`
2. **Registration**: End `.cpp` file with `BT_REGISTER_NODES(factory)`
3. **CMakeLists.txt**: 
   - Build as `SHARED` library
   - Add `BT_PLUGIN_EXPORT` compile definition
   - Install to `share/${PROJECT_NAME}/bt_plugins/`
4. **ROS Nodes**: Use `BT_RegisterROSPlugins` if node needs ROS

### 4.3 Integration Steps
1. Build package: `colcon build --packages-select your_pkg`
2. Verify: Check `install/your_pkg/share/your_pkg/bt_plugins/` for `.so` files
3. Update: Add to `bt_executor.yaml` under `plugins:` and `behavior_trees:`
4. Restart: BT executor auto-discovers plugins

---

## 5. Integration Patterns

### 5.1 Adding ROS Node
- Add to `main_config.json` under `nodes` array
- Types: `"ros"`, `"standard"`, `"docker"`
- Use lifecycle for managed nodes

### 5.2 Adding Service
- Create `.srv` file in `srv/` directory
- Generate interfaces in `CMakeLists.txt`: `rosidl_generate_interfaces()`
- Create service server in node

### 5.3 Adding Action
- Create `.action` file in `action/` directory
- Generate interfaces
- Create action server with goal/cancel/accepted handlers

---

## 6. Configuration System

### 6.1 Main Configuration
**Location**: `dextro_config/main_config.json`

**Structure**:
- `robots`: Robot configuration (model, IP)
- `nodes`: Node definitions and parameters
- `poses`: Predefined poses (tcp, waypoint, feature)

**Manager**: `dextro_orchestrator_node/config_manager.py` (singleton)

### 6.2 BT Executor Config
**Location**: `dextro_task_executor/config/bt_executor.yaml`

**Key Parameters**:
- `plugins`: Plugin directories to load
- `behavior_trees`: Tree directories to load
- `tick_frequency`: Execution frequency (Hz)
- `groot2_port`: Visualization port

### 6.3 Other Configs
- `dextro_ext_sensors.json`: Sensor node configurations
- `planes.yaml`: ArUco plane definitions

---

## 7. Communication Architecture

### 7.1 ROS2 Topics
- `/dextro/log`: System logs (String)
- `/pose/{pose_name}`: Poses (String, TransientLocal)
- `/liquid_lens_driver/focus_state`: Focus state (1Hz)
- `/camera_*/image_raw`: Camera feeds
- `/aruco_detections`: ArUco markers

### 7.2 ROS2 Services
- `/liquid_lens_driver/set_focus_voltage`: Focus control
- `/record_marker_pose`: Record ArUco marker
- `/compute_and_commit_plane`: Compute plane
- Lifecycle: `/node_name/configure`, `/node_name/activate`

### 7.3 ROS2 Actions
- `/execute_tree`: Execute BT (bt_task_planner)
- `/dextro_bt_execution_server`: BT execution (dextro_task_executor)
- `/motion_command`: Manipulation action

### 7.4 WebSocket
- **Port**: 8080
- **Purpose**: HMI communication
- **Features**: State updates, image streaming, commands

---

## 8. File Structure

### 8.1 Root Structure
```
dextro_gen3/
├── dextro_config/          # System configuration
├── ws_ros2/src/            # ROS2 packages
│   ├── dextro_orchestrator_node/
│   ├── dextro_task_planner/
│   ├── dextro_manipulation/
│   └── ... (other packages)
├── start_dextro.sh         # Startup script
└── docker_scripts/         # Container scripts
```

### 8.2 Key Locations
| Component | Path |
|-----------|------|
| Orchestrator | `ws_ros2/src/dextro_orchestrator_node/` |
| BT Executor | `ws_ros2/src/dextro_task_planner/dextro_task_executor/` |
| Manipulation | `ws_ros2/src/dextro_manipulation/` |
| Plane Teaching | `ws_ros2/src/raad_cleaning/raad_transforms/` |
| Config | `dextro_config/` |

### 8.3 Build Artifacts
- **Plugins**: `install/package_name/share/package_name/bt_plugins/`
- **Trees**: `install/package_name/share/package_name/behavior_trees/`

---

## 9. Development Workflows

### 9.1 Starting System
```bash
# Method 1: Startup script
./start_dextro.sh

# Method 2: Manual
ros2 run dextro_orchestrator_node dextro_orchestrator_node
ros2 lifecycle set /dextro_orchestrator_node configure
ros2 lifecycle set /dextro_orchestrator_node activate
```

### 9.2 Building Packages
```bash
# Single package
colcon build --packages-select package_name

# All packages
colcon build --symlink-install

# With debug
colcon build --cmake-args -DCMAKE_BUILD_TYPE=Debug
```

### 9.3 Adding BT Package - Quick Steps
1. Create package structure
2. Implement nodes with `BT_REGISTER_NODES`
3. Create CMakeLists.txt with `BT_PLUGIN_EXPORT`
4. Build: `colcon build --packages-select your_pkg`
5. Update `bt_executor.yaml`
6. Verify: Check install directories

### 9.4 Debugging
- **BT Status**: `ros2 topic echo /bt_status`
- **Groot2**: Connect to port 1667
- **Services**: `ros2 service list`, `ros2 service call`
- **Nodes**: `ros2 node list`, `ros2 node info /node_name`

---

## 10. Troubleshooting Guide

### 10.1 BT Plugin Not Loading
**Check**:
- `BT_PLUGIN_EXPORT` in CMakeLists.txt?
- Installed to `share/package_name/bt_plugins/`?
- Added to `bt_executor.yaml`?
- `.so` file exists?

**Solution**: Verify install directory, rebuild, check logs

### 10.2 BT Node Not Found
**Check**:
- `BT_REGISTER_NODES` at end of `.cpp`?
- Node name matches registration?
- Plugin loaded successfully?

**Solution**: Check registration macro, verify node name spelling

### 10.3 Service Not Available
**Check**:
- Service server node running?
- Service name correct?
- Service type matches?

**Solution**: `ros2 service list`, check node status

### 10.4 Lifecycle Node Issues
**Check**:
- Node running?
- Lifecycle services available?

**Solution**: 
```bash
ros2 lifecycle get /node_name
ros2 lifecycle set /node_name configure
ros2 lifecycle set /node_name activate
```

### 10.5 Configuration Issues
**Check**:
- Config file exists?
- JSON syntax valid?
- Config manager finding file?

**Solution**: Validate JSON, check config path in logs

### 10.6 Where to Find Answers
- **Config Issues**: Check `dextro_config/`, `config_manager.py` logs
- **BT Issues**: Check `bt_executor.yaml`, plugin registration, executor logs
- **Service/Action**: Check definitions, node implementation, `ros2 service list`
- **Integration**: Check `bt_executor.yaml`, install directories, `package.xml`

---

## Quick Reference

### Important Paths
- Main Config: `dextro_config/main_config.json`
- BT Executor Config: `dextro_task_executor/config/bt_executor.yaml`
- Startup Script: `start_dextro.sh`

### Important Services
- `/liquid_lens_driver/set_focus_voltage`: Set camera focus
- `/record_marker_pose`: Record ArUco marker
- `/compute_and_commit_plane`: Compute plane

### Important Topics
- `/dextro/log`: System logs
- `/liquid_lens_driver/focus_state`: Focus state
- `/aruco_detections`: ArUco markers

### Important Nodes
- `dextro_orchestrator_node`: Main orchestrator
- `task_planner_bt_executor`: BT executor
- `manipulation_action_server`: Manipulation server
- `raad_transforms`: Plane estimation

---

## Best Practices

1. **BT Development**: Always use `BT_REGISTER_NODES`, `BT_PLUGIN_EXPORT`
2. **Configuration**: Validate JSON, use version control, document parameters
3. **Code Organization**: Follow existing structure, use namespaces
4. **Testing**: Test services/nodes individually, verify lifecycle transitions

---

## 12. Quick Start Checklist for New Engineers

### Pre-Flight Checklist
- [ ] ROS 2 Humble installed and sourced
- [ ] Workspace cloned/navigated to
- [ ] Dependencies installed (`rosdep install`)
- [ ] Workspace built successfully (`colcon build`)
- [ ] Workspace sourced (`source install/setup.bash`)
- [ ] Can list ROS packages (`ros2 pkg list | grep dextro`)
- [ ] Can run a test node (`ros2 run dextro_orchestrator_node --help`)

### First Run Checklist
- [ ] Orchestrator starts without errors
- [ ] Lifecycle transitions work (configure → activate)
- [ ] Can see nodes (`ros2 node list`)
- [ ] Can see topics (`ros2 topic list`)
- [ ] Can see services (`ros2 service list`)
- [ ] Logs are appearing (`ros2 topic echo /dextro/log`)

### Development Readiness Checklist
- [ ] VS Code/extensions configured
- [ ] Can build single package
- [ ] Understand where config files are
- [ ] Know how to check logs
- [ ] Know how to restart nodes
- [ ] Bookmarked troubleshooting section

### Common First Questions Answered

**Q: Where do I start?**  
A: Section 1 (Getting Started) → Setup → Run system → Explore codebase

**Q: How do I add a new feature?**  
A: Section 5 (Integration Patterns) → Choose pattern → Follow steps

**Q: How do I create a BT node?**  
A: Section 4 (Behavior Tree System) → Follow BT node creation steps

**Q: Something's not working?**  
A: Section 11 (Troubleshooting) → Find symptom → Follow solution

**Q: Where is configuration?**  
A: Section 7 (Configuration System) → `dextro_config/main_config.json`

**Q: How do components communicate?**  
A: Section 8 (Communication Architecture) → Topics, Services, Actions

**Q: Where do I find X?**  
A: Section 9 (File Structure) → Key locations table

---

**Document Version**: 1.0  
**Last Updated**: 2025  
**Maintained By**: Dextro Gen3 Development Team

**For New Engineers**: Start with Section 1 (Getting Started) and work through sequentially.  
**For Experienced Developers**: Jump to relevant sections using Table of Contents.

