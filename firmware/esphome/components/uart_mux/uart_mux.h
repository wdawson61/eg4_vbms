#pragma once
#include <deque>
#include <vector>
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"

namespace esphome::uart_mux {

class UartMux;

// Virtual UART handed to a protocol component (pace_bms, eg4_modbus, ...).
class UartMuxChannel : public uart::UARTComponent {
 public:
  void write_array(const uint8_t *data, size_t len) override;
  bool peek_byte(uint8_t *data) override;
  bool read_array(uint8_t *data, size_t len) override;
  size_t available() override { return this->rx_.size(); }
  uart::UARTFlushResult flush() override { return uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS; }
#if defined(USE_ESP8266) || defined(USE_ESP32)
  void load_settings(bool dump_config) override {}
#endif

  void bind(UartMux *mux, uint8_t index) { this->mux_ = mux; this->index_ = index; }
  void mirror_settings(uart::UARTComponent *phys);
  void push_rx(uint8_t b) { this->rx_.push_back(b); }
  void clear_rx() { this->rx_.clear(); }
  uint8_t get_index() const { return this->index_; }

 protected:
  void check_logger_conflict() override {}
  UartMux *mux_{nullptr};
  uint8_t index_{0};
  std::deque<uint8_t> rx_;
};

class UartMux : public Component, public uart::UARTDevice {
 public:
  void add_channel(UartMuxChannel *ch);
  void set_response_timeout(uint32_t ms) { this->response_timeout_ = ms; }
  void set_frame_gap(uint32_t ms) { this->frame_gap_ = ms; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::BUS - 1.0f; }

  // Called by a channel's write_array().
  void request_write(uint8_t index, const uint8_t *data, size_t len);
  int get_owner() const { return this->owner_; }   // channel index that currently owns the bus, -1 if none

 protected:
  static constexpr int NO_OWNER = -1;
  void transmit_(uint8_t index, const uint8_t *data, size_t len);
  void release_();
  void start_pending_();
  void note_stray_(uint8_t b, uint32_t now);
  void report_stray_();

  std::vector<UartMuxChannel *> channels_;
  std::vector<std::deque<std::vector<uint8_t>>> pending_;
  int owner_{NO_OWNER};
  uint32_t tx_time_{0};
  uint32_t last_rx_{0};
  bool got_rx_{false};
  uint32_t response_timeout_{600};
  uint32_t frame_gap_{30};
  uint32_t stray_bytes_{0};
  std::vector<uint8_t> stray_buf_;
  uint32_t first_stray_{0};
  uint32_t last_stray_{0};
  int last_owner_{NO_OWNER};
  uint32_t release_time_{0};
  uint32_t timeouts_{0};
};

}  // namespace esphome::uart_mux
