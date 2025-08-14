import os
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, TimerAction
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
    
    # PID Controller Node
    pid_controller = Node(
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
    
    # Goal Setter Node (delayed start)
    goal_setter = TimerAction(
        period=5.0,  # Wait 5 seconds for Gazebo to fully load
        actions=[
            Node(
                package='pid_navigation',
                executable='goal_setter_node',
                name='goal_setter',
                output='screen'
            )
        ]
    )

    return LaunchDescription([
        gazebo_launch,
        pid_controller,
        goal_setter
    ])
