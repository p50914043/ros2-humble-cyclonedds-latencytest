#!/bin/bash

# 通信延迟测试脚本
# 自动测试不同消息大小下的延迟性能

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
WORKSPACE_DIR="$(dirname "$(dirname "$(dirname "$SCRIPT_DIR")")")"

echo "=========================================="
echo "ROS 2 通信延迟测试"
echo "=========================================="
echo ""

# Source ROS 2 environment
source /opt/ros/humble/setup.bash
source $WORKSPACE_DIR/install/setup.bash

# 设置 RMW 实现（可选）
if [ -n "$RMW_IMPLEMENTATION" ]; then
    echo "使用 RMW: $RMW_IMPLEMENTATION"
else
    export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp #rmw_fastrtps_cpp
    export CYCLONEDDS_URI="${WORKSPACE_DIR}/cyclonedds_config.xml"
    echo "使用默认 RMW: rmw_cyclonedds_cpp"
fi
echo ""

# 消息大小配置（字节）
MESSAGE_SIZES=(16777216)
RATE_HZ=100.0
TEST_DURATION_SEC=3

# 清理函数
cleanup() {
    echo ""
    echo "清理进程..."
    pkill -f latency_publisher_node 2>/dev/null || true
    pkill -f latency_subscriber_node 2>/dev/null || true
    sleep 1
}

trap cleanup EXIT

# 结果文件
RESULTS_FILE="$WORKSPACE_DIR/latency_test_results_$(date +%Y%m%d_%H%M%S).txt"
echo "测试结果将保存到：$RESULTS_FILE"
echo ""

# 测试循环
for SIZE in "${MESSAGE_SIZES[@]}"; do
    echo "----------------------------------------"
    echo "测试消息大小：${SIZE} 字节"
    echo "----------------------------------------"
    
    # 启动 subscriber (后台运行)
    ros2 run consumer_dog latency_subscriber_node \
        --ros-args -p stats_interval_sec:=1.0 > /tmp/subscriber_$$.log 2>&1 &
    SUBSCRIBER_PID=$!
    
    # 等待 subscriber 启动
    sleep 2
    
    # 启动 publisher (后台运行)
    ros2 run consumer_dog latency_publisher_node \
        --ros-args -p message_size_bytes:=$SIZE -p rate_hz:=$RATE_HZ > /tmp/publisher_$$.log 2>&1 &
    PUBLISHER_PID=$!
    
    # 等待数据稳定
    sleep 2
    
    # 收集统计数据
    echo "收集 ${TEST_DURATION_SEC} 秒统计数据..."
    sleep $TEST_DURATION_SEC
    
    # 显示 subscriber 日志
    echo "Subscriber 输出:"
    cat /tmp/subscriber_$$.log | grep "Latency Stats" | tail -3
    
    # 停止节点
    kill $PUBLISHER_PID 2>/dev/null || true
    kill $SUBSCRIBER_PID 2>/dev/null || true
    wait $PUBLISHER_PID 2>/dev/null || true
    wait $SUBSCRIBER_PID 2>/dev/null || true
    
    # 等待进程完全退出
    sleep 1
    
    # 清理临时日志
    # rm -f /tmp/subscriber_$$.log /tmp/publisher_$$.log
    
    echo ""
done

echo "=========================================="
echo "所有测试完成！"
echo "=========================================="
echo ""
echo "提示：查看完整日志以获取详细的延迟统计信息"
