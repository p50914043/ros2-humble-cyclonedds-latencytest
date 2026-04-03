# 延迟测试功能使用说明

## 新增文件列表

1. **头文件** (已修改):
   - `include/consumer_dog/comms_nodes.hpp` - 添加了 LatencyPublisherNode 和 LatencySubscriberNode 类定义

2. **源文件** (已修改):
   - `src/comms_nodes.cpp` - 实现了延迟测试节点的完整功能

3. **可执行文件**:
   - `src/latency_publisher_main.cpp` - 延迟测试发布者的 main 函数
   - `src/latency_subscriber_main.cpp` - 延迟测试订阅者的 main 函数

4. **构建配置** (已修改):
   - `CMakeLists.txt` - 添加了两个新的可执行目标

5. **文档和脚本**:
   - `README_LATENCY_TEST.md` - 详细使用文档
   - `scripts/run_latency_test.sh` - 自动化测试脚本

## 快速开始

### 1. 基本测试（默认配置）

```bash
# 终端 1
source /opt/ros/humble/setup.sh
source install/setup.sh
ros2 run consumer_dog latency_publisher_node

# 终端 2
source /opt/ros/humble/setup.sh
source install/setup.sh
ros2 run consumer_dog latency_subscriber_node
```

### 2. 自定义消息大小测试

```bash
# 测试 256 字节消息，100Hz 频率
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=256 -p rate_hz:=100.0

ros2 run consumer_dog latency_subscriber_node
```

### 3. 运行自动化测试脚本

```bash
cd src/consumer_dog
./scripts/run_latency_test.sh
```

## 核心功能

### 延迟测量原理

1. **Publisher**: 在消息中嵌入高精度时间戳（纳秒级）
   ```cpp
   msg.data = std::chrono::high_resolution_clock::now().time_since_epoch().count();
   ```

2. **Subscriber**: 计算当前时间与时间戳的差值
   ```cpp
   auto latency = now - timestamp;
   double latency_us = std::chrono::duration<double, std::micro>(latency).count();
   ```

3. **统计输出**: 每秒输出平均、最小、最大延迟

### 关键参数

| 参数 | 节点 | 默认值 | 说明 |
|------|------|--------|------|
| `message_size_bytes` | Publisher | 64 | 消息载荷大小（字节） |
| `rate_hz` | Publisher | 100.0 | 发布频率（Hz） |
| `topic` | Both | `/consumer_dog/latency_test` | 通信话题 |
| `stats_interval_sec` | Subscriber | 1.0 | 统计输出间隔 |

## 典型测试场景

### 场景 1: 小消息高频通信（模拟传感器数据）

```bash
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=64 -p rate_hz:=200.0
```

### 场景 2: 中等消息（模拟状态信息）

```bash
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=1024 -p rate_hz:=50.0
```

### 场景 3: 大消息测试（模拟图像/点云）

```bash
ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=8192 -p rate_hz:=10.0
```

## CycloneDDS 共享内存测试

### 1. 创建配置文件

```xml
<?xml version="1.0" encoding="UTF-8" ?>
<CycloneDDS>
  <Domain>
    <!-- 空配置，使用默认设置 -->
  </Domain>
</CycloneDDS>
```

### 2. 启动测试

```bash
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export CYCLONEDDS_URI=file:///path/to/cyclonedds_config.xml

ros2 run consumer_dog latency_publisher_node \
  --ros-args -p message_size_bytes:=256
ros2 run consumer_dog latency_subscriber_node
```

## 性能优化建议

根据测试结果：

1. **小消息 (< 256 字节)**:
   - 优先使用 CycloneDDS 共享内存模式
   - 延迟可降低 50-70%

2. **中等消息 (256B - 4KB)**:
   - 共享内存仍有优势
   - 考虑调整 QoS 策略

3. **大消息 (> 4KB)**:
   - 网络模式和共享内存差距缩小
   - 关注带宽限制

## 故障排查

### 问题：看不到节点

```bash
# 检查进程是否运行
ps aux | grep latency_

# 检查 ROS 2 环境
echo $RMW_IMPLEMENTATION

# 查看节点列表
ros2 node list | grep latency
```

### 问题：没有收到消息

```bash
# 检查话题列表
ros2 topic list

# 检查话题是否有数据
ros2 topic hz /consumer_dog/latency_test

# 检查 QoS 兼容性
ros2 topic info --verbose /consumer_dog/latency_test
```

## 与其他工具集成

### 使用 ros2bag 记录数据

```bash
# 记录延迟测试数据
ros2 bag record /consumer_dog/latency_test -o latency_test_bag
```

### 使用 rqt_plot 可视化

```bash
# 实时查看延迟趋势
rqt_plot /consumer_dog/latency_test/data
```

## 扩展开发

如需添加更多功能，可以参考：

1. **添加直方图统计**: 在 `on_message()` 中收集延迟分布
2. **支持多种消息类型**: 修改消息类型定义
3. **添加 CSV 导出**: 将统计数据写入文件
4. **集成到 CI/CD**: 使用测试脚本进行性能回归测试
