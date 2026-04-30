#pragma once

/**
 * Concrete parser for $DEPTH frames.
 * Validates the XOR checksum and extracts depth, temperature
 * and timestamp into a ParsedFrame struct.
 */

#include "embedded_sensor_pkg/base_parser.hpp"

#include <cstdint>

namespace embedded_sensor_pkg
{

/**
 * @brief Data produced by a successful $DEPTH frame parse.
 *        
 */
struct ParsedFrame
{
  float timestamp{0.0f};
  float depth{0.0f};
  float temperature{0.0f};
};

/**
 * @brief Parses frames
 *  Validates prefix, XOR checksum, field count and numeric values.
 *  Returns std::nullopt on any failure ,caller logs and moves on.
 */
class DepthFrameParser : public BaseParser
{
public:
  ~DepthFrameParser() override = default;
  std::optional<ParsedFrame> parse(const std::string & line) const override;

private:
  /// XOR every byte between '$' and '*'. Returns 0x00 on format error.
  static uint8_t computeChecksum(const std::string & line);
};

}  // namespace embedded_sensor_pkg