#include "uart_handler.h"
#include "esphome/core/log.h"
#include <string>
#include <cctype>
#include <cstdlib>

namespace esphome {
namespace uart_handler {

static const char *const TAG = "uart_handler";

void UARTHandler::setup() {
  ESP_LOGI(TAG, "setup(): UARTHandler starting");
  this->set_interval("uart_handler_hb", 5000, [this]() { ESP_LOGD(TAG, "heartbeat: alive"); });
}

void UARTHandler::dump_config() {
  ESP_LOGCONFIG(TAG, "UARTHandler:");
  ESP_LOGCONFIG(TAG, "  UART parent: %p", (void*) this->parent_);
}

void UARTHandler::publish_(const std::string &code, int raw) {
  // protocol: raw = float * 100
  const float value = raw / 100.0f;

  if (code == "TT1" && tt1_) {
    auto call = tt1_->make_call();
    call.set_target_temperature(value);
    call.perform();
    ESP_LOGI(TAG, "Updated Zone1 climate target to %.3f °C", value);
    return;
  }
  if (code == "TT2" && tt2_) {
    auto call = tt2_->make_call();
    call.set_target_temperature(value);
    call.perform();
    ESP_LOGI(TAG, "Updated Zone2 climate target to %.3f °C", value);
    return;
  }

  if (code == "AF"  && af_sw_)    { af_sw_->publish_state(raw > 0); return; }


  if (code == "T1"  && t1_)       { t1_->publish_state(value);  return; }
  if (code == "T2"  && t2_)       { t2_->publish_state(value);  return; }
  if (code == "H1"  && h1_)       { h1_->publish_state(value);  return; }
  if (code == "H2"  && h2_)       { h2_->publish_state(value);  return; }
  if (code == "WT1" && wt1_)      { wt1_->publish_state(value); return; }
  if (code == "WT2" && wt2_)      { wt2_->publish_state(value); return; }

  ESP_LOGW(TAG, "Unknown or unwired code: '%s' (raw=%d, value=%.3f)", code.c_str(), raw, value);
}

void UARTHandler::loop() {
  static std::string buffer;

  while (available()) {
    char c = read();
    ESP_LOGD(TAG, "RX char: '%c' (0x%02X)", (c >= 32 && c <= 126) ? c : '.', static_cast<unsigned char>(c));

    if (buffer.empty()) {
      if (c == '<') buffer = "<";
      continue;
    }

    buffer.push_back(c);

    if (c == '>') {
      ESP_LOGI(TAG, "RX full: %s", buffer.c_str());

      // Parse: <CODE, 17800> — optional spaces after comma
      if (buffer.size() >= 4) {
        std::string payload = buffer.substr(1, buffer.size() - 2);
        size_t comma = payload.find(',');
        if ((comma == 2 || comma == 3) && comma + 1 < payload.size()) {
          std::string code = payload.substr(0, comma);

          size_t pos = comma + 1;
          while (pos < payload.size() && std::isspace(static_cast<unsigned char>(payload[pos])))
            pos++;

          const char *num = payload.c_str() + pos;
          char *endp = nullptr;
          long lraw = std::strtol(num, &endp, 10);
          if (endp != num) {
            int raw = static_cast<int>(lraw);
            ESP_LOGI(TAG, "Parsed code='%s', raw=%d", code.c_str(), raw);
            this->publish_(code, raw);
          } else {
            ESP_LOGW(TAG, "Invalid numeric part: %s", num);
          }
        } else {
          ESP_LOGW(TAG, "Invalid payload (comma/code): %s", payload.c_str());
        }
      } else {
        ESP_LOGW(TAG, "Short message: %s", buffer.c_str());
      }

      buffer.clear();
    } else if (buffer.size() > 96) {
      ESP_LOGW(TAG, "RX buffer overflow; clearing (so far: %s)", buffer.c_str());
      buffer.clear();
    }
  }
}

}  // namespace uart_handler
}  // namespace esphome