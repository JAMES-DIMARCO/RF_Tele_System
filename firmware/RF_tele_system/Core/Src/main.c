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
	#include <string.h>
	#include <stdio.h>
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
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void LoRa_reg_set(uint8_t writeAndRegAddress, uint8_t regValue){
	uint8_t data[2] = {writeAndRegAddress, regValue}; // 0th index is write bit[7], followed by 7 address bits [6-0]
														  // 1st index is 8 bits of data to write to aforementioned address
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // NSS low
	HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); // NSS high
}

uint8_t LoRa_reg_read(uint8_t regAddress){
	uint8_t txByte = regAddress;
	uint8_t rxByte = 0x00;

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &txByte, 1, HAL_MAX_DELAY);
	HAL_SPI_Receive( &hspi1, &rxByte, 1, HAL_MAX_DELAY);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

	return rxByte;
}

void init_LoRa(void){
	// Initialize Registers in the SX1276 LoRa module

	// Set the mode and operator register
	uint8_t regOpModeAddr   = 0x81; // 0x01 with write bit
	uint8_t regOpModeVal    = 0x80; // start SLP mode for the LoRa
	LoRa_reg_set(regOpModeAddr, regOpModeVal);

	// Set the frequency to 915MHz with 61Hz resolution
	uint8_t freqSelMoSBaddr = 0x86; // 0x06 with write bit
	uint8_t freqSelMoSBval  = 0xE4;
	LoRa_reg_set(freqSelMoSBaddr, freqSelMoSBval);

	uint8_t freqSelMiSBaddr = 0x87; // 0x07 with write bit
	uint8_t freqSelMiSBval  = 0xC0;
	LoRa_reg_set(freqSelMiSBaddr, freqSelMiSBval);

	uint8_t freqSelLeSBaddr = 0x88; // 0x08 with write bit
	uint8_t freqSelLeSBval  = 0x00;
	LoRa_reg_set(freqSelLeSBaddr, freqSelLeSBval);

	// Set power of LoRa antennae to +20dBm
	uint8_t powerSelAddr    = 0x89; // 0x09 with write bit
	uint8_t powerSelVal     = 0x8F;
	LoRa_reg_set(powerSelAddr, powerSelVal);

//	uint8_t regOcpAddr      = 0x8B; // 0x0B with write bit
//	uint8_t regOcpVal       = 0x20 | 18; // OcpOn=1, OcpTrim for ~150mA
//	LoRa_reg_set(regOcpAddr, regOcpVal);

//	uint8_t highPowerAddr   = 0xCD; // 0x4D with write bit
//	uint8_t highPowerVal    = 0x87; // allows power to go up to +20dBm
//	LoRa_reg_set(highPowerAddr, highPowerVal);

	uint8_t regFifoBaseAddr = 0x8E; // 0x0E with write bit
	uint8_t regFifoBaseVal  = 0x00; // sets start address for LoRa write
	LoRa_reg_set(regFifoBaseAddr, regFifoBaseVal);

	// Configure mode for spreading factor and packet modification
	uint8_t regModeAddr     = 0x9E; // 0x1E with write bit
	uint8_t regModeVal      = 0x84; // SF = 8, CRC on
	LoRa_reg_set(regModeAddr, regModeVal);

	// Set Payload length to 280 bits
	uint8_t payloadLenAddr  = 0xA2; // 0x22 with write bit
	uint8_t payloadLenVal   = 0x23; // 35 bytes = 280 bits
	LoRa_reg_set(payloadLenAddr, payloadLenVal);

}

void init_mpu6050(void){
	uint8_t data[2];

    // Wake up, internal oscillator
    data[0] = 0x6B;
    data[1] = 0x00;
	HAL_I2C_Master_Transmit(&hi2c1, 0xD0, data, 2, HAL_MAX_DELAY);

    // Set DLPF to config 2 (94Hz accel, 98Hz gyro)
    data[0] = 0x1A;
    data[1] = 0x04;
    HAL_I2C_Master_Transmit(&hi2c1, 0xD0, data, 2, HAL_MAX_DELAY);
}

void GPS_read(char* buffer){
	uint8_t byte;
	int i = 0;

	// Wait for start of sentence
	do {
	    HAL_UART_Receive(&huart1, &byte, 1, HAL_MAX_DELAY);
	} while (byte != '$');

	buffer[i++] = '$';

	// Read until newline
	do {
	    HAL_UART_Receive(&huart1, &byte, 1, HAL_MAX_DELAY);
	    buffer[i++] = byte;
	} while (byte != '\n' && i < 81);

	buffer[i] = '\0';  // null terminate
}

void LoRaWrite(uint8_t data[]){
    LoRa_reg_set(0x81, 0x81); // Standby mode on

	uint8_t regFifoPtrAddr  = 0x8D; // 0x0D with write bit
	uint8_t regFifoPtrVal   = 0x00; // sets ptr address for LoRa write
	LoRa_reg_set(regFifoPtrAddr, regFifoPtrVal);

	for (int i = 0; i < 20; i++){
//		uint8_t dataAddr = i + 0x80; // 0x80 sets the write bit
//		uint8_t dataVal  = data[i];
//		LoRa_reg_set(dataAddr, dataVal);
		LoRa_reg_set(0x80, data[i]);
	}
	uint8_t payLoadLenAddr  = 0xA2; // 0x0D with write bit
	uint8_t payLoadLenVal   = 0x14; // sets ptr address for LoRa write
	LoRa_reg_set(payLoadLenAddr, payLoadLenVal);

	uint8_t regOpModeAddr   = 0x81; // 0x01 with write bit
	uint8_t regOpModeVal    = 0x83; // start SLP mode for the LoRa
	LoRa_reg_set(regOpModeAddr, regOpModeVal);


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
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
  // Start by Resetting the LoRa Module
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET); // pull low
  HAL_Delay(1);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);   // release
  HAL_Delay(5);                                         // wait for chip to boot before SPI


  init_mpu6050();
  init_LoRa();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  int8_t raw[14];
	  int8_t reg = 0x3B;

	  HAL_I2C_Master_Transmit(&hi2c1, 0xD0, &reg, 1, HAL_MAX_DELAY);
	  HAL_I2C_Master_Receive(&hi2c1, 0xD0, raw, 14, HAL_MAX_DELAY);

	  int8_t axH = raw[0];
	  int8_t axL = raw[1];

	  int8_t ayH = raw[2];
	  int8_t ayL = raw[3];

	  int8_t azH = raw[4];
	  int8_t azL = raw[5];

	  // raw[6] and raw[7] are temp
	  int8_t gxH = raw[8];
	  int8_t gxL = raw[9];

	  int8_t gyH = raw[10];
	  int8_t gyL = raw[11];

	  int8_t gzH = raw[12];
	  int8_t gzL = raw[13];

//	  char buf[64];
//	  sprintf(buf, "AX:%d,AY:%d,AZ:%d,GX:%d,GY:%d,GZ:%d\n", ax, ay, az, gx, gy, gz);
//	  HAL_UART_Transmit(&huart2, (uint8_t*)buf, strlen(buf), HAL_MAX_DELAY);
	  uint8_t LoRa_data[20] = {axH, axL, ayH, ayL, azH, azL, gxH, gxL, gyH, gyL, gzH, gzL, 0, 0, 0, 0, 0, 0, 0, 0};
//	  uint8_t LoRa_data[20] = {67, 67, 67, 67, 67, 67, 67, 67, 65, 65, 65, 65, 65, 65, 65, 65, 65, 65, 65, 65};

	  LoRaWrite(LoRa_data);

	  uint8_t irqFlags = 0x00;

	  while(!(irqFlags & 0x08)){
		  irqFlags = LoRa_reg_read(0x12);
	  }

	  LoRa_reg_set(0x92, 0x08);

//	  char gps_dat[82];
//	  GPS_read(gps_dat);
//	  HAL_UART_Transmit(&huart2, (uint8_t*)gps_dat, strlen(gps_dat), HAL_MAX_DELAY);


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
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */
//
  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */
//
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
//
  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */
//
  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */
//
  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */
//
  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */
//
  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */
//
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
//
  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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
