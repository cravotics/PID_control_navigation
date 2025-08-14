#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <visualization_msgs/msg/marker.hpp>
#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <ctime>

class GoalSetterNode : public rclcpp::Node
{
public:
    GoalSetterNode() : Node("goal_setter_node")
    {
        // Publisher for goal points
        goal_pub_ = this->create_publisher<geometry_msgs::msg::PointStamped>("/goal_point", 10);
        
        // Publisher for boundary markers
        boundary_pub_ = this->create_publisher<visualization_msgs::msg::Marker>("/boundary_markers", 10);
        
        // Timer to publish boundary markers
        boundary_timer_ = this->create_wall_timer(
            std::chrono::seconds(1),
            std::bind(&GoalSetterNode::publishBoundaryMarkers, this));

        RCLCPP_INFO(this->get_logger(), "Goal Setter Node initialized");
        RCLCPP_INFO(this->get_logger(), "10m x 10m navigation area: X[-5,5], Y[-5,5]");
        RCLCPP_INFO(this->get_logger(), "Commands:");
        RCLCPP_INFO(this->get_logger(), "  set <x> <y>  - Set goal position");
        RCLCPP_INFO(this->get_logger(), "  random       - Set random goal");
        RCLCPP_INFO(this->get_logger(), "  corners      - Cycle through corner positions");
        RCLCPP_INFO(this->get_logger(), "  quit         - Exit");
        
        publishBoundaryMarkers();
        
        // Start interactive goal setting
        startInteractiveMode();
    }

private:
    void startInteractiveMode()
    {
        std::thread input_thread([this]() {
            std::string input;
            while (rclcpp::ok()) {
                std::cout << "\nEnter command: ";
                std::getline(std::cin, input);
                
                if (input == "quit" || input == "q") {
                    rclcpp::shutdown();
                    break;
                }
                
                processCommand(input);
            }
        });
        input_thread.detach();
    }

    void processCommand(const std::string& command)
    {
        std::istringstream iss(command);
        std::string cmd;
        iss >> cmd;

        if (cmd == "set") {
            double x, y;
            if (iss >> x >> y) {
                setGoal(x, y);
            } else {
                RCLCPP_WARN(this->get_logger(), "Usage: set <x> <y>");
            }
        } else if (cmd == "random") {
            setRandomGoal();
        } else if (cmd == "corners") {
            cycleCorners();
        } else {
            RCLCPP_WARN(this->get_logger(), "Unknown command: %s", cmd.c_str());
        }
    }

    void setGoal(double x, double y)
    {
        // Constrain to 10m x 10m area
        x = std::clamp(x, -5.0, 5.0);
        y = std::clamp(y, -5.0, 5.0);

        geometry_msgs::msg::PointStamped goal_msg;
        goal_msg.header.frame_id = "odom";
        goal_msg.header.stamp = this->now();
        goal_msg.point.x = x;
        goal_msg.point.y = y;
        goal_msg.point.z = 0.0;

        goal_pub_->publish(goal_msg);
        RCLCPP_INFO(this->get_logger(), "Goal set to: (%.2f, %.2f)", x, y);
    }

    void setRandomGoal()
    {
        // Generate random position within 10m x 10m area
        double x = -5.0 + (rand() / double(RAND_MAX)) * 10.0;
        double y = -5.0 + (rand() / double(RAND_MAX)) * 10.0;
        setGoal(x, y);
    }

    void cycleCorners()
    {
        static int corner_index = 0;
        double corners[][2] = {
            {-4.5, -4.5},  // Bottom-left
            {4.5, -4.5},   // Bottom-right
            {4.5, 4.5},    // Top-right
            {-4.5, 4.5}    // Top-left
        };
        
        setGoal(corners[corner_index][0], corners[corner_index][1]);
        corner_index = (corner_index + 1) % 4;
        
        const char* corner_names[] = {"Bottom-Left", "Bottom-Right", "Top-Right", "Top-Left"};
        RCLCPP_INFO(this->get_logger(), "Next corner will be: %s", 
                   corner_names[corner_index]);
    }

    void publishBoundaryMarkers()
    {
        visualization_msgs::msg::Marker boundary;
        boundary.header.frame_id = "odom";
        boundary.header.stamp = this->now();
        boundary.ns = "boundary";
        boundary.id = 0;
        boundary.type = visualization_msgs::msg::Marker::LINE_STRIP;
        boundary.action = visualization_msgs::msg::Marker::ADD;
        
        boundary.pose.orientation.w = 1.0;
        boundary.scale.x = 0.05;  // Line width
        
        boundary.color.r = 0.0;
        boundary.color.g = 1.0;
        boundary.color.b = 0.0;
        boundary.color.a = 1.0;
        
        // Define boundary points (10m x 10m square)
        geometry_msgs::msg::Point p;
        
        // Bottom edge
        p.x = -5.0; p.y = -5.0; p.z = 0.0; boundary.points.push_back(p);
        p.x = 5.0; p.y = -5.0; p.z = 0.0; boundary.points.push_back(p);
        // Right edge
        p.x = 5.0; p.y = 5.0; p.z = 0.0; boundary.points.push_back(p);
        // Top edge
        p.x = -5.0; p.y = 5.0; p.z = 0.0; boundary.points.push_back(p);
        // Left edge (close the square)
        p.x = -5.0; p.y = -5.0; p.z = 0.0; boundary.points.push_back(p);
        
        boundary_pub_->publish(boundary);
    }

    rclcpp::Publisher<geometry_msgs::msg::PointStamped>::SharedPtr goal_pub_;
    rclcpp::Publisher<visualization_msgs::msg::Marker>::SharedPtr boundary_pub_;
    rclcpp::TimerBase::SharedPtr boundary_timer_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<GoalSetterNode>());
    rclcpp::shutdown();
    return 0;
}
