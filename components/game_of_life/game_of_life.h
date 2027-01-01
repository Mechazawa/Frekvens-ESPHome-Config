#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "esphome/components/display/display.h"
#include "esphome/core/component.h"

namespace esphome {
namespace game_of_life {

enum class EdgeAction : uint8_t {
  WRAP = 0,
  ALWAYS_ON = 1,
  ALWAYS_OFF = 2,
};

struct RulePreset {
  const char *name;
  uint16_t survive_mask;
  uint16_t birth_mask;
};

class GameOfLife : public Component {
 public:
  void set_dimensions(uint16_t width, uint16_t height);

  void setup() override;
  void dump_config() override;

  uint16_t get_width() const { return this->width_; }
  uint16_t get_height() const { return this->height_; }

  void tick();
  /// Advances one generation if at least interval_ms have elapsed since the last step.
  bool step_if_due(uint32_t interval_ms);

  void clear();
  void randomize(uint8_t one_in = 5);

  bool get_cell(int x, int y) const;
  void set_cell(int x, int y, bool alive);

  void set_edge_action(EdgeAction action) { this->edge_action_ = action; }
  void set_edge_action_index(size_t index);

  void set_rule_index(size_t index);
  void set_rules(uint16_t survive_mask, uint16_t birth_mask);

  /// Loads a grid from either a binary ('0'/'1') string or a hex string (64 chars for 16x16).
  void load_from_string(const std::string &data);

  /// Draws the current board onto an ESPHome display.
  void draw(display::Display &it) const;

  /// Copies pixels from any display implementing get_pixel(int x, int y).
  template<typename T> void copy_from(const T *panel) {
    if (panel == nullptr) {
      return;
    }
    for (int y = 0; y < this->height_; y++) {
      for (int x = 0; x < this->width_; x++) {
        this->set_cell(x, y, panel->get_pixel(x, y));
      }
    }
  }

 protected:
  uint8_t count_neighbors_(int x, int y) const;

  uint16_t width_{16};
  uint16_t height_{16};
  std::vector<uint8_t> board_;

  EdgeAction edge_action_{EdgeAction::WRAP};
  uint16_t survive_mask_{0};
  uint16_t birth_mask_{0};
  size_t rule_index_{0};
  uint32_t last_tick_ms_{0};
};

}  // namespace game_of_life
}  // namespace esphome
