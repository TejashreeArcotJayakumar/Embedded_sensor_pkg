#pragma once

/**
 * Handles all serial port communication with the sensor.
 * Opens the port, reads incoming bytes 
 * and automatically reconnects if the sensor disconnects.
 */

#include "embedded_sensor_pkg/abstract_serial_reader.hpp"

#include <termios.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

namespace embedded_sensor_pkg
{

class SerialReader : public AbstractSerialReader
{
public:
  /**
   * @brief Opens the serial port at 115200 baud and starts reconnect thread.
   * @param port         Device port path e.g. "/dev/ttyUSB0" or "/dev/pts/3".
   * @param retry_delay  Delay between reconnect attempts (default 2s).
   */
  explicit SerialReader(
    const std::string & port,
    std::chrono::seconds retry_delay = std::chrono::seconds(2));

  ~SerialReader() override;

  std::string readline() override;
  void        close()    override;
  bool        reconnect() override;

private:
  static constexpr speed_t kBaudRate = B115200;
  bool openPort();
  int  readByte();
  void reconnectLoop();

  std::string          port_;
  std::chrono::seconds retry_delay_;
  int                  fd_{-1};

  std::atomic<bool>       running_{true};
  std::atomic<bool>       port_open_{false};

  std::mutex              fd_mutex_;
  std::mutex              cv_mutex_;
  std::condition_variable cv_;

  std::thread             reconnect_thread_;
};

}  // namespace embedded_sensor_pkg