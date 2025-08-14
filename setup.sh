#!/bin/bash

# PID Navigation Setup Script
echo "Setting up PID Navigation environment..."

# Set TurtleBot3 model
export TURTLEBOT3_MODEL=waffle
echo "export TURTLEBOT3_MODEL=waffle" >> ~/.bashrc

# Source the workspace
cd /home/jagadeesh/pid_lab
source install/setup.bash

echo "Setup complete!"
echo ""
echo "To run the complete system:"
echo "  ros2 launch pid_navigation pid_navigation.launch.py"
echo ""
echo "To run components separately:"
echo "  1. ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py"
echo "  2. ros2 run pid_navigation pid_controller_node"
echo "  3. ros2 run pid_navigation goal_setter_node"
echo "  4. rviz2 -d config/pid_navigation.rviz"
echo ""
echo "Goal setter commands:"
echo "  set <x> <y>  - Set goal position"
echo "  random       - Random goal"
echo "  corners      - Cycle corners"
echo "  quit         - Exit"
