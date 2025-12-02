/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "freeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

#include "string.h"
#include "stdio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
	int isInt;
	int sensorID;
	int dataInt;
	float dataFloat;
} SensorData;

typedef struct
{
	int control;
	char* data;
} ControlData;

typedef struct
{
	char* source;
	char* data;
} UARTData;

typedef struct
{
	char* name;
	int intData;
	int decimalData;
	char* unit;
} Sensor;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LCD_DATA GPIOB
#define LCD_D4 GPIO_PIN_3
#define LCD_D5 GPIO_PIN_5
#define LCD_D6 GPIO_PIN_4
#define LCD_D7 GPIO_PIN_10

#define LCD_CTRL GPIOA
#define LCD_E GPIO_PIN_6
#define LCD_RW GPIO_PIN_7
#define LCD_RS GPIO_PIN_8
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

osThreadId defaultTaskHandle;
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//Task Handles
xTaskHandle ControlHandle;
xTaskHandle UARTHandle;

//Add new Sensor Task Handles here to add more sensors
xTaskHandle DummyHandle;
xTaskHandle I2C1Handle;

xQueueHandle ControlQueue;
xQueueHandle UARTQueue;
xQueueHandle DataQueue;

//Task Fuctions
void ControlTask(void* argument);
void UARTTask(void* argument);

//Sensor Tasks, Add new tasks here for new sensors
void DummySensorTask(void* argument);
void I2C1Task(void* argument);

// Sensor Parameters, Edit to add more tracked sensors
int numSensors = 6;
Sensor sensors[6] = {
		{"X Acceleration", 0, 0, "g"},
		{"Y Acceleration", 0, 0, "g"},
		{"Z Acceleration", 0, 0, "g"},
		{"X Gyroscope", 0, 0, "deg/s"},
		{"Y Gyroscope", 0, 0, "deg/s"},
		{"Z Gyroscope", 0, 0, "deg/s"}
};

// Unused
void UART_Send(char* source, char* data){
	UARTData* outputPtr = NULL;

	outputPtr->source = pvPortMalloc(20 * sizeof(char));
	sprintf(outputPtr->source, "%s", source);

	outputPtr->data = pvPortMalloc(20 * sizeof(char));
	sprintf(outputPtr->data, "%s", data);

	xQueueSend(UARTQueue, &outputPtr, 0);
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
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  char* str;

  // Start the array
  str = "Good Morning: Sensor Array Starting...\r\n";
  HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);


  UARTQueue = xQueueCreate(30, sizeof(UARTData));

  if (UARTQueue != 0) {
	  str = "UART Queue Created...\r\n";
	  HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
  }
  else
  {
	  str = "Error, unable to create UART Queue...\r\n";
	  HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
  }

  DataQueue = xQueueCreate(6, sizeof(SensorData));

  if (DataQueue != 0) {
  	str = "Data Queue Created...\r\n";
  	HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
  }
  else
  {
    str = "Error, unable to create Data Queue...\r\n";
	HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
  }

  // Start FREE_RTOS
  xTaskCreate(UARTTask, "Uart_Task", 128, NULL, 1, &UARTHandle);
  xTaskCreate(ControlTask, "Control_Task", 128, NULL, 1, &ControlHandle);
  //xTaskCreate(DummySensorTask, "Dummy_Sensor_Task", 128, NULL, 2, &DummyHandle);
  xTaskCreate(I2C1Task, "IMU", 128, NULL, 1, &I2C1Handle);

  vTaskStartScheduler();
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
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
  huart2.Init.BaudRate = 9600;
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
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin PA6 PA7 PA8 */
  GPIO_InitStruct.Pin = LD2_Pin|GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB3 PB4 PB5
                           PB6 PB7 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PC9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void ControlTask(void* argument)
{
	UARTData* outputPtr;
	SensorData* ptr;
	float decimal = 0;
	int idx = 0;
	int j = 0;



	while (1)
	{
		while (xQueueReceive(DataQueue, &ptr, 0) == pdPASS)
		{
			j=0;

			if (ptr->sensorID < 0 || ptr->sensorID > sensorMaxIdx) { continue; }

			idx = ptr->sensorID;

			if (ptr->isInt)
			{
				sensors[idx].intData = ptr->dataInt;
				sensors[idx].decimalData = 0;
			}
			else
			{
				sensors[idx].intData = (int)ptr->dataFloat;
				decimal = ptr->dataFloat - (int)ptr->dataFloat;
				while ((decimal != (int)decimal) || (j++ > 5)) { decimal *= 10; }
				sensors[idx].decimalData = decimal;
			}

			vPortFree(ptr);
			ptr = 0;
		}

		osDelay(500);

		for (int i = 0; i < numSensors; i++)
		{
			outputPtr = pvPortMalloc(sizeof(UARTData));

			outputPtr->source = pvPortMalloc(20 * sizeof(char));
			sprintf(outputPtr->source, "%s", sensors[i].name);

			outputPtr->data = pvPortMalloc(20 * sizeof(char));
			if (sensors[i].decimalData == 0) { sprintf(outputPtr->data, "%d %s", sensors[i].intData, sensors[i].unit); }
			else { sprintf(outputPtr->data, "%d.%d %s", sensors[i].intData, sensors[i].decimalData, sensors[i].unit); }

			xQueueSend(UARTQueue, &outputPtr, 0);
		}

		osDelay(500);
	}
}

void DummySensorTask(void* argument)
{
	SensorData* ptr;
	int d = 0;
	//SensorData* ptr2;

	while (1)
	{
		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=0;
		ptr->dataInt=300 + d;
		ptr->dataFloat=0;
		ptr->isInt=1;

		xQueueSend(DataQueue, &ptr, 0);

//		osDelay(250);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=1;
		ptr->dataFloat=34.5 + d++;
		ptr->dataInt=0;
	    ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(1000);
	}


}

void UARTTask(void* argument)
{
	UARTData* ptr;
	char* str;

	while (1)
	{
		while (xQueueReceive(UARTQueue, &ptr, portMAX_DELAY) == pdPASS)
		{
			str = pvPortMalloc(150 * sizeof(char));
			sprintf(str, "[%s] %s\n\r", ptr->source, ptr->data);
			HAL_UART_Transmit(&huart2, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
			vPortFree(str);
			vPortFree(ptr->data);
			vPortFree(ptr->source);
		}

		vPortFree(ptr);

		osDelay(1000);
	}
}

void I2C1Task(void* argument)
{
	SensorData* ptr;
	uint16_t MPU6050_ADDR = 0x68<<1;
	uint8_t data;
	uint8_t check;
	uint8_t readData[6];

	uint16_t xAccel;
	uint16_t yAccel;
	uint16_t zAccel;

	uint16_t xGyro;
	uint16_t yGyro;
	uint16_t zGyro;

	HAL_I2C_Mem_Read (&hi2c1, MPU6050_ADDR, 0x75, 1, &check, 1, 1000);

	//if (check == 0x68)  // 0x68 will be returned by the sensor if everything goes well
	//{ UART_Send("MPU TASK", "Connected"); }
	//else { UART_Send("MPU TASK", "Sensor Not Found"); }

	// Wake MPU
	data = 0;
	HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, 0x6B, 1, &data, 1, 1000);

	// Set Sample Rate to 1kHz
	data = 0x07;
	HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, 0x19, 1, &data, 1, 1000);

	// Set accelerometer configuration in ACCEL_CONFIG Register
	data = 0x00;  // XA_ST=0,YA_ST=0,ZA_ST=0, FS_SEL=0 -> <strong>±</strong> 2g
	HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, 0x1C, 1, &data, 1, 1000);

	// Set Gyroscope configuration in GYRO_CONFIG Register
	data = 0x00;  // XG_ST=0,YG_ST=0,ZG_ST=0, FS_SEL=0 -> <strong>±</strong> 250 ̐/s
	HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, 0x1B, 1, &data, 1, 1000);

	while(1)
	{
		// Read 6 BYTES of data starting from ACCEL_XOUT_H (0x3B) register
		HAL_I2C_Mem_Read (&hi2c1, MPU6050_ADDR, 0x3B, 1, readData, 6, 1000);

		xAccel = (int16_t)(readData[0] << 8 | readData [1]);
		yAccel = (int16_t)(readData[2] << 8 | readData [3]);
		zAccel = (int16_t)(readData[4] << 8 | readData [5]);

		osDelay(200);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=0;
		ptr->dataInt=0;
		ptr->dataFloat=(double)xAccel/16384.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=1;
		ptr->dataInt=0;
		ptr->dataFloat=(double)yAccel/16384.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=2;
		ptr->dataInt=0;
		ptr->dataFloat=(double)zAccel/16384.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);

		HAL_I2C_Mem_Read (&hi2c1, MPU6050_ADDR, 0x43, 1, readData, 6, 1000);

		xGyro = (int16_t)(readData[0] << 8 | readData [1]);
		yGyro = (int16_t)(readData[2] << 8 | readData [3]);
		zGyro = (int16_t)(readData[4] << 8 | readData [5]);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=3;
		ptr->dataInt=0;
		ptr->dataFloat=(double)xGyro/131.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=4;
		ptr->dataInt=0;
		ptr->dataFloat=(double)yGyro/131.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=5;
		ptr->dataInt=0;
		ptr->dataFloat=(double)zGyro/131.0;
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(200);
	}
}

//void I2C1Task(void* argument)
void THIS_TASK_NO_WORK()
{
	int16_t temp = 0;
	int16_t humidity = 0;
	uint8_t buffer[6] = {0, 0, 0, 0, 0, 0};
	SensorData* ptr;

	//osDelay(30);

	//HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(0x44) << 1, (uint8_t[2]){0x20, 0x32}, 2, HAL_MAX_DELAY)

	osDelay(500);

	while(1)
	{
		HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(0x44) << 1, (uint8_t[2]){0x24, 0x00}, 2, HAL_MAX_DELAY);

		osDelay(30);

		HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(0x44) << 1, buffer, 6, HAL_MAX_DELAY);

		temp = ((int16_t)buffer[0] << 8) | (int16_t)buffer[1];
		humidity = ((int16_t)buffer[3] << 8) | (int16_t)buffer[4];

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=0;
		ptr->dataInt=0;
		ptr->dataFloat=-45 + (175 * (temp/65535));
		ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

//		osDelay(250);

		ptr = pvPortMalloc(sizeof(SensorData));

		ptr->sensorID=1;
		ptr->dataFloat=(100 * (humidity/65535));
		ptr->dataInt=0;
	    ptr->isInt=0;

		xQueueSend(DataQueue, &ptr, 0);

		osDelay(550);

	}
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
