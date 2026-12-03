#include "uart_mux.h"
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include <cstdio>
#include <string>

namespace esphome::uart_mux {

static const char *const TAG = "uart_mux";
static const size_t MAX_PENDING_PER_CHANNEL = 8;

void UartMuxChannel::mirror_settings(uart::UARTComponent *phys) {
  // Mirror the physical bus settings so components that call check_uart_settings() are satisfied.
  this->set_baud_rate(phys->get_baud_rate());
  this->set_data_bits(phys->get_data_bits());
  this->set_stop_bits(phys->get_stop_bits());
  this->set_parity(phys->get_parity());
  this->set_rx_buffer_size(phys->get_rx_buffer_size());
}

void UartMuxChannel::write_array(const uint8_t *data, size_t len) {
  if (this->mux_ != nullptr)
    this->mux_->request_write(this->index_, data, len);
}

bool UartMuxChannel::peek_byte(uint8_t *data) {
  if (this->rx_.empty())
    return false;
  *data = this->rx_.front();
  return true;
}

bool UartMuxChannel::read_array(uint8_t *data, size_t len) {
  if (this->rx_.size() < len)
    return false;
  for (size_t i = 0; i < len; i++) {
    data[i] = this->rx_.front();
    this->rx_.pop_front();
  }
  return true;
}

void UartMux::add_channel(UartMuxChannel *ch) {
  ch->bind(this, static_cast<uint8_t>(this->channels_.size()));
  this->channels_.push_back(ch);
  this->pending_.emplace_back();
}

void UartMux::setup() {
  for (auto *ch : this->channels_)
    ch->mirror_settings(this->parent_);
  // Drop anything left in the hardware buffer from before boot.
  uint8_t b;
  while (this->available())
    this->read_byte(&b);
}

void UartMux::transmit_(uint8_t index, const uint8_t *data, size_t len) {
  // Discard stale bytes so they are not credited to the new owner.
  uint8_t b;
  while (this->available()) {
    this->read_byte(&b);
    this->note_stray_(b, millis());
  }
  this->report_stray_();
  this->channels_[index]->clear_rx();
  this->owner_ = index;
  this->got_rx_ = false;
  this->write_array(data, len);
  this->flush();
  this->tx_time_ = millis();
  ESP_LOGVV(TAG, "ch%u: sent %u bytes", index, (unsigned) len);
}

void UartMux::request_write(uint8_t index, const uint8_t *data, size_t len) {
  if (index >= this->channels_.size())
    return;
  // The owner may send follow-up frames straight away; anyone else waits for the bus.
  if (this->owner_ == NO_OWNER || this->owner_ == index) {
    this->transmit_(index, data, len);
    return;
  }
  auto &q = this->pending_[index];
  if (q.size() >= MAX_PENDING_PER_CHANNEL) {
    ESP_LOGW(TAG, "ch%u: pending queue full, dropping oldest request", index);
    q.pop_front();
  }
  q.emplace_back(data, data + len);
  ESP_LOGVV(TAG, "ch%u: queued %u bytes behind ch%d", index, (unsigned) len, this->owner_);
}

void UartMux::release_() {
  ESP_LOGVV(TAG, "ch%d: released bus", this->owner_);
  this->last_owner_ = this->owner_;
  this->release_time_ = millis();
  this->owner_ = NO_OWNER;
}

void UartMux::note_stray_(uint8_t b, uint32_t now) {
  this->stray_bytes_++;
  if (this->stray_buf_.empty())
    this->first_stray_ = now;
  if (this->stray_buf_.size() < 64)
    this->stray_buf_.push_back(b);
  this->last_stray_ = now;
}

void UartMux::report_stray_() {
  if (this->stray_buf_.empty())
    return;
  // Printable bytes as text (PACE replies are ASCII), everything else as hex.
  std::string txt;
  char hex[4];
  for (uint8_t b : this->stray_buf_) {
    if (b >= 0x20 && b < 0x7F) {
      txt += (char) b;
    } else {
      snprintf(hex, sizeof(hex), "%02X", b);
      txt += '<';
      txt += hex;
      txt += '>';
    }
  }
  ESP_LOGW(TAG, "discarded %u byte(s) arriving with no owner, %u ms after ch%d released the bus: %s",
           (unsigned) this->stray_buf_.size(), (unsigned) (this->first_stray_ - this->release_time_), this->last_owner_,
           txt.c_str());
  this->stray_buf_.clear();
}

void UartMux::start_pending_() {
  // Lowest index first: put the component with the tightest timeout on channel 0.
  for (size_t i = 0; i < this->pending_.size(); i++) {
    auto &q = this->pending_[i];
    if (!q.empty()) {
      std::vector<uint8_t> frame = std::move(q.front());
      q.pop_front();
      this->transmit_(static_cast<uint8_t>(i), frame.data(), frame.size());
      return;
    }
  }
}

void UartMux::loop() {
  const uint32_t now = millis();
  uint8_t b;
  while (this->available()) {
    this->read_byte(&b);
    if (this->owner_ == NO_OWNER) {
      this->note_stray_(b, now);
      continue;
    }
    this->channels_[this->owner_]->push_rx(b);
    this->got_rx_ = true;
    this->last_rx_ = now;
  }

  if (this->owner_ != NO_OWNER) {
    if (this->got_rx_ && now - this->last_rx_ >= this->frame_gap_) {
      this->release_();
    } else if (!this->got_rx_ && now - this->tx_time_ >= this->response_timeout_) {
      this->timeouts_++;
      ESP_LOGD(TAG, "ch%d: no reply within %u ms, releasing bus", this->owner_, (unsigned) this->response_timeout_);
      this->release_();
    }
  }

  if (!this->stray_buf_.empty() && now - this->last_stray_ >= this->frame_gap_)
    this->report_stray_();

  if (this->owner_ == NO_OWNER)
    this->start_pending_();
}

void UartMux::dump_config() {
  ESP_LOGCONFIG(TAG, "UART mux:");
  ESP_LOGCONFIG(TAG, "  Channels: %u", (unsigned) this->channels_.size());
  ESP_LOGCONFIG(TAG, "  Response timeout: %u ms", (unsigned) this->response_timeout_);
  ESP_LOGCONFIG(TAG, "  Frame gap: %u ms", (unsigned) this->frame_gap_);
}

}  // namespace esphome::uart_mux
