#!/bin/bash

# PID Navigation Complete Launch Script
# This script launches everything in one command

echo "🚀 Starting PID Navigation System..."
echo "======================================"

# Set environment variables
export TURTLEBOT3_MODEL=waffle
echo "✅ TurtleBot3 model set to: $TURTLEBOT3_MODEL"

# Source ROS2 and workspace
source /opt/ros/humble/setup.bash
cd /home/jagadeesh/pid_lab
source install/setup.bash
echo "✅ ROS2 environment sourced"

# Check if packages are built
if [ ! -d "install/pid_navigation" ]; then
    echo "⚠️  Package not built. Building now..."
    colcon build --packages-select pid_navigation
    source install/setup.bash
fi

echo "✅ Workspace ready"
echo ""
echo "🎯 Launching complete PID navigation system..."
echo "   - Gazebo simulation"
echo "   - TurtleBot3 Waffle robot" 
echo "   - PID controller"
echo "   - Interactive goal setter"
echo "   - RViz visualization"
echo ""
echo "⏳ Please wait for all components to load..."
echo ""

# Launch everything
ros2 launch pid_navigation pid_navigation_complete.launch.py
