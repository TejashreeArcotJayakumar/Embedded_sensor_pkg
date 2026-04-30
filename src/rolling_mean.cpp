/**
 * Implements RollingMean.
 * Uses std::deque for push and eviction.
 * std::round used when computing capacity to avoid silent truncation.
 */

#include "embedded_sensor_pkg/rolling_mean.hpp"

#include <cmath>
#include <numeric>
#include <stdexcept>

namespace embedded_sensor_pkg
{

/**
 * @brief Validates inputs and computes window capacity from seconds and Hz.
 */
RollingMean::RollingMean(float window_seconds, float rate_hz)
{
  if (window_seconds <= 0.0f) {
    throw std::invalid_argument("window_seconds must be positive.");
  }
  if (rate_hz <= 0.0f) {
    throw std::invalid_argument("rate_hz must be positive.");
  }

  max_samples_ = static_cast<std::size_t>(std::round(window_seconds * rate_hz));
  if (max_samples_ == 0) {
    max_samples_ = 1;
  }
}

// Adds a sample. Evicts the oldest if the window is full.
void RollingMean::add(float value)
{
  if (window_.size() == max_samples_) {
    window_.pop_front();
  }
  window_.push_back(value);
}

// Returns the mean of all samples. Returns 0.0f when empty.
float RollingMean::mean() const
{
  if (window_.empty()) {
    return 0.0f;
  }
  float sum = std::accumulate(window_.begin(), window_.end(), 0.0f);
  return sum / static_cast<float>(window_.size());
}

// Clears all samples when the after sensor reconnect.
void RollingMean::reset()
{
  window_.clear();
}

// Number of samples currently in the window.
std::size_t RollingMean::sampleCount() const
{
  return window_.size();
}

// Maximum window capacity.
std::size_t RollingMean::maxSamples() const
{
  return max_samples_;
}

}  // namespace embedded_sensor_pkg