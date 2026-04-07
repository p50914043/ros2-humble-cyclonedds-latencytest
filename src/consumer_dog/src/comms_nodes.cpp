#include "consumer_dog/comms_nodes.hpp"

#include <algorithm>
#include <thread>
#include <fstream>

namespace consumer_dog
{
static std::string now_to_string()
{
  // Use pure C++ time to avoid ROS 2 API variations between distros.
  auto now = std::chrono::system_clock::now();
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
  return std::to_string(ms) + "ms";
}

PublisherNode::PublisherNode(const rclcpp::NodeOptions & options)
: Node("publisher_node", options)
{
  topic_ = this->declare_parameter<std::string>("topic", "/consumer_dog/chatter");
  rate_hz_ = this->declare_parameter<double>("rate_hz", 10.0);
  // Use int64_t to avoid ParameterValue(unsigned long) overload ambiguity.
  log_every_n_ = static_cast<uint64_t>(
    this->declare_parameter<int64_t>("publisher_log_every_n", 10));

  pub_ = this->create_publisher<std_msgs::msg::String>(topic_, rclcpp::QoS(10));


  // Use a timer with double period; rclcpp expects chrono duration, so convert from seconds.
  auto period = std::chrono::duration<double>(1.0 / std::max(0.000001, rate_hz_));
  timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&PublisherNode::on_timer, this));

  RCLCPP_INFO(this->get_logger(), "Publishing on topic '%s' at %.3f Hz", topic_.c_str(), rate_hz_);
}

void PublisherNode::on_timer()
{
  std_msgs::msg::String msg;
  msg.data = "hello seq=" + std::to_string(seq_++) + " t=" + now_to_string();
  pub_->publish(msg);

  if (log_every_n_ == 0 || (seq_ % log_every_n_) == 0) {
    RCLCPP_INFO(this->get_logger(), "Published: %s", msg.data.c_str());
  }
}

SubscriberNode::SubscriberNode(const rclcpp::NodeOptions & options)
: Node("subscriber_node", options)
{
  topic_ = this->declare_parameter<std::string>("topic", "/consumer_dog/chatter");
  stats_interval_sec_ = this->declare_parameter<double>("stats_interval_sec", 1.0);
  // Use int64_t to avoid ParameterValue(unsigned long) overload ambiguity.
  log_every_n_ = static_cast<uint64_t>(
    this->declare_parameter<int64_t>("subscriber_log_every_n", 10));
  simulated_work_ms_ = std::chrono::milliseconds(
    this->declare_parameter<int>("simulated_work_ms", 0));

  sub_ = this->create_subscription<std_msgs::msg::String>(
    topic_,
    rclcpp::QoS(10),
    std::bind(&SubscriberNode::on_message, this, std::placeholders::_1));

  auto stats_period = std::chrono::duration<double>(std::max(0.01, stats_interval_sec_));
  stats_timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(stats_period),
    std::bind(&SubscriberNode::on_stats_timer, this));

  RCLCPP_INFO(this->get_logger(), "Subscribing on topic '%s'", topic_.c_str());
}

void SubscriberNode::on_message(const std_msgs::msg::String::SharedPtr msg)
{
  // Simulate a bit of work so MultiThreadedExecutor has something to overlap.
  if (simulated_work_ms_.count() > 0) {
    std::this_thread::sleep_for(simulated_work_ms_);
  }

  auto n = received_atomic_.fetch_add(1, std::memory_order_relaxed) + 1;
  received_ = n;

  if (log_every_n_ == 0 || (n % log_every_n_) == 0) {
    RCLCPP_INFO(this->get_logger(), "Received (#%lu): %s", n, msg->data.c_str());
  }
}

void SubscriberNode::on_stats_timer()
{
  auto n = received_atomic_.load(std::memory_order_relaxed);
  RCLCPP_INFO(this->get_logger(), "Stats: received=%lu on '%s'", n, topic_.c_str());
}

std::shared_ptr<PublisherNode> create_publisher_node(const rclcpp::NodeOptions & options)
{
  return std::make_shared<PublisherNode>(options);
}

std::shared_ptr<SubscriberNode> create_subscriber_node(const rclcpp::NodeOptions & options)
{
  return std::make_shared<SubscriberNode>(options);
}

// LatencyPublisherNode implementation
LatencyPublisherNode::LatencyPublisherNode(const rclcpp::NodeOptions & options)
: Node("latency_publisher_node", options)
{
  topic_ = this->declare_parameter<std::string>("topic", "/consumer_dog/latency_test");
  rate_hz_ = this->declare_parameter<double>("rate_hz", 100.0);
  message_size_bytes_ = static_cast<size_t>(this->declare_parameter<int64_t>("message_size_bytes", 64));
  
  // 初始化 payload 数据 - 创建指定大小的填充
  // 减去 timestamp(8 字节) + sequence_number(8 字节) + message_size(4 字节) = 20 字节的固定头部
  size_t payload_size = (message_size_bytes_ > 20) ? (message_size_bytes_ - 20) : 0;
  payload_.resize(payload_size, 'A');
  
  pub_ = this->create_publisher<consumer_dog::msg::LatencyTest>(topic_, rclcpp::QoS(100));
  
  auto period = std::chrono::duration<double>(1.0 / std::max(0.000001, rate_hz_));
  timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&LatencyPublisherNode::on_timer, this));
  
  RCLCPP_INFO(this->get_logger(), 
    "Latency Publisher: publishing on topic '%s' at %.1f Hz, message size: %lu bytes", 
    topic_.c_str(), rate_hz_, message_size_bytes_);
}

void LatencyPublisherNode::on_timer()
{
  // auto msg = std::make_unique<consumer_dog::msg::LatencyTest>();
  
  auto loaned_msg = pub_->borrow_loaned_message();
  // 设置时间戳（秒为单位）
  auto now = std::chrono::high_resolution_clock::now();
  // msg->timestamp_sec = std::chrono::duration<double>(now.time_since_epoch()).count();
  
  loaned_msg.get().timestamp_sec = std::chrono::duration<double>(now.time_since_epoch()).count();
  // 设置序列号
  loaned_msg.get().sequence_number = seq_++;
  
  // 设置消息大小
  loaned_msg.get().message_size = static_cast<uint32_t>(message_size_bytes_);
  RCLCPP_INFO(this->get_logger(), "Publishing: seq=%lu, t=%s, size=%lu", 
    loaned_msg.get().sequence_number, now_to_string().c_str(), payload_.size());
  // 设置填充数据
  // loaned_msg.get().payload = payload_;
  
  pub_->publish(std::move(loaned_msg));
}

// LatencySubscriberNode implementation
LatencySubscriberNode::LatencySubscriberNode(const rclcpp::NodeOptions & options)
: Node("latency_subscriber_node", options)
{
  topic_ = this->declare_parameter<std::string>("topic", "/consumer_dog/latency_test");
  stats_interval_sec_ = this->declare_parameter<double>("stats_interval_sec", 1.0);
  
  sub_ = this->create_subscription<consumer_dog::msg::LatencyTest>(
    topic_,
    rclcpp::QoS(100),
    std::bind(&LatencySubscriberNode::on_message, this, std::placeholders::_1));
  
  auto stats_period = std::chrono::duration<double>(std::max(0.01, stats_interval_sec_));
  stats_timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(stats_period),
    std::bind(&LatencySubscriberNode::on_stats_timer, this));

  // 打开延迟日志文件
  latency_log_file_.open("/tmp/latency_log.csv", std::ios::out | std::ios::trunc);
  if (!latency_log_file_.is_open()) {
    RCLCPP_WARN(this->get_logger(), "Failed to open latency log file: /tmp/latency_log.csv");
  } else {
    // 写入 CSV 表头
    // latency_log_file_ << "sequence_number,latency_us\n";
    RCLCPP_INFO(this->get_logger(), "Latency log file opened: /tmp/latency_log.csv");
  }
  RCLCPP_INFO(this->get_logger(), "Latency Subscriber: subscribing on topic '%s'", topic_.c_str());
}

void LatencySubscriberNode::on_message(const consumer_dog::msg::LatencyTest::SharedPtr msg)
{
  // 计算延迟(微秒单位)
  auto now = std::chrono::high_resolution_clock::now();
  auto timestamp = std::chrono::duration<double>(msg->timestamp_sec);
  auto latency = now - std::chrono::time_point<std::chrono::high_resolution_clock>(
    std::chrono::duration_cast<std::chrono::high_resolution_clock::duration>(timestamp));
  
  double latency_us = std::chrono::duration<double, std::micro>(latency).count();
  // RCLCPP_INFO(this->get_logger(), "Received: seq=%lu, t=%s, latency=%.2f μs, size=%lu", 
  //  msg->sequence_number, now_to_string().c_str(), latency_us, msg->message_size);
  
  // 存储延迟数据到文件
  {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    latencies_us_.push_back(latency_us);
    
    // 更新统计
    total_messages_++;
    
    if (total_messages_ <= 1 || latency_us < min_latency_us_) {
      min_latency_us_ = latency_us;
    }
    if (total_messages_ <= 1 || latency_us > max_latency_us_) {
      max_latency_us_ = latency_us;
    }
  }
  
  received_count_.fetch_add(1, std::memory_order_relaxed);
}

void LatencySubscriberNode::on_stats_timer()
{
  auto count = received_count_.load(std::memory_order_relaxed);
  
  std::vector<double> local_latencies;
  double local_min = 0.0, local_max = 0.0, local_avg = 0.0;
  uint64_t local_total = 0;
  
  {
    {    
      std::lock_guard<std::mutex> lock(stats_mutex_);
      local_latencies = std::move(latencies_us_);
    }

    if (!local_latencies.empty()) {
      // 复制数据到局部变量,减少锁持有时间
      local_min = min_latency_us_;
      local_max = max_latency_us_;
      local_total = total_messages_;
      
      // 计算平均延迟
      double sum = std::accumulate(local_latencies.begin(), local_latencies.end(), 0.0);
      local_avg = sum / local_latencies.size();

      latency_log_file_ << std::fixed << std::setprecision(2);
      latency_log_file_ << local_avg << "\n";
      
      // 清空延迟向量以进行下一轮统计
      // latencies_us_.clear();
      received_count_.store(0, std::memory_order_relaxed);
    }
  }
  
  // 在锁外输出日志,避免阻塞订阅回调
  if (!local_latencies.empty()) {
    RCLCPP_INFO(this->get_logger(), 
      "Latency Stats [%lu messages, size=%zu bytes]: avg=%.2f μs, min=%.2f μs, max=%.2f μs, rate=%.1f Hz",
      local_total, 
      local_latencies.size(),
      local_avg, local_min, local_max,
      count / stats_interval_sec_);
  } else {
    RCLCPP_INFO(this->get_logger(), "Latency Stats: no messages received in last interval");
  }
}

LatencySubscriberNode::~LatencySubscriberNode()
{
  if (latency_log_file_.is_open()) {
    latency_log_file_.close();
  }
}

std::shared_ptr<LatencyPublisherNode> create_latency_publisher_node(const rclcpp::NodeOptions & options)
{
  return std::make_shared<LatencyPublisherNode>(options);
}

std::shared_ptr<LatencySubscriberNode> create_latency_subscriber_node(const rclcpp::NodeOptions & options)
{
  return std::make_shared<LatencySubscriberNode>(options);
}

}  // namespace consumer_dog
