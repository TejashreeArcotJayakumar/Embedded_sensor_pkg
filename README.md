# Embedded_Sensor_Pkg

A ROS2 C++ package that reads depth and temperature data from a serial sensor, validates each frame's XOR checksum, and publishes the values on three ROS2 topics.

---

## Package overview

The driver reads frames in the following format at 115200 baud:

```
$DEPTH,<t_sec>,<depth_m>,<temp_C>*<XOR>\r\n
```

The XOR checksum is computed over every byte between `$` and `*`. Frames that fail validation are dropped with a warning.

### Published topics

| Topic | Type | Description |
|-------|------|-------------|
| `/sensor/depth` | `std_msgs/Float32` | Raw depth in metres |
| `/sensor/temperature` | `std_msgs/Float32` | Raw temperature in °C |
| `/sensor/depth_filtered` | `std_msgs/Float32` | Rolling 1-second mean depth |

### Parameters

| Parameter | Default | Description |
|-----------|---------|-------------|
| `port` | `/dev/ttyUSB0` | Serial device path |

---

## Running the simulator

The provided `sensor_sim.py` simulates a hardware sensor by writing frames to a virtual serial port at 10 Hz. Start this before running the driver.

```bash
python3 src/embedded_sensor_pkg/sensor_sim.py
```

Output:
```
sensor_sim: writing to pseudo-tty /dev/pts/3
            point your ROS node's `port` parameter at: /dev/pts/3
```

Note the PTY path use it as the `port` argument when starting the driver.

---

## Building and running the package

There are two ways to build and run this package.

### 1)Native build (Ubuntu 22.04 + ROS2 Humble)

**Prerequisites**

- Ubuntu 22.04
- ROS2 Humble
- colcon build tool

```bash
sudo apt install python3-colcon-common-extensions
```

**Build**

```bash
mkdir -p ~/ros2_ws/src

cd ~/ros2_ws/src

git clone https://github.com/TejashreeArcotJayakumar/Embedded_sensor_pkg embedded_sensor_pkg

cd ~/ros2_ws

source /opt/ros/humble/setup.bash

colcon build --packages-select embedded_sensor_pkg

source install/setup.bash
```

**Run**

```bash
source /opt/ros/humble/setup.bash

source ~/ros2_ws/install/setup.bash

# With simulator
ros2 launch embedded_sensor_pkg sensor_launch.py port:=/dev/pts/3

# With real hardware (default)
ros2 launch embedded_sensor_pkg sensor_launch.py
```

**Verify the topics**

```bash
ros2 topic list
ros2 topic echo /sensor/depth
ros2 topic echo /sensor/temperature
ros2 topic echo /sensor/depth_filtered
ros2 topic hz /sensor/depth
```

---

### 2) Docker

**Prerequisites**

- Docker

**Build the image**

```bash
git clone https://github.com/TejashreeArcotJayakumar/Embedded_sensor_pkg embedded_sensor_pkg

cd embedded_sensor_pkg

docker build -t embedded_sensor_pkg .
```

**Run with a real serial device**

Pass the host serial device into the container using `--device`:

```bash
docker run --rm -it \
  --device=/dev/ttyUSB0 \
  -e PORT=/dev/ttyUSB0 \
  embedded_sensor_pkg
```

**Run with a different port**

```bash
docker run --rm -it \
  --device=/dev/ttyUSB1 \
  -e PORT=/dev/ttyUSB1 \
  embedded_sensor_pkg
```

**Testing with the simulator on Linux**

On a Linux host, the simulator PTY can be passed directly into the container:

```bash
# Terminal 1 — start simulator on host
python3 sensor_sim.py

# Terminal 2 — pass PTY into container
docker run --rm -it \
  --device=/dev/pts/3 \
  -e PORT=/dev/pts/3 \
  embedded_sensor_pkg
```

> **Note:** This does not work on macOS. Docker Desktop on Mac runs containers inside a Linux VM and cannot access PTY devices created on the Mac host. On macOS use the test image below instead.

---

## Design

The class-diagram and flow-diagram are in the design folder which explains the different components of the project.

The driver is split into four components:

- `serial_reader` — opens the serial port, reads lines, reconnects automatically on disconnect
- `frame_parser` — validates the XOR checksum and extracts depth, temperature and timestamp
- `rolling_mean` — maintains a sliding 1-second window of depth readings and computes the mean
- `sensor_driver` — the ROS2 node that wires the above components together and publishes to topics
