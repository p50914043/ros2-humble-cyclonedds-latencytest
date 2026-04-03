from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    topic = LaunchConfiguration("topic", default="/consumer_dog/chatter")
    rate_hz = LaunchConfiguration("rate_hz", default="10.0")

    return LaunchDescription([
        DeclareLaunchArgument("topic", default_value="/consumer_dog/chatter"),
        DeclareLaunchArgument("rate_hz", default_value="10.0"),
        Node(
            package="consumer_dog",
            executable="publisher_node",
            name="publisher_node",
            output="screen",
            parameters=[{"topic": topic, "rate_hz": rate_hz}],
        ),
        Node(
            package="consumer_dog",
            executable="subscriber_node",
            name="subscriber_node",
            output="screen",
            parameters=[{"topic": topic, "stats_interval_sec": 1.0}],
        ),
    ])

