/*
 * Для драйвера шагового двигателя Adafruit STSPIN220 и
 * управляющего микроконтроллера NUCLEO-H743ZI2 (использование режимов шагов
 * не предусмотренно)
 *
 */


#include "StepperMotor.h"

// Инициализируем статический указатель
StepperMotor* StepperMotor::_instance = nullptr;

StepperMotor::StepperMotor(const StepperPinoutInfo &dir, const StepperPinoutInfo &en, const StepperPinoutInfo &rst,
						   TIM_HandleTypeDef *htim, uint32_t tim_channel) {
	init(dir,en, rst, htim, tim_channel);
}

StepperMotor::~StepperMotor(void) {
	if (_instance == this){
	_instance = nullptr;
	_htim = nullptr;
	}
}

void StepperMotor::init(const StepperPinoutInfo &dir, const StepperPinoutInfo &en, const StepperPinoutInfo &rst,
			  TIM_HandleTypeDef* htim, uint32_t tim_channel) {
	_dir = dir;
	_en = en;
	_rst = rst;
	_htim = htim;
	_tim_channel = tim_channel;
	_instance = this;	// Запоминаем текущий объект мотора
}

//StepperMotor::motor_start(void){
//
//}

	// Запуск/остановка, вкл/откл питания мотора //
void StepperMotor::motor_stop(void){  // Подаёт в pwm сигнал для торможения и остановки
	_brk_start = _steps_count;
	_brk_stop = _brk_start + _brk_dist;
}

void StepperMotor::turnon_motor(void){
	// Обнуляем dir - он же mode4. Step - он же mode3 обнулён, так как таймер ещё отключен
	HAL_GPIO_WritePin(_dir._GPIOx, _dir._GPIO_Pin, GPIO_PIN_RESET);
	HAL_Delay(5);

	power_up_motor();         			// Запитываем мотор, modes считались
	HAL_Delay(5);

	if (_move_dir == true) {
		HAL_GPIO_WritePin(_dir._GPIOx, _dir._GPIO_Pin, GPIO_PIN_SET);
	} else {
		HAL_GPIO_WritePin(_dir._GPIOx, _dir._GPIO_Pin, GPIO_PIN_RESET);
	}

	HAL_TIM_PWM_Start(_htim, _tim_channel); 	// Даём разрешение на работу таймера
	HAL_TIM_Base_Start_IT(_htim);				// Даём разрешение на прерывания
}

void StepperMotor::turnoff_motor(void){
	HAL_TIM_Base_Stop_IT(_htim);    			// Запрещаем прерывания
	HAL_TIM_PWM_Stop(_htim, _tim_channel);

	power_downf_motor();         				// Отключаем питание мотора
}

void StepperMotor::power_up_motor(void){
	HAL_GPIO_WritePin(_rst._GPIOx, _rst._GPIO_Pin, GPIO_PIN_SET); 	// Выводим из спящего режима
//	HAL_Delay(1); // todo delete
	HAL_GPIO_WritePin(_en._GPIOx, _en._GPIO_Pin, GPIO_PIN_SET);		// Разрешаем работу мотора
}

void StepperMotor::power_downf_motor(void){
	HAL_GPIO_WritePin(_en._GPIOx, _en._GPIO_Pin, GPIO_PIN_RESET);	// Запрещаем работу мотора
	HAL_GPIO_WritePin(_rst._GPIOx, _rst._GPIO_Pin, GPIO_PIN_RESET); // Вводим в спящий режим
}
	// --------//

	// Задание переменных //
void StepperMotor::set_acc_dist(uint32_t acc_dist){
	_acc_dist = acc_dist;
}

void StepperMotor::set_brk_dist(uint32_t brk_dist){
	_brk_dist = brk_dist;
}

void StepperMotor::set_speed(uint32_t speed){
	_speed = speed;
	calc_base_period();
}
	// --------//

	// Расчёт периодов pwm // TODO изменить на частоту
void StepperMotor::calc_base_period(void){   // Подсчёт периода для основного участка пути
	if (_speed == 0) {
		_base_period = MAX_PERIOD;
		return;
		}
	_base_period = (uint32_t)((float)MAX_PERIOD / ((float)_speed));
}

uint32_t StepperMotor::calc_acc_period(void){ // В данном случае зависимость линейная
	if (_acc_stop <= _acc_start) {
			return _base_period;
		}
	float dP = ((float)(MAX_PERIOD - _base_period))/((float)(_acc_stop - _acc_start));
	return MAX_PERIOD - (int32_t)((float)((_steps_count - _acc_start) * dP));
}

uint32_t StepperMotor::calc_brk_period(void){   // В данном случае зависимость линейная
	if (_brk_stop <= _brk_start) {
		return _base_period;
	}
	float dP = ((float)(MAX_PERIOD - _base_period))/((float)(_brk_stop - _brk_start));
	return MAX_PERIOD - (int32_t)((float)(_brk_stop - _steps_count) * dP);
}
	// --------//


action_type StepperMotor::ask_action(){
	return _current_action;
}

// motor_start
void StepperMotor::move_stepper_motor(bool move_dir, uint32_t steps_goal){
	if (steps_goal == 0 ||  (_acc_dist + _brk_dist > steps_goal)) return;
	_move_dir = move_dir;
	_steps_goal = steps_goal;

	_acc_start = _steps_count;
	_acc_stop = _acc_start + _acc_dist;

	_brk_start = _steps_goal - _brk_dist;
	_brk_stop = _steps_goal;

	_current_action = ACCELERATION_STEP;    	// Готовимся к движению "ускорение"

	turnon_motor();
}

void StepperMotor::make_step(void) {
	if (_steps_count >= _steps_goal){		// Если достигли цели
			_steps_count = 0;
			_steps_goal = 0;
			_current_action = STOP;
			turnoff_motor();
			set_led(GREEN_LED, GPIO_PIN_SET);
			set_led(YELLOW_LED, GPIO_PIN_RESET);
			return;
	}

	uint32_t timer_period;
	switch (_current_action) {
	case BASIC_STEP :
		if (_steps_count  >= _brk_start) _current_action = BRAKING_STEP;
		break;
	case ACCELERATION_STEP:
		if (_steps_count  >= _acc_stop) _current_action = BASIC_STEP;
		else if (_steps_count  >= _brk_start) _current_action = BRAKING_STEP;
		timer_period = calc_acc_period(); // Период для ускорения
		break;
	case BRAKING_STEP:
		if (_steps_count >= _brk_stop) {
			turnoff_motor();
			_current_action = PAUSE;
			set_led(GREEN_LED, GPIO_PIN_SET);
			set_led(YELLOW_LED, GPIO_PIN_SET);
		}
		timer_period = calc_brk_period(); // Период для торможения
		break;
	}
	__HAL_TIM_SET_AUTORELOAD(_htim, timer_period);  // Устанавливаем период таймера
	__HAL_TIM_SET_COMPARE(_htim, _tim_channel, timer_period / 2); // Всегда держим меандр 50%
	_steps_count++;

}


extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	 // Проверяем, что объект создан и прерывание пришло именно от нашего таймера
	    if (StepperMotor::_instance != nullptr
	    	&& htim == StepperMotor::_instance->_htim) {
	    	StepperMotor::_instance->make_step();
	    }
}


//todo delete
//HAL_StatusTypeDef  StepperMotor::execute_command(comand_type comand){
//	if (comand == _ex_comand) return HAL_ERROR;
//
//	switch (comand){
//	case START_OR_CONTINUE:
//		if (_ex_comand == PAUSE) move_stepper_motor(_dir, _steps_goal);
//		else move_stepper_motor();
//		break;
//	case STOP:
//
//		break;
//	case PAUSE:
//		stop_stepper_motor();
//		break;
//
//	case _ERROR:
//		turnoff_motor();
//		while (1) {
//			HAL_Delay(10);                     // Программа ожидает перезапуск
//		}
//		break;
//	}
//	return HAL_OK; // Введена неверная команда

}










