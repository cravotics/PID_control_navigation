#!/bin/bash

# Test script for PID Navigation
echo "Testing PID Navigation System"
echo "=========================================="

# Set environment
export TURTLEBOT3_MODEL=waffle
source /opt/ros/humble/setup.bash

# Launch the system in background
echo "1. Launching Gazebo simulation..."
ros2 launch turtlebot3_gazebo empty_world.launch.py &
GAZEBO_PID=$!

sleep 8  # Wait for Gazebo to start

echo "2. Starting PID controller..."
cd /home/jagadeesh/pid_lab
source install/setup.bash
ros2 run pid_navigation pid_controller_node &
PID_CONTROLLER_PID=$!

sleep 2  # Wait for controller to start

echo "3. System is ready! Testing with goal commands..."

# Test 1: Set a simple goal
echo "Test 1: Setting goal to (2, 1)"
ros2 topic pub --once /goal_point geometry_msgs/msg/PointStamped \
  '{header: {frame_id: "odom"}, point: {x: 2.0, y: 1.0, z: 0.0}}'

sleep 5

# Monitor robot position
echo "Monitoring robot position..."
ros2 topic echo /odom --field pose.pose.position --once

echo "Test completed! Check Gazebo to see the robot movement."
echo "To stop: kill $GAZEBO_PID $PID_CONTROLLER_PID"

# Keep script running
echo "Press Ctrl+C to stop the test..."
wait
