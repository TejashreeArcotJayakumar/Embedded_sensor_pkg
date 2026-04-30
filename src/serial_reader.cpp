#include "embedded_sensor_pkg/serial_reader.hpp"

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace embedded_sensor_pkg
{

/**
 * @brief Opens the serial port and starts the reconnect thread.
 */
SerialReader::SerialReader(
  const std::string & port,
  std::chrono::seconds retry_delay)
: port_(port), retry_delay_(retry_delay)
{
  {
    std::lock_guard<std::mutex> lock(fd_mutex_);
    port_open_ = openPort();
  }

  if (!port_open_) {
    std::cerr << "[SerialReader] Initial open failed for "
              << port_ << ". Reconnect thread will retry.\n";
  }

  reconnect_thread_ = std::thread(&SerialReader::reconnectLoop, this);
}

/**
 * @brief Signals all threads to stop and waits for them to exit.
 */
SerialReader::~SerialReader()
{
  running_ = false;
  cv_.notify_all();

  if (reconnect_thread_.joinable()) {
    reconnect_thread_.join();
  }

  std::lock_guard<std::mutex> lock(fd_mutex_);
  close();
}

/**
 * @brief Waits for port to go down then attempts reconnect.
 *        Sleeps on condition variable wakes instantly on disconnect or shutdown.
 */
void SerialReader::reconnectLoop()
{
  while (running_) {
    {
      std::unique_lock<std::mutex> lock(cv_mutex_);
      cv_.wait(lock, [this] {
        return !port_open_ || !running_;
      });
    }

    if (!running_) { break; }

    std::cerr << "[SerialReader] Port " << port_
              << " lost. Reconnecting in "
              << retry_delay_.count() << "s...\n";

    {
      std::unique_lock<std::mutex> lock(cv_mutex_);
      cv_.wait_for(lock, retry_delay_, [this] {
        return !running_;
      });
    }

    if (!running_) { break; }

    {
      std::lock_guard<std::mutex> lock(fd_mutex_);
      if (openPort()) {
        port_open_ = true;
        std::cerr << "[SerialReader] Reconnected to " << port_ << ".\n";
      } else {
        cv_.notify_all();
      }
    }
  }

  std::cerr << "[SerialReader] Reconnect thread exiting cleanly.\n";
}

/**
 * @brief Reads bytes from the serial port and assembles complete lines.
 *        Blocks on condition variable when port is down.
 *        Returns empty string only on shutdown.
 */
std::string SerialReader::readline()
{
  std::string line;
  line.reserve(64);

  while (running_) {
    if (!port_open_) {
      std::unique_lock<std::mutex> lock(cv_mutex_);
      cv_.wait(lock, [this] {
        return port_open_ || !running_;
      });
      line.clear();
      continue;
    }

    int byte = readByte();

    if (byte == -2) {
      continue;
    }

    if (byte == -1) {
      std::cerr << "[SerialReader] Read error on " << port_
                << ": " << std::strerror(errno) << "\n";

      {
        std::lock_guard<std::mutex> lock(fd_mutex_);
        close();
        port_open_ = false;
      }

      cv_.notify_all();
      line.clear();
      continue;
    }

    char c = static_cast<char>(byte);
    if (c == '\r') { continue; }
    if (c == '\n') {
      if (!line.empty()) { return line; }
      continue;
    }
    line += c;
  }

  return "";
}

/**
 * @brief Closes the file descriptor.
 *        Caller must hold fd_mutex_ before calling.
 */
void SerialReader::close()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

/**
 * @brief Closes and reopens the port.
 * @return true if reconnection succeeded.
 */
bool SerialReader::reconnect()
{
  std::lock_guard<std::mutex> lock(fd_mutex_);
  close();
  bool ok = openPort();
  port_open_ = ok;
  if (!ok) { cv_.notify_all(); }
  return ok;
}

/**
 * @brief Opens and configures the serial port using termios.
 *        Sets raw mode, 115200 baud, 1 second read timeout.
 *        Caller must hold fd_mutex_ before calling.
 * @return true if port opened successfully.
 */
bool SerialReader::openPort()
{
  fd_ = ::open(port_.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
  if (fd_ < 0) { return false; }

  ::fcntl(fd_, F_SETFL, 0);

  struct termios tty {};
  if (::tcgetattr(fd_, &tty) != 0) {
    ::close(fd_); fd_ = -1; return false;
  }

  ::cfmakeraw(&tty);
  tty.c_cflag |= (CLOCAL | CREAD);

  ::cfsetispeed(&tty, kBaudRate);
  ::cfsetospeed(&tty, kBaudRate);

  tty.c_cc[VMIN]  = 0;
  tty.c_cc[VTIME] = 10;

  if (::tcsetattr(fd_, TCSANOW, &tty) != 0) {
    ::close(fd_); fd_ = -1; return false;
  }

  return true;
}

/**
 * @brief Reads a single byte from the file descriptor.
 * @return byte value, -2 on timeout, -1 on hard error.
 */
int SerialReader::readByte()
{
  std::lock_guard<std::mutex> lock(fd_mutex_);
  if (fd_ < 0) { return -1; }
  uint8_t byte = 0;
  ssize_t n = ::read(fd_, &byte, 1);
  if (n == 1) { return static_cast<int>(byte); }
  if (n == 0) { return -2; }
  return -1;
}

}  // namespace embedded_sensor_pkg