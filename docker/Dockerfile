FROM ros:humble-ros-base AS base

ARG COLCON_WORKSPACE_DIR=${COLCON_WORKSPACE_DIR}

SHELL ["/bin/bash", "-c"]

RUN apt update \
  && apt install -y \
  git \
  python3-colcon-common-extensions \
  && rm -rf /var/lib/apt/lists/*

COPY ../src ${COLCON_WORKSPACE_DIR}/src

WORKDIR ${COLCON_WORKSPACE_DIR}

RUN source /opt/ros/humble/setup.bash \
 && rosdep install -i --from-path src --rosdistro humble -y \
 && colcon build --symlink-install \
 && echo 'source ${COLCON_WORKSPACE_DIR}/install/setup.bash' >> /ros_entrypoint.sh

RUN sed -i '/exec "$@"/d' /ros_entrypoint.sh \
 && echo 'exec "$@"' >> /ros_entrypoint.sh

ENTRYPOINT [ "/ros_entrypoint.sh" ]
