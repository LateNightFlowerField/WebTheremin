

#include <Arduino.h>
#include "driver/pcnt.h"

const gpio_num_t   INPUT_PIN  = GPIO_NUM_4;
const pcnt_unit_t  UNIT       = PCNT_UNIT_0;
const int16_t      COUNT_LIMIT = 20000;     // counter wraps here;
const uint32_t     GATE_MS    = 100;        // measurement window

volatile int32_t overflowCount = 0;

static void IRAM_ATTR onOverflow(void *arg) {
  overflowCount++;
}

void setupCounter() {
  pcnt_config_t cfg = {};
  cfg.pulse_gpio_num = INPUT_PIN;
  cfg.ctrl_gpio_num  = PCNT_PIN_NOT_USED;
  cfg.channel        = PCNT_CHANNEL_0;
  cfg.unit           = UNIT;
  cfg.pos_mode       = PCNT_COUNT_INC;   // count rising edges
  cfg.neg_mode       = PCNT_COUNT_DIS;   // ignore falling edges5a
  cfg.lctrl_mode     = PCNT_MODE_KEEP;
  cfg.hctrl_mode     = PCNT_MODE_KEEP;
  cfg.counter_h_lim  = COUNT_LIMIT;
  cfg.counter_l_lim  = 0;
  pcnt_unit_config(&cfg);

  pcnt_set_filter_value(UNIT, 100);    // ignore glitches of certain size
  pcnt_filter_enable(UNIT);

  pcnt_event_enable(UNIT, PCNT_EVT_H_LIM);
  pcnt_isr_service_install(0);
  pcnt_isr_handler_add(UNIT, onOverflow, nullptr);

  pcnt_counter_pause(UNIT);
  pcnt_counter_clear(UNIT);
}

void setup() {
  Serial.begin(115200);
  setupCounter();
}

void loop() {
  overflowCount = 0;
  pcnt_counter_clear(UNIT);

  uint32_t t0 = micros();
  pcnt_counter_resume(UNIT);
  delay(GATE_MS);
  pcnt_counter_pause(UNIT);
  uint32_t elapsed = micros() - t0;

  int16_t count = 0;
  pcnt_get_counter_value(UNIT, &count);

  uint64_t pulses = (uint64_t)overflowCount * COUNT_LIMIT + count;
  uint32_t freqHz = (uint32_t)(pulses * 1000000ULL / elapsed);

  Serial.println(freqHz);
}
