from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    name_space = LaunchConfiguration('name_space')
    configuration = LaunchConfiguration('configuration')

    config_file = PathJoinSubstitution([
        FindPackageShare('simple_cmd_vel_mux'),
        'config',
        configuration,
    ])

    return LaunchDescription([
        DeclareLaunchArgument('name_space', default_value=''),
        DeclareLaunchArgument('configuration', default_value='default.yaml'),
        Node(
            package='simple_cmd_vel_mux',
            executable='simple_cmd_vel_mux',
            name='simple_cmd_vel_mux',
            namespace=name_space,
            output='screen',
            parameters=[config_file],
        ),
    ])
