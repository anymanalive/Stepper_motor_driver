/*
 * Класс для хранения информации о номере и группе ножки
 */

#ifndef SRC_PINOUTINFO_H_
#define SRC_PINOUTINFO_H_

#include "stm32h7xx_hal.h"

class PinoutInfo {
public:
	PinoutInfo(GPIO_TypeDef * GPIOx, uint16_t GPIO_Pin);
	virtual ~PinoutInfo() = default;
	void init(GPIO_TypeDef * GPIOx, uint16_t GPIO_Pin);
	GPIO_TypeDef * _GPIOx;
	uint16_t _GPIO_Pin;
protected:
	PinoutInfo() = default; 	// Находится в protected, чтобы его могли использовать наследники
};

#endif /* SRC_PINOUTINFO_H_ */
