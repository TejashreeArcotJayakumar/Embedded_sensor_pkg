#pragma once

/**
 * This class handles frame parsing.
 */

#include <optional>
#include <string>

namespace embedded_sensor_pkg
{

struct ParsedFrame;

class BaseParser
{
public:
  virtual ~BaseParser() = default;

  /**
   * @brief Parses one raw ASCII line from the sensor.
   * @param line Raw line with CR/LF stripped.
   * @return ParsedFrame on success, std::nullopt on any error.
   */
  virtual std::optional<ParsedFrame> parse(const std::string & line) const = 0;
};

}  // namespace embedded_sensor_pkg