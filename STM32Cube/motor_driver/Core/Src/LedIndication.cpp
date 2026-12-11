/*
 *
 */

#include "LedIndication.h"

LedIndication::LedIndication(const LedPinoutInfo &led_pinout){
	init(led_pinout);
}

void LedIndication::init(const LedPinoutInfo &led_pinout) {
	_led_pinout = led_pinout;
}

void LedIndication::write_led(GPIO_PinState pin_state){
	HAL_GPIO_WritePin(_led_pinout._GPIOx, _led_pinout._GPIO_Pin, pin_state);
}

void LedIndication::toggle_led(){
	HAL_GPIO_TogglePin(_led_pinout._GPIOx, _led_pinout._GPIO_Pin);
}

void LedIndication::blink_led(uint32_t delay){
	if (delay < 0) delay = 0;	// Защита от отрицательных значений

	static uint32_t led_timer = 0;
	if (HAL_GetTick() - led_timer >= delay) { // Мигаем c периодом delay, мс
		led_timer = HAL_GetTick();
		toggle_led();
	 }
}
