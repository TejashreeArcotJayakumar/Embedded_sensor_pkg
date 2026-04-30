#pragma once

/**
 * Abstract interface for serial port reading.
 * Concrete implementations handle all port errors and reconnection
 * the caller only sees complete lines.
 */

#include <string>

namespace embedded_sensor_pkg
{

class AbstractSerialReader
{
public:
  virtual ~AbstractSerialReader() = default;

  /**
   * @brief Blocks until a complete line is available.
   * @return Line with CR/LF stripped. Empty string on shutdown.
   */
  virtual std::string readline() = 0;

  /**
   * @brief Closes the serial port gracefully.
   */
  virtual void close() = 0;

  /**
   * @brief Attempts to reopen the port after a disconnect.
   * @return true if successfully reopened.
   */
  virtual bool reconnect() = 0;
};

}  // namespace embedded_sensor_pkg