#include "consumer_dog/comms_nodes.hpp"

#include <memory>

#include "rclcpp/rclcpp.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  auto publisher = consumer_dog::create_publisher_node();
  auto subscriber = consumer_dog::create_subscriber_node();

  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(publisher);
  executor.add_node(subscriber);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}

