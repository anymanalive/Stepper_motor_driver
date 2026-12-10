/*
 * Для драйвера шагового двигателя Adafruit STSPIN220 и
 * управляющего микроконтроллера NUCLEO-H743ZI2 (использование режимов шагов
 * не предусмотренно)
 *
 */


#include "StepperMotor.h"

StepperMotor::StepperMotor(PinoutInfo *step, PinoutInfo *dir,
						   PinoutInfo *en, PinoutInfo *rst,
						   TIM_HandleTypeDef *htim, uint32_t tim_channel) {
	_step = step;
	_dir = dir;
	_en = en;
	_rst = rst;
	_htim = htim;
	_tim_channel = tim_channel;
}

StepperMotor::~StepperMotor(void) {
	// TODO Auto-generated destructor stub
}

//StepperMotor::motor_start(void){
//
//}

void StepperMotor::motor_stop(void){  // Подаёт в pwm сигнал для трможения и остановки
	_brk_start = _steps_count;
	_brk_stop = _brk_start + _brk_dist;
}

void StepperMotor::turnon_motor(void){
	// Обнуляем dir - он же mode4. Step - он же mode3 обнулён, так как таймер ещё отключен
	HAL_GPIO_WritePin(_dir->_GPIOx, _dir->_GPIO_Pin, GPIO_PIN_RESET);
	HAL_Delay(5);

	power_up_motor();         			// Запитываем мотор, modes считались
	HAL_Delay(5);

	if (_move_dir == true) {
		HAL_GPIO_WritePin(_dir->_GPIOx, _dir->_GPIO_Pin, GPIO_PIN_SET);
	} else {
		HAL_GPIO_WritePin(_dir->_GPIOx, _dir->_GPIO_Pin, GPIO_PIN_RESET);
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
	HAL_GPIO_WritePin(_rst->_GPIOx, _rst->_GPIO_Pin, GPIO_PIN_SET); 	// Выводим из спящего режима
	HAL_Delay(1);
	HAL_GPIO_WritePin(_en->_GPIOx, _en->_GPIO_Pin, GPIO_PIN_SET);		// Разрешаем работу мотора
}

void StepperMotor::power_downf_motor(void){
	HAL_GPIO_WritePin(_en->_GPIOx, _en->_GPIO_Pin, GPIO_PIN_RESET);	// Запрещаем работу мотора
	HAL_GPIO_WritePin(_rst->_GPIOx, _rst->_GPIO_Pin, GPIO_PIN_RESET); // Вводим в спящий режим
}

	// Задание переменных //
void StepperMotor::set_acc_dist(uint32_t acc_dist){
	_acc_dist = acc_dist;
}

void StepperMotor::set_brk_dist(uint32_t brk_dist){
	_brk_dist = brk_dist;
}

void StepperMotor::set_attempt_time_limit(uint32_t attempt_time_limit){
	_attempt_time_limit = attempt_time_limit;
}


void StepperMotor::set_speed(uint32_t speed){
	_speed = speed;
	calc_base_period();
}
	// --------//

	// Расчёт периодов pwm //
uint32_t StepperMotor::calc_base_period(void){   // Подсчёт периода для основного участка пути
	if (_speed == 0) {
		return MAX_PERIOD;
		}
	return (uint32_t)((float)MAX_PERIOD / ((float)_speed));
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



void StepperMotor::move_stepper_motor(bool move_dir, uint32_t steps_goal){
	if (steps_goal == 0 ||  (_acc_dist + _brk_dist > steps_goal)) return;
	_steps_goal = steps_goal;

	_acc_start = _steps_count;
	_acc_stop = _acc_start + _acc_dist;

	_brk_start = _steps_goal - _brk_dist;
	_brk_stop = _steps_goal;

	_current_step_type = ACCELERATION_STEP;    	// Готовимся к движению "ускорение"

	turnon_motor();

//TODO

}












