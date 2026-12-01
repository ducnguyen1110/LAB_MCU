#include "main.h"
/* USER CODE BEGIN Includes */
#include "command_parser.h"
#include "uart_communication.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PD */

#define RX_CAPACITY 30U
#ifndef LAB5_CALIBRATE_ADC
#define LAB5_CALIBRATE_ADC 0
#endif
#define LAB5_PROTOCOL 0
#define LAB5_LOOPBACK 1
#define LAB5_SENSOR 2
#ifndef LAB5_MODE
#define LAB5_MODE LAB5_PROTOCOL
#endif

/* USER CODE END PD */

UART_HandleTypeDef huart2;
ADC_HandleTypeDef hadc1;

/* USER CODE BEGIN PV */
static uint8_t incoming;
static uint8_t rx_buffer[RX_CAPACITY];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_lost;
/* USER CODE END PV */

void SystemClock_Config(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_GPIO_Init(void);

/* USER CODE BEGIN 0 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
    if (uart->Instance != USART2) {
        return;
    }
    uint8_t next = (rx_head + 1U) % RX_CAPACITY;
    if (next == rx_tail) {
        rx_lost = 1;
    } else {
        rx_buffer[rx_head] = incoming;
        rx_head = next;
    }
    HAL_UART_Receive_IT(uart, &incoming, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart->Instance == USART2) {
        rx_lost = 1;
        if (uart->RxState == HAL_UART_STATE_READY) {
            HAL_UART_Receive_IT(uart, &incoming, 1);
        }
    }
}

static void Process_Receive(void)
{
    while (1) {
        __disable_irq();
        if (rx_lost) {
            rx_tail = rx_head;
            rx_lost = 0;
            CommandParser_Reset();
        }
        if (rx_tail == rx_head) {
            __enable_irq();
            return;
        }
        uint8_t byte = rx_buffer[rx_tail];
        rx_tail = (rx_tail + 1U) % RX_CAPACITY;
        __enable_irq();

        if (LAB5_MODE == LAB5_LOOPBACK) {
            HAL_UART_Transmit(&huart2, &byte, 1, 50);
        } else if (LAB5_MODE == LAB5_PROTOCOL) {
            UARTCommunication_OnCommand(CommandParser_Feed(byte));
        }
    }
}

/* USER CODE END 0 */

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();
    /* USER CODE BEGIN 2 */
    if (LAB5_CALIBRATE_ADC && HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
        Error_Handler();
    }
    if (HAL_UART_Receive_IT(&huart2, &incoming, 1) != HAL_OK) {
        Error_Handler();
    }

    uint32_t last_blink = HAL_GetTick();
    /* USER CODE END 2 */
    /* USER CODE BEGIN WHILE */
    while (1) {
        /* USER CODE END WHILE */
        /* USER CODE BEGIN 3 */
        Process_Receive();
        if (LAB5_MODE == LAB5_PROTOCOL) {
            UARTCommunication_Poll();
        }
        uint32_t now = HAL_GetTick();
        if (now - last_blink >= 500U) {
            last_blink = now;
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
            if (LAB5_MODE == LAB5_SENSOR) {
                UARTCommunication_ReportSensor();
            }
        }
    }
    /* USER CODE END 3 */
}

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


static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef channel = {0};
    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }
    channel.Channel = ADC_CHANNEL_0;
    channel.Rank = ADC_REGULAR_RANK_1;
    channel.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &channel) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    gpio.Pin = GPIO_PIN_5;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);
}

void Error_Handler(void)
{
    __disable_irq();
    for (;;) {
    }
}

