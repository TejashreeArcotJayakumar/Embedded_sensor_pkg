#pragma once

/**
 * Sliding window mean filter for depth readings.
 * Capacity is window_seconds * rate_hz samples.
 * Once full the oldest sample is evicted on every add().
 */

#include <deque>
#include <cstddef>

namespace embedded_sensor_pkg
{

class RollingMean
{
public:
  /**
   * @brief Constructs the filter with a fixed window size.
   * @param window_seconds Length of the sliding window in seconds.
   * @param rate_hz        Expected sample rate in Hz.
   */
  explicit RollingMean(float window_seconds = 1.0f, float rate_hz = 10.0f);
  
  void add(float value);
  float mean() const;
  void reset();
  std::size_t sampleCount() const;
  std::size_t maxSamples() const;

private:
  std::size_t       max_samples_;
  std::deque<float> window_;
};

}  // namespace embedded_sensor_pkg