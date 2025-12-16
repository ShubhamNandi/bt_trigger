from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os

def generate_launch_description():
    package_share = get_package_share_directory('bt_trigger')
    config_file = os.path.join(package_share, 'config', 'tools.yaml')
    
    # Use config file directly - state_file_path comes from config/tools.yaml
    # No launch argument override - path is resolved dynamically in C++ code
    return LaunchDescription([
        Node(
            package='bt_trigger',
            executable='bt_executor_node',
            name='bt_executor_node',
            output='screen',
            parameters=[config_file],
            emulate_tty=True,
        ),
    ])

