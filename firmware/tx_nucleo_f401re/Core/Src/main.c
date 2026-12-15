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
#include <string.h>
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* Tryby pracy nadajnika (zmiana krotkim nacisnieciem B1) */
typedef enum
{
  MODE_RELAY = 0,   /* mostek: PC (USART2) -> Li-Fi (USART1)                 */
  MODE_TEST_TEXT,   /* co 500 ms linia tekstu z licznikiem                   */
  MODE_TEST_0x55,   /* ciagle 0x55 ('U') = fala prostokatna baud/2 (kalibracja) */
  MODE_BLINK,       /* D8 jako GPIO: 1 s ON / 1 s OFF (test z Etapu 2)       */
  MODE_COUNT
} TxMode;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RB_SIZE            4096u   /* bufor PC -> Li-Fi, potega 2; miesci plik 1 kB z zapasem */
#define BTN_DEBOUNCE_MS    30u
#define BTN_LONG_MS        1000u   /* dlugie nacisniecie B1 = zmiana predkosci USART1 */
#define TEST_TEXT_PERIOD   500u
#define BLINK_HALF_PERIOD  1000u
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* Bufor kolowy: zapis w przerwaniu USART2, odczyt w petli glownej */
static volatile uint8_t  rb[RB_SIZE];
static volatile uint16_t rb_head = 0;      /* zapisuje ISR   */
static volatile uint16_t rb_tail = 0;      /* czyta main()   */
static volatile uint32_t rb_overflow = 0;  /* zgubione bajty */
static uint8_t pc_rx_byte;

static TxMode   tx_mode = MODE_RELAY;
static const uint32_t baud_table[] = { 2400u, 9600u, 19200u };
static uint8_t  baud_idx = 1;              /* start: 9600 bps (jak w .ioc) */
static uint32_t bytes_sent = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void pc_print(const char *s);
static bool rb_pop(uint8_t *b);
static void rb_flush(void);
static void lifi_send(const uint8_t *data, uint16_t len);
static void lifi_wait_idle(void);
static void lifi_pin_uart(bool uart);
static void set_mode(TxMode m);
static void next_baud(void);
static void button_poll(void);
static void print_banner(void);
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
  HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  print_banner();

  uint32_t t_test  = HAL_GetTick();
  uint32_t t_blink = HAL_GetTick();
  uint32_t test_cnt = 0;
  bool     blink_on = false;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    button_poll();

    switch (tx_mode)
    {
      case MODE_RELAY:
      {
        uint8_t b;
        if (rb_pop(&b))
        {
          lifi_send(&b, 1);
          HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
        }
        break;
      }

      case MODE_TEST_TEXT:
        rb_flush();
        if (HAL_GetTick() - t_test >= TEST_TEXT_PERIOD)
        {
          char line[80];
          t_test = HAL_GetTick();
          int n = snprintf(line, sizeof line,
                           "LiFi TX test #%05lu ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789\r\n",
                           (unsigned long)test_cnt++);
          lifi_send((uint8_t *)line, (uint16_t)n);
          HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
        }
        break;

      case MODE_TEST_0x55:
      {
        rb_flush();
        static const uint8_t pattern[16] = "UUUUUUUUUUUUUUUU";
        lifi_send(pattern, sizeof pattern);
        break;
      }

      case MODE_BLINK:
        rb_flush();
        if (HAL_GetTick() - t_blink >= BLINK_HALF_PERIOD)
        {
          t_blink = HAL_GetTick();
          blink_on = !blink_on;
          GPIO_PinState st = blink_on ? GPIO_PIN_SET : GPIO_PIN_RESET;
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, st);   /* PA9 = 1 -> BC547B przewodzi -> LED swieci */
          HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, st);
        }
        break;

      default:
        set_mode(MODE_RELAY);
        break;
    }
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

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
  RCC_OscInitStruct.PLL.PLLQ = 7;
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
  huart1.Init.BaudRate = 9600;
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
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* ---------------- Komunikaty do PC (USART2, 115200) ---------------- */
static void pc_print(const char *s)
{
  HAL_UART_Transmit(&huart2, (const uint8_t *)s, (uint16_t)strlen(s), 200);
}

static void print_banner(void)
{
  char buf[160];
  pc_print("\r\n=== Li-Fi NADAJNIK (TX) NUCLEO-F401RE ===\r\n"
           "B1 krotko : zmiana trybu (MOSTEK -> TEST TEKST -> TEST 0x55 -> MIGANIE)\r\n"
           "B1 >1 s   : zmiana predkosci Li-Fi (2400 / 9600 / 19200 bps)\r\n");
  snprintf(buf, sizeof buf, "USART1 (D8) = %lu bps 8-N-1, tryb: MOSTEK PC -> Li-Fi\r\n",
           (unsigned long)baud_table[baud_idx]);
  pc_print(buf);
}

/* ---------------- Bufor kolowy ---------------- */
static bool rb_pop(uint8_t *b)
{
  if (rb_tail == rb_head)
  {
    return false;
  }
  *b = rb[rb_tail];
  rb_tail = (uint16_t)((rb_tail + 1u) & (RB_SIZE - 1u));
  return true;
}

static void rb_flush(void)
{
  rb_tail = rb_head;
}

/* Odbior bajtu z PC (przerwanie USART2) */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart2)
  {
    uint16_t next = (uint16_t)((rb_head + 1u) & (RB_SIZE - 1u));
    if (next != rb_tail)
    {
      rb[rb_head] = pc_rx_byte;
      rb_head = next;
    }
    else
    {
      rb_overflow++;
    }
    HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  }
}

/* Blad (np. overrun) -> wznow odbior, zeby mostek nie stanal */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart2)
  {
    HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  }
}

/* ---------------- Lacze Li-Fi (USART1 TX = D8/PA9) ---------------- */
static void lifi_send(const uint8_t *data, uint16_t len)
{
  /* timeout z zapasem dla 2400 bps (~4,2 ms/bajt) */
  HAL_UART_Transmit(&huart1, data, len, 10u + 5u * len);
  bytes_sent += len;
}

static void lifi_wait_idle(void)
{
  uint32_t t0 = HAL_GetTick();
  while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET && (HAL_GetTick() - t0) < 20u)
  {
  }
}

/* uart = true : PA9 jako USART1_TX (AF7), w spoczynku stan wysoki -> LED swieci
   uart = false: PA9 jako zwykle wyjscie GPIO (tryb MIGANIE) */
static void lifi_pin_uart(bool uart)
{
  GPIO_InitTypeDef g = {0};
  lifi_wait_idle();
  g.Pin   = GPIO_PIN_9;
  g.Pull  = GPIO_NOPULL;
  if (uart)
  {
    g.Mode      = GPIO_MODE_AF_PP;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART1;
  }
  else
  {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
  }
  HAL_GPIO_Init(GPIOA, &g);
}

static void set_mode(TxMode m)
{
  static const char *const names[MODE_COUNT] = {
    "MOSTEK PC -> Li-Fi",
    "TEST TEKST (linia co 500 ms)",
    "TEST 0x55 (fala prostokatna, kalibracja progu RX)",
    "MIGANIE D8 1 s ON / 1 s OFF (USART1 wylaczony)"
  };
  char buf[160];

  if (tx_mode == MODE_BLINK && m != MODE_BLINK)
  {
    lifi_pin_uart(true);
  }
  else if (m == MODE_BLINK && tx_mode != MODE_BLINK)
  {
    lifi_pin_uart(false);
  }
  rb_flush();
  tx_mode = m;
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);

  snprintf(buf, sizeof buf, "\r\n[TX] tryb: %s | %lu bps | wyslano %lu B | zgubiono %lu B\r\n",
           names[m], (unsigned long)baud_table[baud_idx],
           (unsigned long)bytes_sent, (unsigned long)rb_overflow);
  pc_print(buf);
}

static void next_baud(void)
{
  char buf[80];
  baud_idx = (uint8_t)((baud_idx + 1u) % (sizeof baud_table / sizeof baud_table[0]));
  lifi_wait_idle();
  huart1.Init.BaudRate = baud_table[baud_idx];
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  snprintf(buf, sizeof buf, "\r\n[TX] predkosc Li-Fi: %lu bps (ustaw to samo na RX!)\r\n",
           (unsigned long)baud_table[baud_idx]);
  pc_print(buf);
}

/* B1 (PC13) jest aktywny w stanie niskim; odpytywany w petli (bez EXTI) */
static void button_poll(void)
{
  static bool     stable_pressed = false;
  static bool     last_raw = false;
  static uint32_t t_change = 0;
  static uint32_t t_press  = 0;

  bool raw = (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET);
  uint32_t now = HAL_GetTick();

  if (raw != last_raw)
  {
    last_raw = raw;
    t_change = now;
  }
  if ((now - t_change) >= BTN_DEBOUNCE_MS && raw != stable_pressed)
  {
    stable_pressed = raw;
    if (stable_pressed)
    {
      t_press = now;
    }
    else if ((now - t_press) >= BTN_LONG_MS)
    {
      next_baud();
    }
    else
    {
      set_mode((TxMode)((tx_mode + 1) % MODE_COUNT));
    }
  }
}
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
