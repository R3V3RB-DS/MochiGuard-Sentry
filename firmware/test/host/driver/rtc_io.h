#pragma once
enum { GPIO_NUM_0, ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON };
inline void rtc_gpio_pullup_en(int) {} inline void rtc_gpio_pulldown_dis(int) {} inline void esp_sleep_pd_config(int, int) {} inline void esp_sleep_enable_ext0_wakeup(int, int) {}
inline void esp_deep_sleep_start() { puts("ASLEEP"); exit(4); }
