#include "frekvens_panel.h"

#include <cstring>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace frekvens_panel {

static const char *const TAG = "frekvens_panel";

void FrekvensPanel::setup() {
  this->latch_pin_->setup();
  this->latch_pin_->digital_write(false);
  this->clock_pin_->setup();
  this->clock_pin_->digital_write(false);
  this->data_pin_->setup();
  this->data_pin_->digital_write(false);

  this->init_internal_(this->get_buffer_length_());
  this->clear();
}

void FrekvensPanel::dump_config() {
  LOG_DISPLAY("", "Frekvens Panel", this);
  ESP_LOGCONFIG(TAG, "  Panels: %u (%dx%d)", this->num_panels_, this->get_width_internal(),
                this->get_height_internal());
  LOG_PIN("  Latch Pin: ", this->latch_pin_);
  LOG_PIN("  Clock Pin: ", this->clock_pin_);
  LOG_PIN("  Data Pin: ", this->data_pin_);
  LOG_UPDATE_INTERVAL(this);
}

void FrekvensPanel::update() {
  this->do_update_();
  this->display_();
}

size_t FrekvensPanel::pixel_bit_index_(int x, int y) {
  // Each 16x16 IKEA Frekvens panel shifts out 256 bits:
  // bits 0..127 cover the left 8x16 half, bits 128..255 cover the right 8x16 half.
  const size_t panel = static_cast<size_t>(y / 16);
  const size_t local_y = static_cast<size_t>(y % 16);
  const size_t half_offset = (x >= 8) ? 128u : 0u;
  return panel * 256u + half_offset + (local_y << 3) + static_cast<size_t>(x & 0x07);
}

void HOT FrekvensPanel::draw_absolute_pixel_internal(int x, int y, Color color) {
  if (x < 0 || y < 0 || x >= this->get_width_internal() || y >= this->get_height_internal()) {
    return;
  }

  const size_t bit_index = pixel_bit_index_(x, y);
  const size_t byte_index = bit_index >> 3;
  const uint8_t mask = static_cast<uint8_t>(1u << (bit_index & 0x07));

  if (color.is_on()) {
    this->buffer_[byte_index] |= mask;
  } else {
    this->buffer_[byte_index] &= ~mask;
  }
}

bool FrekvensPanel::get_pixel(int x, int y) const {
  if (this->buffer_ == nullptr) {
    return false;
  }

  const int width = 16;
  const int height = 16 * this->num_panels_;

  switch (this->rotation_) {
    case display::DISPLAY_ROTATION_0_DEGREES:
      break;
    case display::DISPLAY_ROTATION_90_DEGREES:
      std::swap(x, y);
      x = width - x - 1;
      break;
    case display::DISPLAY_ROTATION_180_DEGREES:
      x = width - x - 1;
      y = height - y - 1;
      break;
    case display::DISPLAY_ROTATION_270_DEGREES:
      std::swap(x, y);
      y = height - y - 1;
      break;
  }

  if (x < 0 || y < 0 || x >= width || y >= height) {
    return false;
  }

  const size_t bit_index = pixel_bit_index_(x, y);
  return (this->buffer_[bit_index >> 3] & (1u << (bit_index & 0x07))) != 0;
}

void FrekvensPanel::fill(Color color) {
  if (this->get_clipping().is_set()) {
    Display::fill(color);
    return;
  }
  std::memset(this->buffer_, color.is_on() ? 0xFF : 0x00, this->get_buffer_length_());
}

void HOT FrekvensPanel::display_() {
  const size_t len = this->get_buffer_length_();
  for (size_t i = 0; i < len; i++) {
    uint8_t byte = this->buffer_[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      this->data_pin_->digital_write((byte & 0x01) != 0);
      byte >>= 1;
      this->clock_pin_->digital_write(true);
      delayMicroseconds(1);
      this->clock_pin_->digital_write(false);
    }
  }
  this->latch_pin_->digital_write(true);
  delayMicroseconds(1);
  this->latch_pin_->digital_write(false);
}

}  // namespace frekvens_panel
}  // namespace esphome
