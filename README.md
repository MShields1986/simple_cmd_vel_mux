# simple_cmd_vel_mux

A simple ROS node that multiplexes multiple `geometry_msgs/Twist` topics onto a single `cmd_vel` output, picking the active source by priority with per-source timeouts.

## Configuration

Subscribers and the publisher are configured from a [YAML](src/simple_vel_mux/config/default.yaml) file:

```yaml
subscribers:
  # Subscribers are ordered by a unique index starting at zero that sets their priority
  # It is important that the name is "_int" where int is the priority index
  # ...and that the only two fields are "topic" and "time_out"
  _0:
    topic: /joy_controller/cmd_vel
    time_out: 3
  _1:
    topic: /navigation/cmd_vel
    time_out: 3
  _2:
    topic: /other/cmd_vel
    time_out: 3

publisher:
  topic: /cmd_vel
  rate: 30
  stop_publishing_on_timeout: true
```

- `time_out` is in seconds. After this much silence, the source is marked inactive.

- `rate` is the output publish rate in Hz.

- Priority numbers do not have to be dense (e.g. `_0`, `_5`, `_10` is fine).

- `stop_publishing_on_timeout` (optional, default `false`): when `true`, the mux publishes a single zero `Twist` on the transition from active to inactive and then stops publishing until a source becomes active again. When `false`, zero `Twist`s are published continuously at `rate` while no source is active.

## Use

### Quick Start with Docker

```bash
cd docker
docker compose build
docker compose up
```

Environment variables (`CATKIN_WORKSPACE_DIR`, `ROS_MASTER_URI`, `ROS_HOSTNAME`, `ROS_IP`) are read from `docker/.env`.
Via the supplied launch file:

### Inside Local Workspace
Alternatively clone the repo into your local workspace, build and...

```bash
roslaunch simple_cmd_vel_mux init.launch
```

...optionally override the namespace or config file:

```bash
roslaunch simple_cmd_vel_mux init.launch name_space:=my_mux configuration:=my.yaml
```
