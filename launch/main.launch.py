import launch
import os

from launch_ros.actions import ComposableNodeContainer, LoadComposableNodes
from launch_ros.descriptions import ComposableNode
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import (
        LaunchConfiguration,
        IfElseSubstitution,
        PythonExpression,
        PathJoinSubstitution,
        EnvironmentVariable,
        )

import sys

from ament_index_python.packages import get_package_share_directory

def generate_launch_description():

    ld = launch.LaunchDescription()

    pkg_name = "ros2_intra_process_comm"

    this_pkg_path = get_package_share_directory(pkg_name)

    # #{ standalone

    standalone = LaunchConfiguration('standalone')

    declare_standalone = DeclareLaunchArgument(
        'standalone',
        default_value='false',
        description='Whether to start a as a standalone or load into an existing container.'
    )

    ld.add_action(declare_standalone)

    # #} end of standalone

    # #{ log_level

    ld.add_action(DeclareLaunchArgument(name='log_level', default_value='info'))

    # #} end of log_level

    # #{ custom_config

    custom_config = LaunchConfiguration('custom_config')

    # this adds the args to the list of args available for this launch files
    # these args can be listed at runtime using -s flag
    # default_value is required to if the arg is supposed to be optional at launch time
    ld.add_action(DeclareLaunchArgument(
        'custom_config',
        default_value="",
        description="Path to the custom configuration file. The path can be absolute, starting with '/' or relative to the current working directory",
        ))

    # behaviour:
    #     custom_config == "" => custom_config: ""
    #     custom_config == "/<path>" => custom_config: "/<path>"
    #     custom_config == "<path>" => custom_config: "$(pwd)/<path>"
    custom_config = IfElseSubstitution(
            condition=PythonExpression(['"', custom_config, '" != "" and ', 'not "', custom_config, '".startswith("/")']),
            if_value=PathJoinSubstitution([EnvironmentVariable('PWD'), custom_config]),
            else_value=custom_config
            )

    # #} end of custom_config

    # #{ publisher

    publisher = ComposableNode(

        package=pkg_name,
        plugin='ros2_intra_process_comm::Publisher',
        namespace="",
        name="publisher",

        parameters=[
            {"config": this_pkg_path + "/config/default.yaml"},
            {"custom_config": custom_config},
        ],

        extra_arguments=[
            {'use_intra_process_comms': True}
        ],
    )

    # #} end of publisher

    # #{ subscriber

    subscriber = ComposableNode(

        package=pkg_name,
        plugin='ros2_intra_process_comm::Subscriber',
        namespace="",
        name="subscriber",

        parameters=[
            {"config": this_pkg_path + "/config/default.yaml"},
            {"custom_config": custom_config},
        ],

        extra_arguments=[
            {'use_intra_process_comms': True}
        ],
    )

    # #} end of subscriber

    # #{ load nodes into containers

    ld.add_action(LoadComposableNodes(
        target_container="container1",
        composable_node_descriptions=[subscriber, publisher],
        condition=UnlessCondition(standalone)
    ))

    ld.add_action(LoadComposableNodes(
        target_container="container1",
        composable_node_descriptions=[publisher],
        condition=IfCondition(standalone)
    ))

    ld.add_action(LoadComposableNodes(
        target_container="container2",
        composable_node_descriptions=[subscriber],
        condition=IfCondition(standalone)
    ))

    # #} end of load nodes into containers

    # #{ containers

    container1 = ComposableNodeContainer(
        namespace="",
        name='container1',
        package='rclcpp_components',
        executable='component_container_mt',
        output="screen",
        parameters=[
            {'thread_num': os.cpu_count()},
        ],
    )

    container2 = ComposableNodeContainer(
        namespace="",
        name='container2',
        package='rclcpp_components',
        executable='component_container_mt',
        output="screen",
        parameters=[
            {'thread_num': os.cpu_count()},
        ],
        condition=IfCondition(standalone)
    )

    ld.add_action(container1)
    ld.add_action(container2)

    # #} end of containers

    return ld
