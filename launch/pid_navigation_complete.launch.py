import os
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, TimerAction, ExecuteProcess
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():
    # Get package directories
    turtlebot3_gazebo_dir = get_package_share_directory('turtlebot3_gazebo')
    
    # Launch TurtleBot3 in Gazebo with empty world
    gazebo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            os.path.join(turtlebot3_gazebo_dir, 'launch', 'empty_world.launch.py')
        ])
    )
    
    # PID Controller Node (start after Gazebo loads)
    pid_controller = TimerAction(
        period=5.0,  # Wait 5 seconds for Gazebo to load
        actions=[
            Node(
                package='pid_navigation',
                executable='pid_controller_node',
                name='pid_controller',
                output='screen',
                parameters=[{
                    'linear_kp': 2.0,
                    'linear_ki': 0.1,
                    'linear_kd': 0.5,
                    'angular_kp': 4.0,
                    'angular_ki': 0.2,
                    'angular_kd': 0.8,
                    'goal_tolerance': 0.1,
                    'angle_tolerance': 0.1,
                }]
            )
        ]
    )
    
    # Goal Setter Node (start after PID controller)
    goal_setter = TimerAction(
        period=7.0,  # Wait 7 seconds total
        actions=[
            Node(
                package='pid_navigation',
                executable='goal_setter_node',
                name='goal_setter',
                output='screen'
            )
        ]
    )
    
    # Welcome message
    welcome_msg = TimerAction(
        period=10.0,  # After everything has started
        actions=[
            ExecuteProcess(
                cmd=['bash', '-c', '''
echo "=============================================="
echo "🎯 PID Navigation System Ready!"
echo "=============================================="
echo "✅ Gazebo: TurtleBot3 Waffle loaded"
echo "✅ PID Controller: Active and waiting for goals"
echo "✅ Goal Setter: Interactive mode ready"
echo ""
echo "📋 GOAL SETTER COMMANDS:"
echo "  set <x> <y>  - Set goal position (e.g., set 3.0 2.0)"
echo "  random       - Set random goal within 10x10m area"
echo "  corners      - Cycle through corner positions"
echo "  quit         - Exit goal setter"
echo ""
echo "🎮 TESTING COMMANDS (open new terminal):"
echo "  ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped \\'{header: {frame_id: \\"odom\\"}, point: {x: 2.0, y: 1.0, z: 0.0}}\\'"
echo "  ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped \\'{header: {frame_id: \\"odom\\"}, point: {x: -2.0, y: -1.5, z: 0.0}}\\'"
echo ""
echo "📊 MONITORING:"
echo "  ros2 topic echo /odom --field pose.pose.position"
echo "  ros2 topic echo /cmd_vel"
echo ""
echo "Navigation area: 10m x 10m (X: [-5,5], Y: [-5,5])"
echo "=============================================="
                '''],
                output='screen'
            )
        ]
    )

    return LaunchDescription([
        gazebo_launch,
        pid_controller,
        goal_setter,
        welcome_msg
    ])
