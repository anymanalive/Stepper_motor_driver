#include "Manager.h"

Manager::~Manager(void){
	_htim = nullptr;
}

// Обязательные настройки //
void Manager::setup_motor(const PinoutInfo &dir_pinout, const PinoutInfo &en_pinout, const PinoutInfo &rst_pinout,
						  float freq, uint32_t acc_dist, uint32_t brk_dist,
						  TIM_HandleTypeDef* htim, uint32_t tim_channel){
	_htim = htim;
	motor.init(dir_pinout, en_pinout, rst_pinout, _htim, tim_channel);

	motor.set_freq(freq);
	motor.set_acc_dist(acc_dist);
	motor.set_brk_dist(brk_dist);
}

void Manager::setup_leds(const PinoutInfo &green_led, const PinoutInfo &yellow_led, const PinoutInfo &red_led){
	Green_led.init(green_led);
	Yellow_led.init(yellow_led);
	Red_led.init(red_led);

	Green_led.write_led(GPIO_PIN_SET);
}

void Manager::setup_button(const PinoutInfo &btn){
	button.init(btn);
	button.write_even_clicks(true);			// Так как после первого клика должно быть false, значит до него - true
}

void Manager::set_attempt_time_limit(uint32_t attempt_time_limit){
	_attempt_time_limit = attempt_time_limit;
}

void Manager::set_dir_steps(bool move_dir, uint32_t steps_goal){ // Начальное направление и количество шагов
	_steps_goal = steps_goal;
	_move_dir = move_dir;
}
//-------------//

// Повторные (для перенастройки) //
void Manager::set_freq(float freq) {
	motor.set_freq(freq);
}
void Manager::set_acc_dist(uint32_t acc_dist) {
	motor.set_acc_dist(acc_dist);
}
void Manager::set_brk_dist(uint32_t brk_dist) {
	motor.set_brk_dist(brk_dist);
}
//-------------//

// Дополнительные возможности //
void Manager::motion_start(void){
	_attempt_time_start = HAL_GetTick();

	motor.motor_run(_move_dir, _steps_goal);
	_move_dir = !_move_dir;

	Green_led.blink_led(500);

	button.write_even_clicks(false);
	HAL_Delay(5);	//todo надо ли?
}

void Manager::motion_pause(void){
	motor.motor_stop();

	Yellow_led.write_led(GPIO_PIN_SET);
}

void Manager::motion_resume(void){
	motor.motor_run(!_move_dir, _steps_goal);

	Yellow_led.write_led(GPIO_PIN_RESET);
	Green_led.write_led(GPIO_PIN_SET);
}

void Manager::motion_emergency_stop(void){
	motor.motor_emergency_stop();

	Green_led.write_led(GPIO_PIN_RESET);
	Yellow_led.write_led(GPIO_PIN_RESET);
	Red_led.write_led(GPIO_PIN_SET);
	while (1) {                        // Программа ожидает перезапуск
		HAL_Delay(10);
	}
}
//-------------//

// Запуск задания по управлению шаговым двигателем//
void Manager::run(void) {
	action_type current_action = motor.ask_action();
	switch (current_action) {					// Немного индикации
	case STOP:
		Green_led.write_led(GPIO_PIN_SET);
		Yellow_led.write_led(GPIO_PIN_RESET);
		break;
	case PAUSE:
		Green_led.write_led(GPIO_PIN_SET);
		Yellow_led.write_led(GPIO_PIN_SET);
		break;
	case _ERROR:								// Такого состояния не может возникнуть здесь, так что просто пропустим его
		break;
	default:
		Green_led.blink_led(500);				// Мигаем зелёным при движении
		break;
	}

	if (current_action != STOP &&
		( HAL_GetTick() - _attempt_time_start > _attempt_time_limit)) { // Время исполнения попытки превысило порог
		motion_emergency_stop();
	}
	if (not button.is_pressed()) return;
	if (current_action == STOP) motion_start(); 			// Начало движения (начало попытки)

	if (button.is_even_clicks()) motion_pause();			// Пауза
	else motion_resume();									// Продолжение движения
}

