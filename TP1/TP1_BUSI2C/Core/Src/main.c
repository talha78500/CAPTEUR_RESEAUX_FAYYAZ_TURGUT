/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MPU_ADDR  (0x68 << 1)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
CAN_HandleTypeDef hcan1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
uint16_t dig_T1; int16_t dig_T2, dig_T3;
uint16_t dig_P1; int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
int32_t t_fine;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_CAN1_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int32_t bmp280_compensate_T_int32(int32_t adc_T)
{
  int32_t var1, var2;
  var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
  var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
  t_fine = var1 + var2;
  return (t_fine * 5 + 128) >> 8;
}

uint32_t bmp280_compensate_P_int32(int32_t adc_P)
{
  int32_t var1, var2;
  uint32_t p;
  var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
  var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)dig_P6);
  var2 = var2 + ((var1 * ((int32_t)dig_P5)) << 1);
  var2 = (var2 >> 2) + (((int32_t)dig_P4) << 16);
  var1 = (((dig_P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) + ((((int32_t)dig_P2) * var1) >> 1)) >> 18;
  var1 = ((((32768 + var1)) * ((int32_t)dig_P1)) >> 15);
  if (var1 == 0) return 0;
  p = (((uint32_t)(((int32_t)1048576) - adc_P) - (var2 >> 12))) * 3125;
  if (p < 0x80000000) p = (p << 1) / ((uint32_t)var1);
  else                p = (p / (uint32_t)var1) * 2;
  var1 = (((int32_t)dig_P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
  var2 = (((int32_t)(p >> 2)) * ((int32_t)dig_P8)) >> 13;
  p = (uint32_t)((int32_t)p + ((var1 + var2 + dig_P7) >> 4));
  return p;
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
	MX_CAN1_Init();
	MX_I2C1_Init();
	MX_USART1_UART_Init();
	MX_USART2_UART_Init();
	/* USER CODE BEGIN 2 */

	setvbuf(stdout, NULL, _IONBF, 0);
	printf("\r\n=== TP1 BMP280 + MPU9250 ===\r\n");

	HAL_StatusTypeDef st;

	/* --- 1. Identification --- */
	uint8_t reg = 0xD0;   // registre ID
	uint8_t id  = 0;
	st = HAL_I2C_Master_Transmit(&hi2c1, 0x77 << 1, &reg, 1, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Transmit ID (%d)\r\n", st);
	st = HAL_I2C_Master_Receive (&hi2c1, 0x77 << 1, &id,  1, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Receive ID (%d)\r\n", st);
	printf("ID = 0x%02X -> %s\r\n", id, id == 0x58 ? "OK" : "ERREUR");

	/* --- 2. Configuration : mode normal, P x16, T x2 --- */
	uint8_t cfg[2] = { 0xF4, 0x57 };   // ctrl_meas = 010 101 11
	uint8_t rd = 0;
	st = HAL_I2C_Master_Transmit(&hi2c1, 0x77 << 1, cfg, 2, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Transmit config (%d)\r\n", st);
	st = HAL_I2C_Master_Receive (&hi2c1, 0x77 << 1, &rd, 1, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Receive config (%d)\r\n", st);
	printf("ctrl_meas = 0x%02X -> %s\r\n", rd, rd == 0x57 ? "config OK" : "ERREUR");

	// etalonnage : 0x88 -> 0xA1
	uint8_t calib[26];
	reg = 0x88;
	st = HAL_I2C_Master_Transmit(&hi2c1, 0x77 << 1, &reg, 1, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Transmit calib (%d)\r\n", st);
	st = HAL_I2C_Master_Receive (&hi2c1, 0x77 << 1, calib, 26, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Receive calib (%d)\r\n", st);

	dig_T1 = calib[1]  << 8 | calib[0];
	dig_T2 = calib[3]  << 8 | calib[2];
	dig_T3 = calib[5]  << 8 | calib[4];
	dig_P1 = calib[7]  << 8 | calib[6];
	dig_P2 = calib[9]  << 8 | calib[8];
	dig_P3 = calib[11] << 8 | calib[10];
	dig_P4 = calib[13] << 8 | calib[12];
	dig_P5 = calib[15] << 8 | calib[14];
	dig_P6 = calib[17] << 8 | calib[16];
	dig_P7 = calib[19] << 8 | calib[18];
	dig_P8 = calib[21] << 8 | calib[20];
	dig_P9 = calib[23] << 8 | calib[22];

	printf("T1=%u T2=%d T3=%d\r\n", dig_T1, dig_T2, dig_T3);
	printf("P1=%u P2=%d P3=%d P4=%d P5=%d P6=%d P7=%d P8=%d P9=%d\r\n",
	       dig_P1, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9);

	/* --- MPU9250 : identification --- */
	uint8_t who = 0;
	reg = 0x75;
	st = HAL_I2C_Master_Transmit(&hi2c1, MPU_ADDR, &reg, 1, HAL_MAX_DELAY);
	if (st != HAL_OK) printf("Erreur Transmit MPU (%d)\r\n", st);
	HAL_I2C_Master_Receive(&hi2c1, MPU_ADDR, &who, 1, HAL_MAX_DELAY);
	printf("WHO_AM_I = 0x%02X -> %s\r\n", who, who == 0x71 ? "OK" : "ERREUR");

	/* --- MPU9250 : reveil + echelle +-2g --- */
	uint8_t wake[2] = { 0x6B, 0x00 };   // PWR_MGMT_1 = 0 : sort du mode veille
	HAL_I2C_Master_Transmit(&hi2c1, MPU_ADDR, wake, 2, HAL_MAX_DELAY);
	HAL_Delay(100);
	uint8_t acfg[2] = { 0x1C, 0x00 };   // ACCEL_CONFIG : +-2g
	HAL_I2C_Master_Transmit(&hi2c1, MPU_ADDR, acfg, 2, HAL_MAX_DELAY);
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */

		uint8_t data[6];
		uint8_t r = 0xF7;
		HAL_I2C_Master_Transmit(&hi2c1, 0x77 << 1, &r, 1, HAL_MAX_DELAY);
		HAL_I2C_Master_Receive (&hi2c1, 0x77 << 1, data, 6, HAL_MAX_DELAY);

		int32_t adc_P = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | (data[2] >> 4);
		int32_t adc_T = ((int32_t)data[3] << 12) | ((int32_t)data[4] << 4) | (data[5] >> 4);

		printf("T brut = %ld   P brut = %ld\r\n", adc_T, adc_P);

		int32_t  T = bmp280_compensate_T_int32(adc_T);
		uint32_t P = bmp280_compensate_P_int32(adc_P);
		printf("T = %ld.%02ld C   P = %lu.%02lu hPa\r\n", T/100, T%100, P/100, P%100);

		/* --- MPU9250 : acceleration --- */
		uint8_t acc[6];
		uint8_t ra = 0x3B;                  // ACCEL_XOUT_H
		HAL_I2C_Master_Transmit(&hi2c1, MPU_ADDR, &ra, 1, HAL_MAX_DELAY);
		HAL_I2C_Master_Receive (&hi2c1, MPU_ADDR, acc, 6, HAL_MAX_DELAY);

		int16_t ax = (int16_t)(acc[0] << 8 | acc[1]);
		int16_t ay = (int16_t)(acc[2] << 8 | acc[3]);
		int16_t az = (int16_t)(acc[4] << 8 | acc[5]);

		// conversion en mg sans flottant : 16384 LSB = 1 g
		int32_t ax_mg = (int32_t)ax * 1000 / 16384;
		int32_t ay_mg = (int32_t)ay * 1000 / 16384;
		int32_t az_mg = (int32_t)az * 1000 / 16384;
		printf("Acc brut : X=%d Y=%d Z=%d  |  X=%ld mg Y=%ld mg Z=%ld mg\r\n",
		       ax, ay, az, ax_mg, ay_mg, az_mg);

		HAL_Delay(1000);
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

	/** Configure the main internal regulator output voltage
	 */
	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
			|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
	{
		Error_Handler();
	}
}

/**
 * @brief CAN1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_CAN1_Init(void)
{

	/* USER CODE BEGIN CAN1_Init 0 */

	/* USER CODE END CAN1_Init 0 */

	/* USER CODE BEGIN CAN1_Init 1 */

	/* USER CODE END CAN1_Init 1 */
	hcan1.Instance = CAN1;
	hcan1.Init.Prescaler = 16;
	hcan1.Init.Mode = CAN_MODE_NORMAL;
	hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
	hcan1.Init.TimeSeg1 = CAN_BS1_1TQ;
	hcan1.Init.TimeSeg2 = CAN_BS2_1TQ;
	hcan1.Init.TimeTriggeredMode = DISABLE;
	hcan1.Init.AutoBusOff = DISABLE;
	hcan1.Init.AutoWakeUp = DISABLE;
	hcan1.Init.AutoRetransmission = DISABLE;
	hcan1.Init.ReceiveFifoLocked = DISABLE;
	hcan1.Init.TransmitFifoPriority = DISABLE;
	if (HAL_CAN_Init(&hcan1) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN CAN1_Init 2 */

	/* USER CODE END CAN1_Init 2 */

}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void)
{

	/* USER CODE BEGIN I2C1_Init 0 */

	/* USER CODE END I2C1_Init 0 */

	/* USER CODE BEGIN I2C1_Init 1 */

	/* USER CODE END I2C1_Init 1 */
	hi2c1.Instance = I2C1;
	hi2c1.Init.ClockSpeed = 100000;
	hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
	hi2c1.Init.OwnAddress1 = 0;
	hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	hi2c1.Init.OwnAddress2 = 0;
	hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	if (HAL_I2C_Init(&hi2c1) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN I2C1_Init 2 */

	/* USER CODE END I2C1_Init 2 */

}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void)
{

	/* USER CODE BEGIN USART1_Init 0 */

	/* USER CODE END USART1_Init 0 */

	/* USER CODE BEGIN USART1_Init 1 */

	/* USER CODE END USART1_Init 1 */
	huart1.Instance = USART1;
	huart1.Init.BaudRate = 115200;
	huart1.Init.WordLength = UART_WORDLENGTH_8B;
	huart1.Init.StopBits = UART_STOPBITS_1;
	huart1.Init.Parity = UART_PARITY_NONE;
	huart1.Init.Mode = UART_MODE_TX_RX;
	huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart1.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart1) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN USART1_Init 2 */

	/* USER CODE END USART1_Init 2 */

}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void)
{

	/* USER CODE BEGIN USART2_Init 0 */

	/* USER CODE END USART2_Init 0 */

	/* USER CODE BEGIN USART2_Init 1 */

	/* USER CODE END USART2_Init 1 */
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart2) != HAL_OK)
	{
		Error_Handler();
	}
	/* USER CODE BEGIN USART2_Init 2 */

	/* USER CODE END USART2_Init 2 */

}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void)
{
	/* USER CODE BEGIN MX_GPIO_Init_1 */

	/* USER CODE END MX_GPIO_Init_1 */

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/* USER CODE BEGIN MX_GPIO_Init_2 */

	/* USER CODE END MX_GPIO_Init_2 */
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
#ifdef USE_FULL_ASSERT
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
