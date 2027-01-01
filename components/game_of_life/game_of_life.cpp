#include "game_of_life.h"

#include <algorithm>
#include <cctype>

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace game_of_life {

static const char *const TAG = "game_of_life";

namespace {

constexpr uint16_t bits(std::initializer_list<uint8_t> counts) {
  uint16_t mask = 0;
  for (uint8_t c : counts) {
    mask |= static_cast<uint16_t>(1u << c);
  }
  return mask;
}

// Standard Life-like cellular automaton B/S rulesets (indices match YAML select options).
constexpr RulePreset RULE_PRESETS[] = {
    {"Game of Life", bits({2, 3}), bits({3})},
    {"2x2", bits({1, 2, 5}), bits({3, 6})},
    {"34 Life", bits({3, 4}), bits({3, 4})},
    {"Amoeba", bits({1, 3, 5, 8}), bits({3, 5, 7})},
    {"Assimilation", bits({4, 5, 6, 7}), bits({3, 4, 5})},
    {"Coagulations", bits({2, 3, 5, 6, 7, 8}), bits({3, 7, 8})},
    {"Coral", bits({4, 5, 6, 7, 8}), bits({3})},
    {"Day & Night", bits({3, 4, 6, 7, 8}), bits({3, 6, 7, 8})},
    {"Diamoeba", bits({5, 6, 7, 8}), bits({3, 5, 6, 7, 8})},
    {"Flakes", bits({0, 1, 2, 3, 4, 5, 6, 7, 8}), bits({3})},
    {"Gnarl", bits({1}), bits({1})},
    {"HighLife", bits({2, 3}), bits({3, 6})},
    {"InverseLife", bits({3, 4, 6, 7, 8}), bits({0, 1, 2, 3, 4, 7, 8})},
    {"Long Life", bits({5}), bits({3, 4, 5})},
    {"Maze", bits({1, 2, 3, 4, 5}), bits({3})},
    {"Maze (mice)", bits({1, 2, 3, 4, 5}), bits({3, 7})},
    {"Mazectric", bits({1, 2, 3, 4}), bits({3})},
    {"Move", bits({2, 4, 5}), bits({3, 6, 8})},
    {"Pseudo Life", bits({2, 3, 8}), bits({3, 5, 7})},
    {"Replicator", bits({1, 3, 5, 7}), bits({1, 3, 5, 7})},
    {"Seeds", bits({}), bits({2})},
    {"Serviettes", bits({}), bits({2, 3, 4})},
    {"Stains", bits({2, 3, 5, 6, 7, 8}), bits({3, 6, 7, 8})},
    {"Walled Cities", bits({2, 3, 4, 5}), bits({4, 5, 6, 7, 8})},
};

constexpr size_t RULE_PRESET_COUNT = sizeof(RULE_PRESETS) / sizeof(RULE_PRESETS[0]);

int hex_nibble(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F')
    return 10 + (c - 'A');
  return -1;
}

}  // namespace

void GameOfLife::set_dimensions(uint16_t width, uint16_t height) {
  this->width_ = width;
  this->height_ = height;
}

void GameOfLife::setup() {
  this->board_.assign(static_cast<size_t>(this->width_) * this->height_, 0);
  this->set_rule_index(0);
  this->randomize();
  this->last_tick_ms_ = millis();
}

void GameOfLife::dump_config() {
  ESP_LOGCONFIG(TAG, "Game of Life:");
  ESP_LOGCONFIG(TAG, "  Dimensions: %ux%u", this->width_, this->height_);
}

void GameOfLife::clear() { std::fill(this->board_.begin(), this->board_.end(), 0); }

void GameOfLife::randomize(uint8_t one_in) {
  if (one_in == 0) {
    one_in = 1;
  }
  for (uint8_t &cell : this->board_) {
    cell = (random_uint32() % one_in == 0) ? 1 : 0;
  }
}

bool GameOfLife::get_cell(int x, int y) const {
  if (this->board_.empty()) {
    return false;
  }

  if (this->edge_action_ == EdgeAction::WRAP) {
    x = ((x % this->width_) + this->width_) % this->width_;
    y = ((y % this->height_) + this->height_) % this->height_;
  } else if (x < 0 || y < 0 || x >= this->width_ || y >= this->height_) {
    return this->edge_action_ == EdgeAction::ALWAYS_ON;
  }

  return (this->board_[static_cast<size_t>(y) * this->width_ + x] & 1u) != 0;
}

void GameOfLife::set_cell(int x, int y, bool alive) {
  if (x < 0 || y < 0 || x >= this->width_ || y >= this->height_ || this->board_.empty()) {
    return;
  }
  this->board_[static_cast<size_t>(y) * this->width_ + x] = alive ? 1 : 0;
}

uint8_t GameOfLife::count_neighbors_(int x, int y) const {
  uint8_t count = 0;
  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      if ((dx != 0 || dy != 0) && this->get_cell(x + dx, y + dy)) {
        count++;
      }
    }
  }
  return count;
}

void GameOfLife::tick() {
  if (this->board_.empty()) {
    return;
  }

  for (int y = 0; y < this->height_; y++) {
    for (int x = 0; x < this->width_; x++) {
      const uint8_t neighbors = this->count_neighbors_(x, y);
      const size_t idx = static_cast<size_t>(y) * this->width_ + x;
      const bool alive = (this->board_[idx] & 1u) != 0;

      const bool next_alive = alive ? ((this->survive_mask_ >> neighbors) & 1u) != 0
                                    : ((this->birth_mask_ >> neighbors) & 1u) != 0;
      if (next_alive) {
        this->board_[idx] |= 2u;
      }
    }
  }

  for (uint8_t &cell : this->board_) {
    cell >>= 1;
  }
}

bool GameOfLife::step_if_due(uint32_t interval_ms) {
  const uint32_t now = millis();
  if (now - this->last_tick_ms_ >= interval_ms) {
    this->last_tick_ms_ = now;
    this->tick();
    return true;
  }
  return false;
}

void GameOfLife::set_edge_action_index(size_t index) {
  switch (index) {
    case 0:
      this->edge_action_ = EdgeAction::WRAP;
      break;
    case 1:
      this->edge_action_ = EdgeAction::ALWAYS_ON;
      break;
    case 2:
      this->edge_action_ = EdgeAction::ALWAYS_OFF;
      break;
    default:
      ESP_LOGW(TAG, "Unknown edge action index %zu", index);
      break;
  }
}

void GameOfLife::set_rule_index(size_t index) {
  if (index >= RULE_PRESET_COUNT) {
    ESP_LOGW(TAG, "Unknown simulation mode index %zu", index);
    return;
  }
  this->rule_index_ = index;
  this->survive_mask_ = RULE_PRESETS[index].survive_mask;
  this->birth_mask_ = RULE_PRESETS[index].birth_mask;
  ESP_LOGD(TAG, "Set simulation mode to %s", RULE_PRESETS[index].name);
}

void GameOfLife::set_rules(uint16_t survive_mask, uint16_t birth_mask) {
  this->survive_mask_ = survive_mask;
  this->birth_mask_ = birth_mask;
}

void GameOfLife::load_from_string(const std::string &data) {
  this->clear();
  const size_t total_cells = static_cast<size_t>(this->width_) * this->height_;

  // Strip whitespace so multi-line ASCII art or formatted hex works cleanly.
  std::string cleaned;
  cleaned.reserve(data.size());
  for (char c : data) {
    if (!std::isspace(static_cast<unsigned char>(c))) {
      cleaned.push_back(c);
    }
  }

  // If the cleaned input is exact hex length (e.g., 64 hex chars = 256 bits) and valid hex, decode as hex.
  const size_t hex_len = (total_cells + 3) / 4;
  if (cleaned.size() == hex_len) {
    bool all_hex = true;
    for (char c : cleaned) {
      if (hex_nibble(c) < 0) {
        all_hex = false;
        break;
      }
    }
    if (all_hex) {
      for (size_t i = 0; i < cleaned.size(); i++) {
        const int nibble = hex_nibble(cleaned[i]);
        for (int b = 0; b < 4; b++) {
          const size_t cell_idx = i * 4 + b;
          if (cell_idx < total_cells) {
            this->board_[cell_idx] = ((nibble >> (3 - b)) & 1) ? 1 : 0;
          }
        }
      }
      return;
    }
  }

  // Otherwise interpret each character as one pixel ('1', '#', 'X', 'x' = alive).
  const size_t count = std::min(cleaned.size(), total_cells);
  for (size_t i = 0; i < count; i++) {
    const char c = cleaned[i];
    this->board_[i] = (c == '1' || c == '#' || c == 'X' || c == 'x') ? 1 : 0;
  }
}

void GameOfLife::draw(display::Display &it) const {
  for (int y = 0; y < this->height_; y++) {
    for (int x = 0; x < this->width_; x++) {
      it.draw_pixel_at(x, y, this->get_cell(x, y) ? display::COLOR_ON : display::COLOR_OFF);
    }
  }
}

}  // namespace game_of_life
}  // namespace esphome
