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
#include "socket.h"
#include "dhcp.h"
#include "string.h"
#include "stdbool.h"
#include "stdio.h"
#include "httpServer.h"
#include "W5500_Config.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
	#ifdef __GNUC__
	#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
	#else
	#define PUTCHAR_PROTOTYPE int fputc(int ch,FILE *f)
	#define GETCHAR_PROTOTYPE int fgetc(FILE *f)
	#endif
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ADC_BUFFER_LEN 50
#define ADC_Trigger 2047
#define ADC_Resolution 12
#define ADC_VREF 3.3f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

SPI_HandleTypeDef hspi2;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

/* Definitions for Processing_Laye */
osThreadId_t Processing_LayeHandle;
const osThreadAttr_t Processing_Laye_attributes = {
  .name = "Processing_Laye",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityRealtime,
};
/* Definitions for TCP_Layer */
osThreadId_t TCP_LayerHandle;
const osThreadAttr_t TCP_Layer_attributes = {
  .name = "TCP_Layer",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for Status_Layer */
osThreadId_t Status_LayerHandle;
const osThreadAttr_t Status_Layer_attributes = {
  .name = "Status_Layer",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for ADC_Queue_One */
osMessageQueueId_t ADC_Queue_OneHandle;
const osMessageQueueAttr_t ADC_Queue_One_attributes = {
  .name = "ADC_Queue_One"
};
/* Definitions for ADC_Queue_Two */
osMessageQueueId_t ADC_Queue_TwoHandle;
const osMessageQueueAttr_t ADC_Queue_Two_attributes = {
  .name = "ADC_Queue_Two"
};
/* USER CODE BEGIN PV */

typedef struct {
	uint8_t header;
	uint8_t length;
	uint8_t type;

}frame_1;


typedef struct {
	
  float frequency;
	float Max;
	float Min;
	float VMax;
	float VMin;
	float Vpp;
	float Duty;
	float RiseTime_us;
	float FallTime_us;
	
}parameter;



volatile uint8_t adc_done=0;
uint16_t adc_buf_1[ADC_BUFFER_LEN];
uint16_t adc_buf_2[ADC_BUFFER_LEN];
uint8_t  Send_ADC_Buffer[ADC_BUFFER_LEN];
char string_adc_buf[50];
float float_adc_buf[ADC_BUFFER_LEN];
uint8_t test[]="hello word\n";
uint8_t counter=0;
uint16_t test2=32768;
int Tcp_Con_Status=0;

osSemaphoreId_t sem_ADC_Done;
osSemaphoreId_t sem_Send_ADC_Done;
osSemaphoreId_t sem_Edge_Detected;



uint8_t TCP_Buffer[100]; 
uint8_t UART_Buffer[100];
uint16_t ADC_Prev=0;
uint16_t ADC_Now;
uint16_t ADC_Buffer[512];
static uint8_t index=0;
bool Frist_Edge_Detect=false;
uint8_t State_Edge=0;	
uint32_t Start_Time=0;
uint32_t Stop_Time=0;
float Period_Cycle=0;
volatile uint8_t capturing=0;
uint16_t N=0;
uint8_t UART_Frame[100];

float Frequency=0;
float Max=0;
float Min=0;
float Vpp=0;
float Duty_Cycle=0;
float RiseTime_us=0;
float FallTime_us=0;

osMessageQueueId_t Queue_ONE_ADC;
osMessageQueueId_t Queue_TWO_ADC;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI2_Init(void);
void Processing_Task(void *argument);
void TCP_Task(void *argument);
void Status_Task(void *argument);

/* USER CODE BEGIN PFP */
 uint16_t CheckSum (uint16_t *adc_data,uint16_t len)
 {
	 uint16_t crc=0;
	 for(int i=0;i<len;i++)
	 {
		 crc+=adc_data[i];
	 }
	 return crc;
 }
 
 float Find_Cross_Time(const uint16_t *buf,uint16_t len,float threshold,float Ts_us)
 {
	 for(int i=0;i<len-1;i++)
	 {
		 float v1=buf[i];
		 float v2=buf[i+1];
		 if(( v1<=threshold && v2>=threshold) || (v1>=threshold && v2<=threshold))
		 {
			 float Alpha=(threshold-v1)/(v2-v1);
			 if(Alpha<0.0f) Alpha=0;
			 if(Alpha>1.0f) Alpha=1;
			 return(i+Alpha)* Ts_us;
		 }
	 }
	 return 0;
 }
 
 parameter Get_ADC_Param(float Period ,uint16_t len,const uint16_t *buffer)
 {
	 parameter p;
	 //--------------------Frequency-------------------------
	 p.frequency= (float)(1/Period)*1000000;
	 //--------------------Max/Min/Vpp-------------------------
	 p.Max=buffer[0];
	 p.Min=buffer[0];
	 int high_edge=0;
	 for(int i=0;i<len;i++)
	 {
		 uint16_t val = buffer[i];
		 if(val>p.Max) p.Max= val;
		 if(val<p.Min) p.Min= val;
		 if(val >=ADC_Trigger) high_edge++;
	 }
	 float Scale = ((1 << ADC_Resolution )-1);
	 p.VMax = (p.Max/Scale)*ADC_VREF;
	 p.VMin = (p.Min/Scale)*ADC_VREF;
	 p.Vpp = p.VMax-p.VMin;
	 //--------------------Duty Cycle-------------------------
	 p.Duty=((float)high_edge / (float) len)* 100.0f ;
	 //--------------------Rise / Fall Time -------------------------
	 float Ts_us= Period / len ;
	 float thr10 = p.Min + 0.1f * ( p.Max - p.Min );
	 float thr90 = p.Min + 0.9f * ( p.Max - p.Min );
	 float t_cross_10 = Find_Cross_Time(buffer,len,thr10,Ts_us);
	 float t_cross_90 = Find_Cross_Time(buffer,len,thr90 ,Ts_us);
	 if(t_cross_10>0 && t_cross_90>0)
	 {
		 if(t_cross_90 > t_cross_10)
		 {
		 p.RiseTime_us= t_cross_90 - t_cross_10;
		 p.FallTime_us=0;
			 
		 }else if (t_cross_10 > t_cross_90)
		 {
		 p.FallTime_us= t_cross_10-t_cross_90;
		 p.RiseTime_us= 0;
		 }
	 }
	 
	 
	 
	 return p;
 }
 
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
	W5500Init();
	HAL_Delay(1000);
	TCP_Client_Init();

	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);
	HAL_TIM_Base_Start(&htim2);
	HAL_ADC_Start_DMA(&hadc1,(uint32_t*)&ADC_Now,1);
	
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT=0;
	DWT->CTRL |=DWT_CTRL_CYCCNTENA_Msk;
	
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
	sem_ADC_Done=osSemaphoreNew(1,0,NULL);
	sem_Edge_Detected=osSemaphoreNew(1,0,NULL);
	sem_Send_ADC_Done=osSemaphoreNew(1,0,NULL);
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of ADC_Queue_One */
 // ADC_Queue_OneHandle = osMessageQueueNew (16, sizeof(uint16_t), &ADC_Queue_One_attributes);
     Queue_ONE_ADC=osMessageQueueNew(1,50*sizeof(uint16_t),NULL);
  /* creation of ADC_Queue_Two */
  //ADC_Queue_TwoHandle = osMessageQueueNew (16, sizeof(uint16_t), &ADC_Queue_Two_attributes);
		 Queue_TWO_ADC=osMessageQueueNew(1,50*sizeof(uint16_t),NULL);
  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Processing_Laye */
  Processing_LayeHandle = osThreadNew(Processing_Task, NULL, &Processing_Laye_attributes);

  /* creation of TCP_Layer */
  TCP_LayerHandle = osThreadNew(TCP_Task, NULL, &TCP_Layer_attributes);

  /* creation of Status_Layer */
  Status_LayerHandle = osThreadNew(Status_Task, NULL, &Status_Layer_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_FALLING;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T2_TRGO;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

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
  htim1.Init.Prescaler = 95;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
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
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 500;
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
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 95;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 99;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_ENABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SPI2_CS_GPIO_Port, SPI2_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : SPI2_CS_Pin */
  GPIO_InitStruct.Pin = SPI2_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SPI2_CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{

		switch(State_Edge)
		{
			
			case 0:
				if(ADC_Prev < ADC_Trigger && ADC_Now >= ADC_Trigger)
	{
	 
		capturing=1;
		index=0;
		State_Edge=1;	
		Start_Time=DWT->CYCCNT;
	}		
			break;
	
	case 1:
				if(ADC_Now<ADC_Trigger)
				{
				 
					State_Edge=2;	
				}		
			break;
	
	    case 2:
				if(ADC_Prev < ADC_Trigger && ADC_Now >= ADC_Trigger)
      {
				
				uint32_t Stop_Time=DWT->CYCCNT;
				uint32_t Cycle=Stop_Time-Start_Time;
				Period_Cycle=(float)Cycle/(SystemCoreClock/1000000);
				capturing=0;
				State_Edge=0;
				N=index;
				osSemaphoreRelease(sem_ADC_Done);
			}
				break;
		}
		if(capturing ==1)
		{			
			ADC_Buffer[index++]=ADC_Now;
	  }
	  
		ADC_Prev=ADC_Now;
	 
	
}

void Send_Data(uint16_t data)
{
	
	
}
	PUTCHAR_PROTOTYPE
	{
	HAL_UART_Transmit(&huart1,(uint8_t*)&ch,1,100);
		
		return ch;
		
	}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_Processing_Task */
/**
  * @brief  Function implementing the Processing_Laye thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Processing_Task */
void Processing_Task(void *argument)
{
  /* USER CODE BEGIN 5 */
	
	//HAL_ADC_Start_DMA(&hadc1,(uint32_t*)&ADC_Now,1);
	uint8_t currentFlag=0;
  /* Infinite loop */
  for(;;)
  {
		osSemaphoreAcquire(sem_ADC_Done,osWaitForever);
		HAL_ADC_Stop_DMA(&hadc1);
		HAL_TIM_Base_Stop(&htim2);
		DWT->CYCCNT=0;
		 parameter p = Get_ADC_Param(Period_Cycle,N,ADC_Buffer);
		
		float param[7]={
			p.frequency,
			p.VMax,
			p.VMin,
			p.Vpp,
			p.Duty,
			p.RiseTime_us,
			p.FallTime_us
		};
		
		 uint8_t sn_sr_status = getSn_SR(sock_Num);
		 Frequency = (float)p.frequency;
		 Max = (float)p.VMax;
		 Min = (float)p.VMin;
	 	 Vpp = (float)p.Vpp;
	   Duty_Cycle =(float)p.Duty;
		 RiseTime_us=(float)p.RiseTime_us;
		 FallTime_us=(float)p.FallTime_us;
		
		UART_Frame[0]=0xAA;
		UART_Frame[1]=3+sizeof(param);
		UART_Frame[2]=0x02;
		UART_Frame[3]=(uint8_t)sn_sr_status;
		memcpy(&UART_Frame[4],param,sizeof(param));
		osMessageQueuePut(Queue_ONE_ADC,ADC_Buffer,0,0);

  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_TCP_Task */
/**
* @brief Function implementing the TCP_Layer thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_TCP_Task */
void TCP_Task(void *argument)
{
  /* USER CODE BEGIN TCP_Task */
	uint16_t currentBuf[N];
	
  /* Infinite loop */
  for(;;)
  {
   			if(osMessageQueueGet(Queue_ONE_ADC,currentBuf,NULL,osWaitForever)==osOK)
			{

    int frame_len=3+2*N;
    frame_1 frame;
	  frame.header=0x7B;
	  frame.length= N;
	  frame.type=0x01;//ADC CH 1
		TCP_Buffer[0]=frame.header;
		TCP_Buffer[1]=frame.length;
		TCP_Buffer[2]=frame.type;
		int cntr=3;
		for(int i=0;i<N;i++)
		{
		TCP_Buffer[cntr++]=(uint8_t)(ADC_Buffer[i] & 0XFF);
		TCP_Buffer[cntr++]=(uint8_t)(ADC_Buffer[i] >> 8);
		}	
				
		  if(Tcp_Con_Status) send(sock_Num,TCP_Buffer,frame_len);
		  HAL_UART_Transmit(&huart1,UART_Frame,4+sizeof(UART_Frame),100);
		  osDelay(50);
			HAL_TIM_Base_Start(&htim2);
	    HAL_ADC_Start_DMA(&hadc1,(uint32_t*)&ADC_Now,1);
	}	
   
		  

  }
  /* USER CODE END TCP_Task */
}

/* USER CODE BEGIN Header_Status_Task */
/**
* @brief Function implementing the Status_Layer thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Status_Task */
void Status_Task(void *argument)
{
  /* USER CODE BEGIN Status_Task */
	
  /* Infinite loop */
  for(;;)
  {
		Tcp_Con_Status = Connection_Check();
		osDelay(200);
		//HAL_UART_Transmit(&huart1,UART_Frame,3,100);
		
		
		 

  }
  /* USER CODE END Status_Task */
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
