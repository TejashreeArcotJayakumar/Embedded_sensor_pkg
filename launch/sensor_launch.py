"""
Responsibility:
    Launch the sensor_driver node with a configurable serial port argument.

Usage:
    # Real hardware — uses default /dev/ttyUSB0
    ros2 launch embedded_sensor_pkg sensor_launch.py

    # Simulator PTY — override port
    ros2 launch embedded_sensor_pkg sensor_launch.py port:=/dev/pts/3

    # Real hardware
    ros2 launch embedded_sensor_pkg sensor_launch.py port:=/dev/ttyUSB0
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description() -> LaunchDescription:
    # Declare configurable port argument
    # Default /dev/ttyUSB0
    port_arg = DeclareLaunchArgument(
        name="port",
        default_value="/dev/ttyUSB0",
        description="Serial device path for the sensor_driver node.",
    )

    # sensor_driver node
    driver_node = Node(
        package="embedded_sensor_pkg",
        executable="sensor_driver",
        name="sensor_driver",
        output="screen",
        parameters=[{"port": LaunchConfiguration("port")}],
    )

    return LaunchDescription([port_arg, driver_node])
