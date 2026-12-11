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


typedef enum {
	ACCELERATION_STEP,
	BASIC_STEP,
	BRAKING_STEP,
	STOP,
	PAUSE,
	_ERROR
} action_type;

extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim);

class StepperMotor;
class StepperPinoutInfo: public PinoutInfo {
	friend class StepperMotor;
public:
	using PinoutInfo::PinoutInfo;
private:
	// Эта строчка разрешит писать _dir = dir; внутри init()
	StepperPinoutInfo(const PinoutInfo& base) : PinoutInfo(base) {}
	StepperPinoutInfo() = default;
};


class StepperMotor {
	// Разрешаем коллбэку доступ к private-полям класса
	friend void ::HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim);
public:
	StepperMotor(const PinoutInfo &dir, const PinoutInfo &en, const PinoutInfo &rst,
				 TIM_HandleTypeDef* htim, uint32_t tim_channel);
	virtual ~StepperMotor(void);
	void init(const PinoutInfo &dir, const PinoutInfo &en, const PinoutInfo &rst,
			  TIM_HandleTypeDef* htim, uint32_t tim_channel);
protected:
	StepperMotor() = default;
public:
//	HAL_StatusTypeDef execute_command(comand_type comand); //todo       при неверной команде выдаёт HAL_ERROR

	void motor_run(bool move_dir, uint32_t steps_goal);		// Запускается движение двигателя на заданное количество шагов
	void motor_stop(void); 									// Плавное торможение (но в пределах заданного количества шагов)
	void motor_emergency_stop(void);						// Аварийное торможение - двигатель сразу выключается

	void set_speed(uint32_t speed);
	void set_acc_dist(uint32_t acceleration_dist);
	void set_brk_dist(uint32_t braking_dist);

	action_type ask_action();
private:
	// Указатель на созданный мотор для доступа из прерывания
	static StepperMotor* _instance;
	TIM_HandleTypeDef *_htim;

	static constexpr uint32_t MAX_PERIOD = 65535; // Согласно "Counter Period (AutoReload Register - 16 bits value ) must be between 0 and 65 535."

	StepperPinoutInfo _dir;
	StepperPinoutInfo _en;
	StepperPinoutInfo _rst;
	uint32_t _tim_channel;

	volatile uint32_t _steps_goal = 0;	// todo проверить, что ещё volatile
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
};

#endif /* SRC_STEPPERMOTOR_H_ */






