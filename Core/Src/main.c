#include "main.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>

typedef struct {
  const char   *label;
  GPIO_TypeDef *port;
  uint16_t      pin;
  uint32_t      period_ms;
  osThreadId_t *handle;
} led_task_info_t;

typedef struct {
  volatile bool     on;
  volatile uint32_t last_run_ms;
  volatile uint32_t count;
} led_task_state_t;

#define LED_TASK_COUNT          5U

#define TASK1_PERIOD_MS         500U
#define TASK2_PERIOD_MS         1000U
#define TASK3_PERIOD_MS         1500U
#define TASK4_PERIOD_MS         2000U
#define TASK5_PERIOD_MS         2500U

UART_HandleTypeDef huart2;

osThreadId_t task1Handle;
const osThreadAttr_t task1_attributes = {
  .name = "task1",
  .stack_size = 160 * 4,
  .priority = (osPriority_t) osPriorityNormal, // Green 1 (2nd priority)
};

osThreadId_t task2Handle;
const osThreadAttr_t task2_attributes = {
  .name = "task2",
  .stack_size = 160 * 4,
  .priority = (osPriority_t) osPriorityNormal, // Green 2 (2nd priority)
};

osThreadId_t task3Handle;
const osThreadAttr_t task3_attributes = {
  .name = "task3",
  .stack_size = 160 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal, // Red (1st priority)
};

osThreadId_t task4Handle;
const osThreadAttr_t task4_attributes = {
  .name = "task4",
  .stack_size = 160 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal, // Blue 1 (3rd priority)
};

osThreadId_t task5Handle;
const osThreadAttr_t task5_attributes = {
  .name = "task5",
  .stack_size = 160 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal, // Blue 2 (3rd priority)
};

static const led_task_info_t led_tasks[LED_TASK_COUNT] = {
  { "green1", LED1_GPIO_Port, LED1_Pin, TASK1_PERIOD_MS, &task1Handle },
  { "green2", LED2_GPIO_Port, LED2_Pin, TASK2_PERIOD_MS, &task2Handle },
  { "red",    LED3_GPIO_Port, LED3_Pin, TASK3_PERIOD_MS, &task3Handle },
  { "blue1",  LED4_GPIO_Port, LED4_Pin, TASK4_PERIOD_MS, &task4Handle },
  { "blue2",  LED5_GPIO_Port, LED5_Pin, TASK5_PERIOD_MS, &task5Handle }
};

static led_task_state_t led_state[LED_TASK_COUNT];
static volatile uint8_t running_task_idx = 0U;
static volatile bool    has_led_run = false;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
void StartTask1(void *argument);
void StartTask2(void *argument);
void StartTask3(void *argument);
void StartTask4(void *argument);
void StartTask5(void *argument);

static void run_led_task(uint8_t idx)
{
  uint32_t next_wake_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

  for (;;)
  {
    next_wake_ms += led_tasks[idx].period_ms;
    if (osDelayUntil(pdMS_TO_TICKS(next_wake_ms)) != osOK)
    {
      next_wake_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    }

    bool next_on = !led_state[idx].on;
    HAL_GPIO_WritePin(led_tasks[idx].port, led_tasks[idx].pin,
                      next_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    led_state[idx].on = next_on;
    led_state[idx].last_run_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    led_state[idx].count++;
    running_task_idx = idx;
    has_led_run = true;
  }
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART2_UART_Init();

  osKernelInitialize();

  task1Handle = osThreadNew(StartTask1, NULL, &task1_attributes);
  task2Handle = osThreadNew(StartTask2, NULL, &task2_attributes);
  task3Handle = osThreadNew(StartTask3, NULL, &task3_attributes);
  task4Handle = osThreadNew(StartTask4, NULL, &task4_attributes);
  task5Handle = osThreadNew(StartTask5, NULL, &task5_attributes);

  osKernelStart();

  while (1)
  {
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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

static void MX_USART2_UART_Init(void)
{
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
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, LD2_Pin|LED4_Pin|LED5_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, LED3_Pin|LED2_Pin|LED1_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LD2_Pin|LED4_Pin|LED5_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LED3_Pin|LED2_Pin|LED1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void StartTask1(void *argument)
{
  (void)argument;
  run_led_task(0U);
}

void StartTask2(void *argument)
{
  (void)argument;
  run_led_task(1U);
}

void StartTask3(void *argument)
{
  (void)argument;
  run_led_task(2U);
}

void StartTask4(void *argument)
{
  (void)argument;
  run_led_task(3U);
}

void StartTask5(void *argument)
{
  (void)argument;
  run_led_task(4U);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM5)
  {
    HAL_IncTick();
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif
