# Build the ROS2 package
FROM ros:humble-ros-base AS builder

# Install colcon to build the ROS2 package
RUN apt-get update && apt-get install -y --no-install-recommends \
    python3-colcon-common-extensions \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_ws

# Copy the package source into the workspace
COPY . src/embedded_sensor_pkg/

# Source ROS2 and build the package in Release mode
RUN . /opt/ros/humble/setup.sh && \
    colcon build \
      --packages-select embedded_sensor_pkg \
      --cmake-args -DCMAKE_BUILD_TYPE=Release

# Lean runtime image
FROM ros:humble-ros-base

# tini ensures signals like Ctrl+C are forwarded correctly to ROS2
RUN apt-get update && apt-get install -y --no-install-recommends \
    tini \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_ws

# Copy only the install artifacts from the build stage
COPY --from=builder /ros2_ws/install ./install

# Source ROS2 and workspace on shell startup
RUN echo "source /opt/ros/humble/setup.bash" >> /etc/bash.bashrc && \
    echo "source /ros2_ws/install/setup.bash" >> /etc/bash.bashrc

# Serial port to open override with: docker run -e PORT=/dev/pts/3
ENV PORT=/dev/ttyUSB0

ENTRYPOINT ["/usr/bin/tini", "--"]

# Run the sensor driver node
CMD ["/bin/bash", "-c", \
     "source /opt/ros/humble/setup.bash && \
      source /ros2_ws/install/setup.bash && \
      ros2 launch embedded_sensor_pkg sensor_launch.py port:=${PORT}"]
