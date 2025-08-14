#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <visualization_msgs/msg/marker.hpp>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <cmath>
#include "pid2d.hpp"

class PIDControllerNode : public rclcpp::Node
{
public:
    PIDControllerNode() : Node("pid_controller_node")
    {
        // Initialize PID controller with default gains
        PID2D::PIDGains linear_gains{2.0, 0.1, 0.5};   // Kp, Ki, Kd for linear motion
        PID2D::PIDGains angular_gains{4.0, 0.2, 0.8};  // Kp, Ki, Kd for angular motion
        
        pid_controller_ = std::make_unique<PID2D>(linear_gains, angular_gains);
        
        // Set limits for velocities
        pid_controller_->setLinearLimits(-0.8, 0.8, -0.5, 0.5);   // max linear vel: 0.8 m/s
        pid_controller_->setAngularLimits(-2.0, 2.0, -1.0, 1.0);  // max angular vel: 2.0 rad/s
        
        pid_controller_->reset();

        // Declare parameters
        this->declare_parameter("linear_kp", 2.0);
        this->declare_parameter("linear_ki", 0.1);
        this->declare_parameter("linear_kd", 0.5);
        this->declare_parameter("angular_kp", 4.0);
        this->declare_parameter("angular_ki", 0.2);
        this->declare_parameter("angular_kd", 0.8);
        this->declare_parameter("goal_tolerance", 0.1);
        this->declare_parameter("angle_tolerance", 0.1);

        // Publishers
        cmd_vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
        marker_pub_ = this->create_publisher<visualization_msgs::msg::Marker>("/goal_marker", 10);

        // Subscribers
        goal_sub_ = this->create_subscription<geometry_msgs::msg::PointStamped>(
            "/goal_point", 10,
            std::bind(&PIDControllerNode::goalCallback, this, std::placeholders::_1));
        
        odom_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/odom", 10,
            std::bind(&PIDControllerNode::odomCallback, this, std::placeholders::_1));

        // Timer for control loop
        control_timer_ = this->create_wall_timer(
            std::chrono::milliseconds(50),  // 20 Hz
            std::bind(&PIDControllerNode::controlLoop, this));

        RCLCPP_INFO(this->get_logger(), "PID Controller Node initialized");
        
        // Initialize goal position (center of 10x10 area)
        goal_x_ = 0.0;
        goal_y_ = 0.0;
        has_goal_ = false;
        
        publishGoalMarker();
    }

private:
    void goalCallback(const geometry_msgs::msg::PointStamped::SharedPtr msg)
    {
        // Constrain goal to 10m x 10m area centered at origin
        goal_x_ = std::clamp(msg->point.x, -5.0, 5.0);
        goal_y_ = std::clamp(msg->point.y, -5.0, 5.0);
        has_goal_ = true;
        goal_reached_ = false;
        
        // Reset PID controller for new goal
        pid_controller_->reset();
        
        RCLCPP_INFO(this->get_logger(), "New goal received: (%.2f, %.2f)", goal_x_, goal_y_);
        publishGoalMarker();
    }

    void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg)
    {
        current_x_ = msg->pose.pose.position.x;
        current_y_ = msg->pose.pose.position.y;
        
        // Extract yaw from quaternion
        tf2::Quaternion q;
        tf2::fromMsg(msg->pose.pose.orientation, q);
        tf2::Matrix3x3 m(q);
        double roll, pitch;
        m.getRPY(roll, pitch, current_yaw_);
        
        has_odom_ = true;
    }

    void controlLoop()
    {
        if (!has_goal_ || !has_odom_) {
            return;
        }

        // Get parameters
        double linear_kp = this->get_parameter("linear_kp").as_double();
        double linear_ki = this->get_parameter("linear_ki").as_double();
        double linear_kd = this->get_parameter("linear_kd").as_double();
        double angular_kp = this->get_parameter("angular_kp").as_double();
        double angular_ki = this->get_parameter("angular_ki").as_double();
        double angular_kd = this->get_parameter("angular_kd").as_double();
        double goal_tolerance = this->get_parameter("goal_tolerance").as_double();
        double angle_tolerance = this->get_parameter("angle_tolerance").as_double();

        // Update PID gains
        pid_controller_->setLinearGains(linear_kp, linear_ki, linear_kd);
        pid_controller_->setAngularGains(angular_kp, angular_ki, angular_kd);

        // Calculate distance and angle to goal
        double dx = goal_x_ - current_x_;
        double dy = goal_y_ - current_y_;
        double distance_to_goal = std::sqrt(dx * dx + dy * dy);
        double angle_to_goal = std::atan2(dy, dx);
        double angle_error = angle_to_goal - current_yaw_;

        // Normalize angle error to [-pi, pi]
        while (angle_error > M_PI) angle_error -= 2 * M_PI;
        while (angle_error < -M_PI) angle_error += 2 * M_PI;

        geometry_msgs::msg::Twist cmd_vel;

        if (distance_to_goal < goal_tolerance) {
            // Goal reached
            cmd_vel.linear.x = 0.0;
            cmd_vel.angular.z = 0.0;
            
            if (!goal_reached_) {
                RCLCPP_INFO(this->get_logger(), "Goal reached! Distance: %.3f m", distance_to_goal);
                goal_reached_ = true;
            }
        } else {
            // Use PID controller to calculate velocities
            double dt = 0.05;  // 20 Hz
            
            // If angle error is large, prioritize turning
            if (std::abs(angle_error) > angle_tolerance) {
                cmd_vel.linear.x = 0.2;  // Slow forward motion while turning
                cmd_vel.angular.z = pid_controller_->stepAngular(angle_error, dt);
            } else {
                // Move towards goal
                cmd_vel.linear.x = pid_controller_->stepLinear(distance_to_goal, dt);
                cmd_vel.angular.z = pid_controller_->stepAngular(angle_error, dt);
            }

            // Safety limits
            cmd_vel.linear.x = std::clamp(cmd_vel.linear.x, 0.0, 0.8);  // Only forward motion
            cmd_vel.angular.z = std::clamp(cmd_vel.angular.z, -2.0, 2.0);
        }

        cmd_vel_pub_->publish(cmd_vel);

        // Log status periodically
        static int log_counter = 0;
        if (++log_counter % 40 == 0) {  // Every 2 seconds
            RCLCPP_INFO(this->get_logger(), 
                "Pos: (%.2f, %.2f) | Goal: (%.2f, %.2f) | Dist: %.3f | Angle Err: %.3f | Vel: (%.3f, %.3f)",
                current_x_, current_y_, goal_x_, goal_y_, distance_to_goal, angle_error,
                cmd_vel.linear.x, cmd_vel.angular.z);
        }
    }

    void publishGoalMarker()
    {
        visualization_msgs::msg::Marker marker;
        marker.header.frame_id = "odom";
        marker.header.stamp = this->now();
        marker.ns = "goal";
        marker.id = 0;
        marker.type = visualization_msgs::msg::Marker::SPHERE;
        marker.action = visualization_msgs::msg::Marker::ADD;
        
        marker.pose.position.x = goal_x_;
        marker.pose.position.y = goal_y_;
        marker.pose.position.z = 0.0;
        marker.pose.orientation.w = 1.0;
        
        marker.scale.x = 0.3;
        marker.scale.y = 0.3;
        marker.scale.z = 0.3;
        
        marker.color.r = 1.0;
        marker.color.g = 0.0;
        marker.color.b = 0.0;
        marker.color.a = 1.0;
        
        marker_pub_->publish(marker);
    }

    // ROS2 components
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
    rclcpp::Publisher<visualization_msgs::msg::Marker>::SharedPtr marker_pub_;
    rclcpp::Subscription<geometry_msgs::msg::PointStamped>::SharedPtr goal_sub_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
    rclcpp::TimerBase::SharedPtr control_timer_;

    // PID controller
    std::unique_ptr<PID2D> pid_controller_;

    // State variables
    double current_x_{0.0}, current_y_{0.0}, current_yaw_{0.0};
    double goal_x_{0.0}, goal_y_{0.0};
    bool has_goal_{false}, has_odom_{false}, goal_reached_{false};
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<PIDControllerNode>());
    rclcpp::shutdown();
    return 0;
}
