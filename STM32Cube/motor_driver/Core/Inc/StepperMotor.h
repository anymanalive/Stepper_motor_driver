/*
 * Для драйвера шагового двигателя Adafruit STSPIN220 и
 * управляющего микроконтроллера NUCLEO-H743ZI2 (использование режимов шагов
 * не предусмотренно)
 *
 */

#ifndef SRC_STEPPERMOTOR_H_
#define SRC_STEPPERMOTOR_H_

#include <stdbool.h>
#include "stm32h7xx_hal.h"

#include "PinoutInfo.h"
#include "LedIndication.h"

typedef enum { //TODO
	ACCELERATION_STEP,
	BASIC_STEP,
	BRAKING_STEP,
	STOP,
	PAUSE,
	_ERROR // TODO rename
} action_type;


class StepperMotor {
public:
	StepperMotor(const PinoutInfo &dir, const PinoutInfo &en, const PinoutInfo &rst,
				 TIM_HandleTypeDef *htim, TIM_TypeDef tim_number, uint32_t tim_channel);
	virtual ~StepperMotor(void);

	HAL_StatusTypeDef execute_command(comand_type comand); //TODO при неверной команде выдаёт HAL_ERROR

	void motor_start(void); //TODO delete
	void motor_stop(void); //TODO delete

	void set_speed(uint32_t speed);
	void set_acc_dist(uint32_t acceleration_dist);
	void set_brk_dist(uint32_t braking_dist);

	action_type ask_action();
private:
	const uint32_t MAX_PERIOD = 65535; // Согласно "Counter Period (AutoReload Register - 16 bits value ) must be between 0 and 65 535."
	const uint8_t DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки, мс

	const PinoutInfo _dir;
	PinoutInfo _en;
	PinoutInfo _rst;
	TIM_HandleTypeDef *_htim;
	TIM_TypeDef _tim_number;         // Типа TIM1 или др.
	uint32_t _tim_channel;

	volatile uint32_t _steps_goal = 0;
	volatile uint32_t _steps_count = 0; // Номер текущего шага
	bool _move_dir = false;
	uint32_t _speed = 0;
	uint32_t _base_period = MAX_PERIOD;
	// ускорение
	uint32_t _acc_dist = 0;
	uint32_t _acc_start = 0;
	uint32_t _acc_stop = 0;
	// торможение
	uint32_t _brk_dist = 0;
	uint32_t _brk_start = 0;
	uint32_t _brk_stop = 0;

	action_type _current_action = ACCELERATION_STEP;
//	comand_type _ex_comand = STOP;
private:
	void turnon_motor(void);
	void turnoff_motor(void);
	void power_up_motor(void);
	void power_downf_motor(void);

	void calc_base_period(void);
	uint32_t calc_acc_period(void);
	uint32_t calc_brk_period(void);

	void make_step(void);
	void move_stepper_motor(bool move_dir, uint32_t steps_goal);



};

#endif /* SRC_STEPPERMOTOR_H_ */
