#pragma once
#include "esphome.h"

namespace esphome {
namespace uart_handler {

class UARTHandler : public Component, public uart::UARTDevice {
 public:
  UARTHandler() = default;

  // DI from Python
  void set_tt1(climate::Climate *c)             { tt1_ = c; }
  void set_tt2(climate::Climate *c)             { tt2_ = c; }
  void set_af_switch(switch_::Switch *sw)     { af_sw_ = sw; }

  void set_t1(sensor::Sensor *s)  { t1_ = s; }
  void set_t2(sensor::Sensor *s)  { t2_ = s; }
  void set_h1(sensor::Sensor *s)  { h1_ = s; }
  void set_h2(sensor::Sensor *s)  { h2_ = s; }
  void set_wt1(sensor::Sensor *s) { wt1_ = s; }
  void set_wt2(sensor::Sensor *s) { wt2_ = s; }

  void setup() override;
  void dump_config() override;
  void loop() override;

 private:
  void publish_(const std::string &code, int raw);

  climate::Climate *tt1_{nullptr};
  climate::Climate *tt2_{nullptr};
  switch_::Switch *af_sw_{nullptr};   // << switch, not binary_sensor


  sensor::Sensor *t1_{nullptr};
  sensor::Sensor *t2_{nullptr};
  sensor::Sensor *h1_{nullptr};
  sensor::Sensor *h2_{nullptr};
  sensor::Sensor *wt1_{nullptr};
  sensor::Sensor *wt2_{nullptr};
};

}  // namespace uart_handler
}  // namespace esphome
