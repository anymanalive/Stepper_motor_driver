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

	motor.set_speed(500);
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
	GPIO_PinState button_pushed;

	bool seckond_press = false;

	uint32_t button_time_start = 0;
	uint32_t button_time_finish = 0;

	Green_led.write_led(GPIO_PIN_SET);
}


void Manager::run(uint32_t cmd_imp_count, uint8_t move_dir) { // Количество шагов и начальное направление
	// TODO
	_steps_goal = cmd_imp_count;
	_move_dir = move_dir;

	if (TIM1->CR1 & TIM_CR1_CEN ) { // Мигаем зелёным при движении
		Green_led.blink_led(500);
	}
	if (_steps_goal != 0 && ( HAL_GetTick() - _attempt_time_start > _attempt_time_limit)) { // Время исполнения попытки превысило порог
		  motor.turnoff_motor();

		  Green_led.write_led(GPIO_PIN_RESET);
		  Yellow_led.write_led(GPIO_PIN_RESET);
		  Red_led.write_led(GPIO_PIN_SET);
		  while (1) {                        // Программа ожидает перезапуск
			  HAL_Delay(10);
		  }
	}
	button_pushed = HAL_GPIO_ReadPin(GPIOC, B1_Pin);
	if (button_pushed != GPIO_PIN_SET) {
		  return;
	}
	button_time_finish = HAL_GetTick();
	if(button_time_finish - button_time_start > DEB_LIMIT) {
		  if (_steps_goal == 0){ 						 // Начало движения (начало попытки)
			  _attempt_time_start = HAL_GetTick();
			  motor.move_stepper_motor(_move_dir, cmd_imp_count);
			  _move_dir = !_move_dir;
			  seckond_press = false;
			  button_time_start = button_time_finish;
			  return;
		  }else {
			  seckond_press = !seckond_press;
		  }
		  if (seckond_press) {							// Пауза
			  motor.motor_stop();
			  Yellow_led.write_led(GPIO_PIN_SET);
		  }else { 										// Продолжение движения
			  Yellow_led.write_led(GPIO_PIN_RESET);
			  Green_led.write_led(GPIO_PIN_SET);
			  motor.move_stepper_motor(!_move_dir, cmd_imp_count);
		  }
	}
	button_time_start = button_time_finish;
}

