# PID Navigation Quick Commands
# Add these to your ~/.bashrc for easy access

# Main launch command - starts everything
alias pid_nav="cd /home/jagadeesh/pid_lab && ./start_pid_navigation.sh"

# Alternative direct launch
alias pid_nav_direct="cd /home/jagadeesh/pid_lab && source install/setup.bash && export TURTLEBOT3_MODEL=waffle && ros2 launch pid_navigation pid_navigation_complete.launch.py"

# Quick test goals
alias test_goal1="source /opt/ros/humble/setup.bash && ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped '{header: {frame_id: \"odom\"}, point: {x: 2.0, y: 1.0, z: 0.0}}'"
alias test_goal2="source /opt/ros/humble/setup.bash && ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped '{header: {frame_id: \"odom\"}, point: {x: -2.0, y: -1.5, z: 0.0}}'"
alias test_goal3="source /opt/ros/humble/setup.bash && ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped '{header: {frame_id: \"odom\"}, point: {x: 3.0, y: 3.0, z: 0.0}}'"

# Monitoring commands
alias pid_pos="source /opt/ros/humble/setup.bash && ros2 topic echo /odom --field pose.pose.position"
alias pid_vel="source /opt/ros/humble/setup.bash && ros2 topic echo /cmd_vel"
alias pid_params="source /opt/ros/humble/setup.bash && ros2 param list | grep pid_controller"

# PID tuning commands
alias tune_linear="source /opt/ros/humble/setup.bash && ros2 param set /pid_controller"
alias tune_angular="source /opt/ros/humble/setup.bash && ros2 param set /pid_controller"

echo "PID Navigation aliases loaded!"
echo "Usage:"
echo "  pid_nav          - Start complete system"
echo "  test_goal1       - Send test goal (2,1)"
echo "  test_goal2       - Send test goal (-2,-1.5)"
echo "  test_goal3       - Send test goal (3,3)"
echo "  pid_pos          - Monitor robot position"
echo "  pid_vel          - Monitor velocity commands"
