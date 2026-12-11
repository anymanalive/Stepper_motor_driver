#include "Manager.h"

Manager::Manager(TIM_HandleTypeDef* htim) : _htim(htim) {
	setup_motor();
	setup_leds();
	setup_button();
	set_attempt_time_limit(60000); // 1 минута
}

Manager::~Manager(void){
	_htim = nullptr;
}

void Manager::set_attempt_time_limit(uint32_t attempt_time_limit){
	_attempt_time_limit = attempt_time_limit;
}

void Manager::setup_motor(){
	PinoutInfo dir_pinout(GPIOE, MotorDriver_DIR_Pin);
	PinoutInfo en_pinout(GPIOE, MotorDriver_EN_Pin);
	PinoutInfo rst_pinout(GPIOE, MotorDriver_RST_Pin);

	motor.init(dir_pinout, en_pinout, rst_pinout, _htim, TIM_CHANNEL_1);

	motor.set_speed(100);
	motor.set_acc_dist(200);
	motor.set_brk_dist(200);
}

void Manager::setup_leds(){
	Green_led.init(PinoutInfo(GPIOB, LD1_Pin));
	Yellow_led.init(PinoutInfo(GPIOE, LD2_Pin));
	Red_led.init(PinoutInfo(GPIOB, LD3_Pin));

	Green_led.write_led(GPIO_PIN_SET);
}

// TODO
void Manager::setup_button(){


}

// todo требуются доработки
void Manager::run(uint32_t cmd_imp_count, uint8_t move_dir) { // Количество шагов и начальное направление
	// TODO
	_steps_goal = cmd_imp_count;
	_move_dir = move_dir;

	action_type current_action = motor.ask_action();
	switch (current_action) {
	case STOP:
		Green_led.write_led(GPIO_PIN_SET);
		Yellow_led.write_led(GPIO_PIN_RESET);
		break;
	case PAUSE:
		Green_led.write_led(GPIO_PIN_SET);
		Yellow_led.write_led(GPIO_PIN_SET);
		break;
	}


	if (TIM1->CR1 & TIM_CR1_CEN ) { // Мигаем зелёным при движении
		Green_led.blink_led(500);
	}
	if (current_action != STOP && ( HAL_GetTick() - _attempt_time_start > _attempt_time_limit)) { // Время исполнения попытки превысило порог
		  motor.motor_emergency_stop();

		  Green_led.write_led(GPIO_PIN_RESET);
		  Yellow_led.write_led(GPIO_PIN_RESET);
		  Red_led.write_led(GPIO_PIN_SET);
		  while (1) {                        // Программа ожидает перезапуск
			  HAL_Delay(10);
		  }
	}
	button.button_pushed = HAL_GPIO_ReadPin(GPIOC, B1_Pin);
	if (button.button_pushed != GPIO_PIN_SET) {
		  return;
	}
	button.button_time_finish = HAL_GetTick();
	if(button.button_time_finish - button.button_time_start > button.DEB_LIMIT) {
		  if (current_action == STOP){ 						 // Начало движения (начало попытки)
			  _attempt_time_start = HAL_GetTick();

			  motor.motor_run(_move_dir, _steps_goal);
			  _move_dir = !_move_dir;

			  Green_led.blink_led(500);

			  button.seckond_press = false;
			  button.button_time_start = button.button_time_finish;
			  return;
		  }else {
			  button.seckond_press = !button.seckond_press;
		  }
		  if (button.seckond_press) {							// Пауза
			  motor.motor_stop();
			  Yellow_led.write_led(GPIO_PIN_SET);
		  }else { 										// Продолжение движения
			  Yellow_led.write_led(GPIO_PIN_RESET);
			  Green_led.write_led(GPIO_PIN_SET);
			  motor.motor_run(!_move_dir, _steps_goal);
		  }
	}
	button.button_time_start = button.button_time_finish;
}

