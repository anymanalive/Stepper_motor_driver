/* TODO DELETE */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "string.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
#if defined ( __ICCARM__ ) /*!< IAR Compiler */

#pragma location=0x30040000
ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
#pragma location=0x30040060
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */
#pragma location=0x30040200
uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE]; /* Ethernet Receive Buffers */

#elif defined ( __CC_ARM )  /* MDK ARM Compiler */

__attribute__((at(0x30040000))) ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
__attribute__((at(0x30040060))) ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */
__attribute__((at(0x30040200))) uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE]; /* Ethernet Receive Buffer */

#elif defined ( __GNUC__ ) /* GNU Compiler */

ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT] __attribute__((section(".RxDecripSection"))); /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT] __attribute__((section(".TxDecripSection")));   /* Ethernet Tx DMA Descriptors */
uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((section(".RxArraySection"))); /* Ethernet Receive Buffers */

#endif

ETH_TxPacketConfig TxConfig;

ETH_HandleTypeDef heth;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart3;

PCD_HandleTypeDef hpcd_USB_OTG_FS;

/* USER CODE BEGIN PV */
typedef enum {
    ACCELERATION_STEP,
    BASIC_STEP,
    BRAKING_STEP
} step_type;

typedef enum {
    GREEN_LED,
	YELLOW_LED,
	RED_LED
} led_color;

const uint32_t MAX_PERIOD = 65535; // Согласно "Counter Period (AutoReload Register - 16 bits value ) must be between 0 and 65 535."
const uint8_t DEB_LIMIT = 100;     // Минимальное время между разными нажатиями кнопки
const uint32_t ATTEMPT_TIME_LIMIT = 60000; // Максимальное время одной попытки (предел времени), мс

volatile uint32_t steps_goal = 0;
volatile uint32_t steps_count = 0; // Номер текущего шага
uint32_t speed = 0;
// ускорение
uint32_t acc_dist = 0;
uint32_t acc_start = 0;
uint32_t acc_stop = 0;
// торможение
uint32_t brk_dist = 0;
uint32_t brk_start = 0;
uint32_t brk_stop = 0;
volatile uint32_t attempt_time_start = 0;
step_type step_t = ACCELERATION_STEP;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ETH_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_USB_OTG_FS_PCD_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*
 * Какой режим микрошагов установлен у STSPIN220? Проверьте последовательность инициализации
 * драйвера при выходе из RESET, состояния выводов STEP, DIR, MS1 и MS2, а также конфигурацию
 * вывода EN/FAULT. Необходимо гарантировать одинаковый режим микрошагов при каждом запуске
 * двигателя и после паузы.
 */
void turnon_stepper_motor(void){
	HAL_GPIO_WritePin(GPIOE, MotorDriver_RST_Pin, GPIO_PIN_SET); /* Выводим из спящего режима */
	HAL_Delay(1);
	HAL_GPIO_WritePin(GPIOE, MotorDriver_EN_Pin, GPIO_PIN_SET);	/* Разрешаем работу мотора*/
}

void turnoff_stepper_motor(void){
	HAL_GPIO_WritePin(GPIOE, MotorDriver_EN_Pin, GPIO_PIN_RESET);	/* Запрещаем работу мотора*/
	HAL_GPIO_WritePin(GPIOE, MotorDriver_RST_Pin, GPIO_PIN_RESET); /* Вводим в спящий режим */
}

uint32_t ddd_timer_period =0;

//использует максимальное значение ARR для расчета скорости, а не частоту тактового сигнала таймера
//вычисляет период, используя максимальное значение регистра — 65535, — а не тактовый сигнал таймера.
uint32_t base_period(){
	if (speed != 0) {
		return (uint32_t)((float)MAX_PERIOD / ((float)speed));
		}
	return MAX_PERIOD;
}

//Почему разгон реализован линейным изменением периода таймера, а не изменением частоты
//импульсов? Необходимо обеспечить плавный разгон и торможение двигателя без резких скачков
//скорости и пропуска шагов.
uint32_t acc_period(uint32_t base_period){
	float dP = ((float)(MAX_PERIOD - base_period))/((float)(acc_stop - acc_start));
	return MAX_PERIOD - (int32_t)((float)((steps_count - acc_start) * dP));
}



uint32_t brk_period(uint32_t base_period){
	float dP = ((float)(MAX_PERIOD - base_period))/((float)(brk_stop - brk_start));
	return MAX_PERIOD - (int32_t)((float)(brk_stop - steps_count) * dP);
}


//Некорректный профиль ускорения
//Код изменяет период таймера линейно, а не изменяет линейно скорость двигателя
void make_step(void) {
	/*
	 * Каким образом гарантируется выдача ровно N импульсов на выводе STEP? Необходимо проверить
	 * соответствие счётчика steps_count фактическому количеству импульсов, в том числе после паузы и
	 * повторного запуска.
	 */
	if (steps_count >= steps_goal){
			steps_count = 0;
			steps_goal = 0;
			step_t = ACCELERATION_STEP;
			HAL_TIM_Base_Stop_IT(&htim1);    /* Запрещаем прерывания*/
			HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
			turnoff_stepper_motor();         /*Выключаем мотор */
			set_led(GREEN_LED, GPIO_PIN_SET);
			set_led(YELLOW_LED, GPIO_PIN_RESET);
			return;
	}

	uint32_t timer_period = base_period();   // Считаем период таймера
	switch (step_t) {
	case BASIC_STEP :
		if (steps_count  >= brk_start) step_t = BRAKING_STEP;
		break;
	case ACCELERATION_STEP:
		timer_period = acc_period(timer_period); // Период для ускорения
		if (steps_count  >= acc_stop) step_t = BASIC_STEP;
		else if (steps_count  >= brk_start) step_t = BRAKING_STEP;
		break;
	case BRAKING_STEP:
		if (steps_count >= brk_stop) {
			HAL_TIM_Base_Stop_IT(&htim1);    /* Запрещаем прерывания*/
			HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
			turnoff_stepper_motor();         /*Выключаем мотор */
			set_led(GREEN_LED, GPIO_PIN_SET);
			set_led(YELLOW_LED, GPIO_PIN_SET);
		}
		timer_period = brk_period(timer_period); // Период для торможения
		break;
	}
	ddd_timer_period = timer_period;
	__HAL_TIM_SET_AUTORELOAD(&htim1, timer_period);  // Устанавливаем период таймера
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, timer_period / 2); // Всегда держим меандр 50%
	steps_count++;

}

void move_stepper_motor(uint8_t dir, uint32_t steps_g,  uint32_t acceleration_dist, uint32_t braking_dist){
	if (steps_g == 0 ||  (acceleration_dist + braking_dist > steps_g)) return;
	steps_goal = steps_g;

	acc_dist = acceleration_dist;
	acc_start = steps_count;
	acc_stop = acc_start + acc_dist;

	brk_dist = braking_dist;
	brk_start = steps_goal - braking_dist;
	brk_stop = steps_goal;

	step_t = ACCELERATION_STEP;

	turnon_stepper_motor();         /*Включаем мотор */
	HAL_Delay(10);

	if (dir == 1) {
		HAL_GPIO_WritePin(GPIOE, MotorDriver_DIR_Pin, GPIO_PIN_SET);
	} else {
		HAL_GPIO_WritePin(GPIOE, MotorDriver_DIR_Pin, GPIO_PIN_RESET);
	}

	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1); /* Даём разрешение на работу таймера */
	HAL_TIM_Base_Start_IT(&htim1);	/* Даём разрешение на прерывания */
}

//Проверьте алгоритм торможения при нажатии кнопки во время разгона. Торможение должно
//начинаться с текущей скорости двигателя, а не с максимальной заданной скорости. Необходимо
//также исключить выход за заданную конечную точку.
void stop_stepper_motor(void){
	brk_start = steps_count;
	brk_stop = brk_start + brk_dist;
}

/*
 * TODO Проверьте совместное использование переменных в основном цикле программы и обработчике
 * прерывания таймера. Как обеспечивается согласованность данных при изменении параметров
 * торможения? Необходимо исключить состояние гонки.
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance != TIM1) return;
	make_step();
}

void set_led(led_color color, GPIO_PinState pin_state) {
	GPIO_TypeDef * x;
	uint16_t pin;
	switch (color) {
	case GREEN_LED:
		x = GPIOB;
		pin = LD1_Pin;
		break;
	case YELLOW_LED:
		x = GPIOE;
		pin = LD2_Pin;
		break;
	case RED_LED:
		x = GPIOB;
		pin = LD3_Pin;
		break;
	}
	HAL_GPIO_WritePin(x, pin, pin_state);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ETH_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  speed = 500;							// Скорость
  uint32_t acceleration_dist = 200;
  uint32_t braking_dist = 200;
  uint32_t cmd_imp_count = 12000;		// Количество шагов (N)


  GPIO_PinState button_pushed;
  uint8_t move_dir = 0;

  bool seckond_press = false;

  uint32_t button_time_start = 0;
  uint32_t button_time_finish = 0;
  uint32_t led_timer = 0;

  set_led(GREEN_LED, GPIO_PIN_SET);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if (TIM1->CR1 & TIM_CR1_CEN & (HAL_GetTick() - led_timer >= 500)) { // Мигаем зелёным при движении
	      led_timer = HAL_GetTick();
	      HAL_GPIO_TogglePin(GPIOB, LD1_Pin);
	  }
	  if (steps_goal != 0 && ( HAL_GetTick() - attempt_time_start > ATTEMPT_TIME_LIMIT)) { // Время исполнения попытки превысило порог
		  /*
		   * При возникновении тайм-аута необходимо обеспечить безопасное состояние двигателя и драйвера.
		   * Сейчас генерация импульсов прекращается, но драйвер остаётся включённым. Также уточните,
		   * должно ли время нахождения в паузе входить в общее время попытки движения.
		   */
		  stop_stepper_motor();
		  HAL_TIM_Base_Stop_IT(&htim1);    /* Запрещаем прерывания*/
		  HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);

		  set_led(YELLOW_LED, GPIO_PIN_RESET);
		  set_led(GREEN_LED, GPIO_PIN_RESET);
		  set_led(RED_LED, GPIO_PIN_SET);
		  while (1) {                        // Программа ожидает перезапуск
			  HAL_Delay(10);
		  }
	  }
	  /*
	   * Необходимо реализовать подавление дребезга контактов и обработку события нажатия кнопки. При
	   * длительном удержании кнопки должно регистрироваться только одно нажатие независимо от
	   * времени выполнения основного цикла.
	   */
	  button_pushed = HAL_GPIO_ReadPin(GPIOC, B1_Pin);
	  if (button_pushed != GPIO_PIN_SET) {
		  continue;
	  }
	  button_time_finish = HAL_GetTick();
	  if(button_time_finish - button_time_start > DEB_LIMIT) {
		  /*
		   * todo Рекомендую реализовать конечный автомат состояний двигателя: ожидание, разгон, движение,
		   * торможение, пауза и ошибка. Сейчас состояния не разделены достаточно чётко, что может
		   * приводить к некорректной обработке повторных нажатий кнопки.
		   */
		  if (steps_goal == 0){ 						 // Начало движения (начало попытки)
			  attempt_time_start = HAL_GetTick();
			  /*Необходимо проверить сохранение количества фактически выданных импульсов при паузе. После
			   * продолжения движения двигатель должен выдать только оставшееся количество импульсов с
			   * учётом тормозного пути. Также проверьте повторное нажатие кнопки во время торможения и
			   * продолжение движения вблизи конечной точки.
			  */
			  move_stepper_motor(move_dir, cmd_imp_count, acceleration_dist, braking_dist);
			  move_dir = !move_dir;
			  seckond_press = false;
			  button_time_start = button_time_finish;
			  continue;
		  }else {
			  seckond_press = !seckond_press;
		  }
		  if (seckond_press) {							// Пауза
			  stop_stepper_motor();
			  set_led(YELLOW_LED, GPIO_PIN_SET);
		  }else { 										// Продолжение движения
			  set_led(YELLOW_LED, GPIO_PIN_RESET);
			  set_led(GREEN_LED, GPIO_PIN_SET);
			  move_stepper_motor(!move_dir, cmd_imp_count, acceleration_dist, braking_dist);
		  }
	  }
	  button_time_start = button_time_finish;

	/* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 24;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ETH Initialization Function
  * @param None
  * @retval None
  */
static void MX_ETH_Init(void)
{

  /* USER CODE BEGIN ETH_Init 0 */

  /* USER CODE END ETH_Init 0 */

  /* USER CODE BEGIN ETH_Init 1 */

  /* USER CODE END ETH_Init 1 */
  heth.Instance = ETH;
  heth.Init.MACAddr[0] =   0x00;
  heth.Init.MACAddr[1] =   0x80;
  heth.Init.MACAddr[2] =   0xE1;
  heth.Init.MACAddr[3] =   0x00;
  heth.Init.MACAddr[4] =   0x00;
  heth.Init.MACAddr[5] =   0x00;
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc = DMATxDscrTab;
  heth.Init.RxDesc = DMARxDscrTab;
  heth.Init.RxBuffLen = 1524;

  /* USER CODE BEGIN MACADDRESS */

  /* USER CODE END MACADDRESS */

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;
  /* USER CODE BEGIN ETH_Init 2 */

  /* USER CODE END ETH_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 63;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 1999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1000;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart3, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart3, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief USB_OTG_FS Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_OTG_FS_PCD_Init(void)
{

  /* USER CODE BEGIN USB_OTG_FS_Init 0 */

  /* USER CODE END USB_OTG_FS_Init 0 */

  /* USER CODE BEGIN USB_OTG_FS_Init 1 */

  /* USER CODE END USB_OTG_FS_Init 1 */
  hpcd_USB_OTG_FS.Instance = USB_OTG_FS;
  hpcd_USB_OTG_FS.Init.dev_endpoints = 9;
  hpcd_USB_OTG_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_OTG_FS.Init.dma_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_OTG_FS.Init.Sof_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.battery_charging_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.vbus_sensing_enable = ENABLE;
  hpcd_USB_OTG_FS.Init.use_dedicated_ep1 = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_OTG_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_OTG_FS_Init 2 */

  /* USER CODE END USB_OTG_FS_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|LD3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, MotorDriver_EN_Pin|MotorDriver_RST_Pin|MotorDriver_DIR_Pin|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(USB_OTG_FS_PWR_EN_GPIO_Port, USB_OTG_FS_PWR_EN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD1_Pin LD3_Pin */
  GPIO_InitStruct.Pin = LD1_Pin|LD3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : MotorDriver_EN_Pin MotorDriver_RST_Pin MotorDriver_DIR_Pin LD2_Pin */
  GPIO_InitStruct.Pin = MotorDriver_EN_Pin|MotorDriver_RST_Pin|MotorDriver_DIR_Pin|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_OTG_FS_PWR_EN_Pin */
  GPIO_InitStruct.Pin = USB_OTG_FS_PWR_EN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(USB_OTG_FS_PWR_EN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : USB_OTG_FS_OVCR_Pin */
  GPIO_InitStruct.Pin = USB_OTG_FS_OVCR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(USB_OTG_FS_OVCR_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
