/**
 * Implements DepthFrameParser.
 * Parses $DEPTH frames, validates the XOR checksum and
 * extracts numeric fields as float to match std_msgs/Float32.
 */

#include "embedded_sensor_pkg/frame_parser.hpp"

#include <sstream>
#include <stdexcept>
#include <vector>

namespace embedded_sensor_pkg
{

/**
 * @brief XORs every byte between '$' and '*' to produce the checksum.
 */
uint8_t DepthFrameParser::computeChecksum(const std::string & line)
{
  auto dollar = line.find('$');
  auto star   = line.find('*');

  if (dollar == std::string::npos ||
      star   == std::string::npos ||
      star   <= dollar)
  {
    return 0x00;
  }

  uint8_t checksum = 0;
  for (std::size_t i = dollar + 1; i < star; ++i) {
    checksum ^= static_cast<uint8_t>(line[i]);
  }
  return checksum;
}

/**
 * @brief Validates checksum and extracts depth, temperature and timestamp.
 */
std::optional<ParsedFrame> DepthFrameParser::parse(const std::string & line) const
{
  const std::string prefix = "$DEPTH,";
  if (line.rfind(prefix, 0) != 0) {
    return std::nullopt;
  }

  auto star_pos = line.find('*');
  if (star_pos == std::string::npos) {
    return std::nullopt;
  }

  if (line.size() < star_pos + 3) {
    return std::nullopt;
  }

  const std::string hex_str = line.substr(star_pos + 1, 2);
  uint8_t expected = 0;
  try {
    expected = static_cast<uint8_t>(std::stoul(hex_str, nullptr, 16));
  } catch (...) {
    return std::nullopt;
  }

  if (computeChecksum(line) != expected) {
    return std::nullopt;
  }

  std::string payload = line.substr(prefix.size(), star_pos - prefix.size());

  std::vector<std::string> fields;
  std::stringstream ss(payload);
  std::string token;
  while (std::getline(ss, token, ',')) {
    fields.push_back(token);
  }

  if (fields.size() != 3) {
    return std::nullopt;
  }

  ParsedFrame frame;
  try {
    frame.timestamp   = std::stof(fields[0]);
    frame.depth       = std::stof(fields[1]);
    frame.temperature = std::stof(fields[2]);
  } catch (...) {
    return std::nullopt;
  }

  return frame;
}

}  // namespace embedded_sensor_pkg