#pragma once

#include "esphome/components/display/display_buffer.h"
#include "esphome/core/component.h"
#include "esphome/core/gpio.h"

namespace esphome {
namespace frekvens_panel {

class FrekvensPanel : public display::DisplayBuffer {
 public:
  void set_latch_pin(GPIOPin *pin) { this->latch_pin_ = pin; }
  void set_clock_pin(GPIOPin *pin) { this->clock_pin_ = pin; }
  void set_data_pin(GPIOPin *pin) { this->data_pin_ = pin; }
  void set_num_panels(uint8_t num_panels) { this->num_panels_ = num_panels; }

  float get_setup_priority() const override { return setup_priority::PROCESSOR; }

  void setup() override;
  void dump_config() override;
  void update() override;
  void fill(Color color) override;

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_BINARY; }

  /// Read back a pixel from the framebuffer using logical (rotated) coordinates.
  bool get_pixel(int x, int y) const;

 protected:
  void draw_absolute_pixel_internal(int x, int y, Color color) override;
  void HOT display_();

  int get_width_internal() override { return 16; }
  int get_height_internal() override { return 16 * this->num_panels_; }
  size_t get_buffer_length_() const { return static_cast<size_t>(32) * this->num_panels_; }

  static size_t pixel_bit_index_(int x, int y);

  GPIOPin *latch_pin_{nullptr};
  GPIOPin *clock_pin_{nullptr};
  GPIOPin *data_pin_{nullptr};
  uint8_t num_panels_{1};
};

}  // namespace frekvens_panel
}  // namespace esphome
