/**
 * ROS2 node that reads from the serial sensor and publishes depth
 * and temperature data.
 *
 * Published topics:
 *   /sensor/depth           std_msgs/Float32
 *   /sensor/temperature     std_msgs/Float32
 *   /sensor/depth_filtered  std_msgs/Float32 
 *
 * Serial reading blocks so it runs on a dedicated thread,
 * keeping the ROS2 executor free.
 */

#include "embedded_sensor_pkg/base_parser.hpp"
#include "embedded_sensor_pkg/frame_parser.hpp"
#include "embedded_sensor_pkg/rolling_mean.hpp"
#include "embedded_sensor_pkg/abstract_serial_reader.hpp"
#include "embedded_sensor_pkg/serial_reader.hpp"

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>

#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace embedded_sensor_pkg
{

class SensorDriverNode : public rclcpp::Node
{
public:
  /**
   * @brief Constructs the node, creates publishers and starts the reader thread.
   * @param reader  Serial reader implementation.
   * @param parser  Frame parser implementation.
   * @param filter  Rolling mean filter.
   */
  SensorDriverNode(
    std::shared_ptr<AbstractSerialReader> reader,
    std::shared_ptr<BaseParser>           parser,
    std::shared_ptr<RollingMean>          filter)
  : Node("sensor_driver"),
    reader_(std::move(reader)),
    parser_(std::move(parser)),
    filter_(std::move(filter))
  {
    pub_depth_       = create_publisher<std_msgs::msg::Float32>("/sensor/depth", 10);
    pub_temperature_ = create_publisher<std_msgs::msg::Float32>("/sensor/temperature", 10);
    pub_filtered_    = create_publisher<std_msgs::msg::Float32>("/sensor/depth_filtered", 10);

    RCLCPP_INFO(get_logger(),
      "SensorDriverNode started. Publishing on:"
      " /sensor/depth, /sensor/temperature, /sensor/depth_filtered");

    reader_thread_ = std::thread(&SensorDriverNode::readerLoop, this);
  }

  /**
   * @brief Signals the reader thread to stop and waits for it to exit.
   */
  ~SensorDriverNode() override
  {
    running_ = false;
    reader_->close();
    if (reader_thread_.joinable()) {
      reader_thread_.join();
    }
  }

private:
  /**
   * @brief Reads lines from the serial port, parses them and publishes to topics.
   *        Runs on a dedicated thread — readline().
   */
  void readerLoop()
  {
    while (running_ && rclcpp::ok()) {
      std::string line;

      try {
        line = reader_->readline();
      } catch (const std::exception & e) {
        RCLCPP_WARN(get_logger(), "readline() exception: %s", e.what());
        continue;
      }

      if (line.empty()) { continue; }

      auto result = parser_->parse(line);
      if (!result.has_value()) {
        RCLCPP_WARN(get_logger(), "Dropped malformed frame: '%s'", line.c_str());
        continue;
      }

      const ParsedFrame & frame = result.value();
      filter_->add(frame.depth);

      const float filtered = filter_->mean();

      publish(pub_depth_,       frame.depth);
      publish(pub_temperature_, frame.temperature);
      publish(pub_filtered_,    filtered);

      RCLCPP_DEBUG(get_logger(),
        "depth=%.3f m  temp=%.2f C  filtered=%.3f m",
        frame.depth, frame.temperature, filtered);
    }
  }

  /**
   * @brief Publishes aall the required values.
   */
  static void publish(
    const rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr & pub,
    float value)
  {
    std_msgs::msg::Float32 msg;
    msg.data = value;
    pub->publish(msg);
  }

  std::shared_ptr<AbstractSerialReader> reader_;
  std::shared_ptr<BaseParser>           parser_;
  std::shared_ptr<RollingMean>          filter_;

  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr pub_depth_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr pub_temperature_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr pub_filtered_;

  std::thread       reader_thread_;
  std::atomic<bool> running_{true};
};

}  // namespace embedded_sensor_pkg

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  // Read port parameter defaults to /dev/ttyUSB0
  auto param_node = std::make_shared<rclcpp::Node>(
    "_sensor_driver_params",
    rclcpp::NodeOptions().enable_rosout(false));

  param_node->declare_parameter<std::string>("port", "/dev/ttyUSB0");
  std::string port = param_node->get_parameter("port").as_string();

  RCLCPP_INFO(rclcpp::get_logger("sensor_driver"), "Opening serial port: %s", port.c_str());

  auto reader = std::make_shared<embedded_sensor_pkg::SerialReader>(port);
  auto parser = std::make_shared<embedded_sensor_pkg::DepthFrameParser>();
  auto filter = std::make_shared<embedded_sensor_pkg::RollingMean>(1.0f, 10.0f);

  auto node = std::make_shared<embedded_sensor_pkg::SensorDriverNode>(
    reader, parser, filter);

  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}