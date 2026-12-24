#include "stud_hladun_cpp_pkg/student_publisher.hpp"

#include <chrono>
#include <string>

using namespace std::chrono_literals;

StudentPublisher::StudentPublisher()
: Node("stud_hladun_publisher"), counter_(0)
{
  publisher_ = create_publisher<std_msgs::msg::String>("/stud_hladun/message", 10);
  timer_ = create_wall_timer(500ms, [this]() {timer_callback();});
}

void StudentPublisher::timer_callback()
{
  std_msgs::msg::String msg;
  msg.data = "Hladun | Message #" + std::to_string(++counter_);
  publisher_->publish(msg);
  RCLCPP_INFO(get_logger(), "%s", msg.data.c_str());
}
