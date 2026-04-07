#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <numeric>
#include <fstream>
#include <mutex>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "std_msgs/msg/float64.hpp"
#include "consumer_dog/msg/latency_test.hpp"

namespace consumer_dog
{

class PublisherNode : public rclcpp::Node
{
public:
  explicit PublisherNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_timer();

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;

  std::string topic_;
  double rate_hz_{10.0};
  uint64_t seq_{0};
  uint64_t log_every_n_{10};
};

class SubscriberNode : public rclcpp::Node
{
public:
  explicit SubscriberNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_message(const std_msgs::msg::String::SharedPtr msg);
  void on_stats_timer();

  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;

  std::string topic_;
  uint64_t received_{0};
  std::atomic<uint64_t> received_atomic_{0};
  double stats_interval_sec_{1.0};
  uint64_t log_every_n_{10};
  std::chrono::milliseconds simulated_work_ms_{0};
};

class LatencyPublisherNode : public rclcpp::Node
{
public:
  explicit LatencyPublisherNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_timer();

  rclcpp::Publisher<consumer_dog::msg::LatencyTest>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;

  std::string topic_;
  double rate_hz_{100.0};
  uint64_t seq_{0};
  size_t message_size_bytes_{64};  // 可配置消息大小
  std::vector<uint8_t> payload_;   // 用于填充消息数据
};

class LatencySubscriberNode : public rclcpp::Node
{
public:
  explicit LatencySubscriberNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  ~LatencySubscriberNode();

private:
  void on_message(const consumer_dog::msg::LatencyTest::SharedPtr msg);
  void on_stats_timer();

  rclcpp::Subscription<consumer_dog::msg::LatencyTest>::SharedPtr sub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;

  std::string topic_;
  std::atomic<uint64_t> received_count_{0};
  double stats_interval_sec_{1.0};
  
  // 延迟统计 (需要线程保护)
  std::mutex stats_mutex_;  // 保护以下所有统计数据
  std::vector<double> latencies_us_;  // 微秒单位
  double min_latency_us_{0.0};
  double max_latency_us_{0.0};
  double avg_latency_us_{0.0};
  uint64_t total_messages_{0};

  std::fstream latency_log_file_;  // 在构造函数中打开
};

std::shared_ptr<PublisherNode> create_publisher_node(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
std::shared_ptr<SubscriberNode> create_subscriber_node(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
std::shared_ptr<LatencyPublisherNode> create_latency_publisher_node(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
std::shared_ptr<LatencySubscriberNode> create_latency_subscriber_node(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

}  // namespace consumer_dog
