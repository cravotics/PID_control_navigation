import os
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, ExecuteProcess, TimerAction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():
    # Get package directories
    pkg_dir = get_package_share_directory('pid_navigation')
    turtlebot3_gazebo_dir = get_package_share_directory('turtlebot3_gazebo')
    
    # Launch TurtleBot3 in Gazebo with empty world
    gazebo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            os.path.join(turtlebot3_gazebo_dir, 'launch', 'turtlebot3_world.launch.py')
        ]),
        launch_arguments={
            'world': os.path.join(pkg_dir, 'worlds', 'pid_test_world.world')
        }.items()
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
        period=3.0,  # Wait 3 seconds for Gazebo to fully load
        actions=[
            Node(
                package='pid_navigation',
                executable='goal_setter_node',
                name='goal_setter',
                output='screen'
            )
        ]
    )
    
    # RViz for visualization
    rviz_config = os.path.join(pkg_dir, 'config', 'pid_navigation.rviz')
    rviz = TimerAction(
        period=5.0,  # Wait 5 seconds
        actions=[
            ExecuteProcess(
                cmd=['rviz2', '-d', rviz_config],
                output='screen'
            )
        ]
    )

    return LaunchDescription([
        gazebo_launch,
        pid_controller,
        goal_setter,
        rviz
    ])
