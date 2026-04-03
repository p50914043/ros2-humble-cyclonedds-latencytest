## consumer_dog (ROS 2 C++ 示例)

包含两个功能节点：

1. `publisher_node`：定时向 `topic` 发布 `std_msgs/String`
2. `subscriber_node`：订阅 `topic` 并统计接收数量
3. `comms_multithread_node`：在**同一进程**里同时创建发布端与订阅端，并用 `rclcpp::executors::MultiThreadedExecutor` 进行调度（体现多线程 executor）

## 编译

> 需要你系统已安装 ROS 2（含 `rclcpp`、`std_msgs`）并配置好对应环境。

在工作区根目录执行：

```bash
cd /home/node/00-workspace/01-consumerDog
source /opt/ros/<你的ros2发行版>/setup.bash
colcon build --packages-select consumer_dog
source install/setup.bash
```

## 运行

### A. 分别启动发送端与订阅端（两个进程）

```bash
ros2 launch consumer_dog separate.launch.py topic:=/consumer_dog/chatter rate_hz:=10.0
```

### B. 多线程 executor 示例（同一进程里同时运行发布端与订阅端）

```bash
ros2 launch consumer_dog multithread_combined.launch.py topic:=/consumer_dog/chatter rate_hz:=10.0
```

## 可用参数

`publisher_node` / `comms_multithread_node`：
- `topic`（默认：`/consumer_dog/chatter`）
- `rate_hz`（默认：`10.0`）
- `publisher_log_every_n`（默认：`10`，发布日志打印频率）

`subscriber_node` / `comms_multithread_node`：
- `topic`（默认：`/consumer_dog/chatter`）
- `stats_interval_sec`（默认：`1.0`，统计输出周期）
- `subscriber_log_every_n`（默认：`10`，接收日志打印频率）
- `simulated_work_ms`（默认：`0`，用于模拟回调耗时，便于观察多线程调度）

