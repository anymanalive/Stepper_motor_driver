/*
 *
 */

#include "PinoutInfo.h"

PinoutInfo::PinoutInfo(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
	init(GPIOx, GPIO_Pin);
}
void PinoutInfo::init(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin){
	_GPIOx = GPIOx;
	_GPIO_Pin = GPIO_Pin;
}

PinoutInfo::~PinoutInfo() {
	_GPIOx = nullptr;
	_GPIO_Pin = 0;
}

