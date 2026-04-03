# 通信延迟测试节点

本文档介绍如何使用新增的通信延迟测试功能。

## 概述

新增了两个延迟测试节点，用于测量 ROS 2 消息从发布到订阅的端到端延迟：

- **latency_publisher_node**: 发布带有精确时间戳的消息
- **latency_subscriber_node**: 接收消息并计算延迟，实时输出统计信息

## 特性

### 可配置参数

#### Latency Publisher
- `topic`: 发布话题（默认：`/consumer_dog/latency_test`）
- `rate_hz`: 发布频率（默认：100.0 Hz）
- `message_size_bytes`: 消息大小（默认：64 字节）

#### Latency Subscriber
- `topic`: 订阅话题（默认：`/consumer_dog/latency_test`）
- `stats_interval_sec`: 统计输出间隔（默认：1.0 秒）

### 延迟统计指标

Subscriber 节点每秒输出一次统计信息：
- **avg**: 平均延迟（微秒 μs）
- **min**: 最小延迟（微秒 μs）
- **max**: 最大延迟（微秒 μs）
- **rate**: 实际接收频率（Hz）

## 使用方法

### 基本用法

```bash
# 终端 1: 启动 publisher
source /opt/ros/humble/setup.sh
source install/setup.sh
ros2 run consumer_dog latency_publisher_node

# 终端 2: 启动 subscriber
source /opt/ros/humble/setup.sh
source install/setup.sh
ros2 run consumer_dog latency_subscriber_node
```

### 自定义消息大小和频率

```bash
# Publisher: 256 字节消息，100Hz 频率
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=256 -p rate_hz:=100.0

# Subscriber: 每 2 秒输出一次统计
ros2 run consumer_dog latency_subscriber_node \
  --ros-args -p stats_interval_sec:=2.0
```

### 不同消息大小测试

```bash
# 小消息测试 (64 字节)
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=64

# 中等消息测试 (1KB)
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=1024

# 大消息测试 (8KB)
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=8192
```

### 使用 CycloneDDS 共享内存模式

```bash
# 设置环境变量
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export CYCLONEDDS_URI=file:///path/to/cyclonedds_config.xml

# 然后启动节点
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=256 -p rate_hz:=100.0
ros2 run consumer_dog latency_subscriber_node
```

## 示例输出

```
[INFO] [latency_subscriber_node]: Latency Stats [100 messages]: 
  avg=207.11 μs, min=46.08 μs, max=860.75 μs, rate=100.0 Hz
[INFO] [latency_subscriber_node]: Latency Stats [200 messages]: 
  avg=226.14 μs, min=46.08 μs, max=860.75 μs, rate=100.0 Hz
```

## 性能参考

根据历史测试数据（CycloneDDS 共享内存模式）：

| 消息大小 | 平均延迟 | 说明 |
|---------|---------|------|
| 64 字节 | ~50-100 μs | 小消息，延迟最低 |
| 256 字节 | ~100-200 μs | 中小消息 |
| 1 KB | ~200-400 μs | 中等消息 |
| 8 KB | ~500-800 μs | 较大消息 |
| 16 KB | ~800-1200 μs | 大消息 |

**注意**: 实际延迟取决于：
- RMW 实现（FastRTPS vs CycloneDDS）
- 是否启用共享内存
- 系统负载
- 网络条件（如使用网络模式）

## 与其他 RMW 对比

可以切换不同的 RMW 实现进行测试：

```bash
# 使用 FastRTPS (默认)
export RMW_IMPLEMENTATION=rmw_fastrtps_cpp

# 使用 CycloneDDS
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp

# 然后运行测试
```

## 应用场景

1. **性能基准测试**: 评估不同消息大小对延迟的影响
2. **RMW 对比**: 比较 FastRTPS 和 CycloneDDS 的性能差异
3. **共享内存验证**: 验证共享内存模式是否正常工作
4. **系统调优**: 优化 QoS 配置、线程数等参数
5. **硬件评估**: 评估不同硬件平台的通信性能
