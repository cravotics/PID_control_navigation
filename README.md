# PID Navigation for TurtleBot3 Waffle

This package implements PID-based navigation for TurtleBot3 Waffle robot in Gazebo simulation within a 10m x 10m area.

## Features

- **PID Controller**: Custom 2D PID controller for linear and angular motion
- **Goal Setting**: Interactive goal setting with multiple methods
- **Visualization**: RViz integration with goal markers and boundary visualization
- **Gazebo Simulation**: Custom world with visual markers for the 10m x 10m navigation area

## Prerequisites

Make sure you have the following packages installed:

```bash
sudo apt install ros-humble-turtlebot3*
sudo apt install ros-humble-gazebo-*
sudo apt install ros-humble-navigation2
sudo apt install ros-humble-nav2-bringup
```

Set TurtleBot3 model:
```bash
echo "export TURTLEBOT3_MODEL=waffle" >> ~/.bashrc
source ~/.bashrc
```

## Building the Package

```bash
cd ~/pid_lab
colcon build --packages-select pid_navigation
source install/setup.bash
```

## Running the System

### 🚀 **ONE-COMMAND LAUNCH (Recommended)**

Start everything with a single command:

```bash
# Option 1: Using the start script (easiest)
cd ~/pid_lab
./start_pid_navigation.sh

# Option 2: Direct launch command
cd ~/pid_lab
source install/setup.bash
export TURTLEBOT3_MODEL=waffle
ros2 launch pid_navigation pid_navigation_complete.launch.py
```

This single command will start:
- ✅ Gazebo simulation with TurtleBot3 Waffle
- ✅ PID controller node
- ✅ Interactive goal setter
- ✅ RViz visualization (if config exists)
- ✅ Welcome message with instructions

### ⚡ **Quick Setup Aliases (Optional)**

For even faster access, add aliases to your shell:

```bash
# Add to ~/.bashrc
source ~/pid_lab/pid_navigation_aliases.sh

# Then use simple commands:
pid_nav          # Start complete system
test_goal1       # Send test goal (2,1)
test_goal2       # Send test goal (-2,-1.5)
pid_pos          # Monitor robot position
```

### Individual Components

If you prefer to run components separately:

1. **Start Gazebo with TurtleBot3:**
```bash
export TURTLEBOT3_MODEL=waffle
ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py
```

2. **Start PID Controller:**
```bash
ros2 run pid_navigation pid_controller_node
```

3. **Start Goal Setter:**
```bash
ros2 run pid_navigation goal_setter_node
```

4. **Start RViz:**
```bash
rviz2 -d ~/pid_lab/config/pid_navigation.rviz
```

## Using the Goal Setter

The goal setter node provides an interactive command-line interface:

### Commands:
- `set <x> <y>` - Set goal to specific coordinates (e.g., `set 2.5 -1.0`)
- `random` - Set a random goal within the 10m x 10m area
- `corners` - Cycle through corner positions
- `quit` or `q` - Exit the program

### Examples:
```
Enter command: set 3.0 2.0
Enter command: random
Enter command: corners
Enter command: quit
```

## PID Parameters

The PID controller can be tuned using ROS2 parameters:

### Linear Motion PID:
- `linear_kp`: Proportional gain (default: 2.0)
- `linear_ki`: Integral gain (default: 0.1)
- `linear_kd`: Derivative gain (default: 0.5)

### Angular Motion PID:
- `angular_kp`: Proportional gain (default: 4.0)
- `angular_ki`: Integral gain (default: 0.2)
- `angular_kd`: Derivative gain (default: 0.8)

### Tolerances:
- `goal_tolerance`: Distance tolerance to goal (default: 0.1m)
- `angle_tolerance`: Angle tolerance for turning (default: 0.1 rad)

### Updating Parameters at Runtime:
```bash
ros2 param set /pid_controller linear_kp 1.5
ros2 param set /pid_controller angular_kp 3.0
```

## Navigation Area

The robot operates within a **10m x 10m area**:
- X coordinates: [-5.0, 5.0]
- Y coordinates: [-5.0, 5.0]
- Center: (0, 0)

Visual markers in Gazebo and RViz indicate:
- **Red cylinder**: Center of area (0, 0)
- **Green boxes**: Corner positions
- **Green boundary lines**: Area boundaries (RViz)

## Monitoring Performance

### Terminal Output
The PID controller logs status every 2 seconds:
```
Pos: (1.23, -0.45) | Goal: (3.00, 2.00) | Dist: 2.123 | Angle Err: 0.785 | Vel: (0.456, 1.234)
```

### RViz Visualization
- Robot pose and orientation
- Goal marker (red sphere)
- Navigation area boundary
- Laser scan data

### Topics for Analysis
Monitor these topics for detailed analysis:
```bash
# Robot velocity commands
ros2 topic echo /cmd_vel

# Robot odometry
ros2 topic echo /odom

# Goal positions
ros2 topic echo /goal_point
```

## Testing Scenarios

### 1. Corner-to-Corner Navigation
```bash
# In goal setter terminal:
corners
# Press Enter multiple times to cycle through all corners
```

### 2. Random Goal Testing
```bash
# In goal setter terminal:
random
# Repeat multiple times to test various positions
```

### 3. Precision Testing
```bash
# Test precise positioning:
set 0.0 0.0     # Return to center
set 1.0 1.0     # Small displacement
set -2.5 3.5    # Larger displacement
```

### 4. PID Tuning
Start with conservative gains and gradually increase:
```bash
# Conservative (slower, stable)
ros2 param set /pid_controller linear_kp 1.0
ros2 param set /pid_controller angular_kp 2.0

# Aggressive (faster, may oscillate)
ros2 param set /pid_controller linear_kp 3.0
ros2 param set /pid_controller angular_kp 6.0
```

## Troubleshooting

### Robot Not Moving
1. Check if TurtleBot3 model is set: `echo $TURTLEBOT3_MODEL`
2. Verify Gazebo is running and robot is spawned
3. Check PID controller is receiving odometry: `ros2 topic hz /odom`

### Poor Performance
1. Adjust PID gains based on behavior:
   - **Oscillation**: Reduce Kp, increase Kd
   - **Slow response**: Increase Kp
   - **Steady-state error**: Increase Ki
2. Check goal tolerance settings
3. Verify clean build: `colcon build --packages-select pid_navigation --cmake-clean-cache`

### RViz Issues
1. Ensure correct fixed frame: "odom"
2. Check topic names match the published topics
3. Reset RViz configuration if needed

## Original PID Playground

The original 1D PID test is still available:
```bash
./build/pid_playground [Kp] [Ki] [Kd]
```

## File Structure

```
pid_lab/
├── src/
│   ├── pid_playground.cpp          # Original 1D PID test
│   ├── pid_controller_node.cpp     # ROS2 PID controller
│   └── goal_setter_node.cpp        # Interactive goal setting
├── include/
│   ├── pid.hpp                     # Original 1D PID class
│   └── pid2d.hpp                   # 2D PID class for navigation
├── launch/
│   └── pid_navigation.launch.py    # Complete system launch
├── config/
│   └── pid_navigation.rviz         # RViz configuration
├── worlds/
│   └── pid_test_world.world        # Custom Gazebo world
├── CMakeLists.txt                  # Build configuration
└── package.xml                     # ROS2 package info
```
