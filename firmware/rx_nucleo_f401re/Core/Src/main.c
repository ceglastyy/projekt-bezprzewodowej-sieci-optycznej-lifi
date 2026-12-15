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
/* Tryby pracy odbiornika (zmiana krotkim nacisnieciem B1 lub klawiszem 'm') */
typedef enum
{
  MODE_RELAY = 0,   /* mostek: Li-Fi (USART1) -> PC (USART2), surowe bajty        */
  MODE_HEX,         /* podglad HEX odbieranych bajtow, '!' = blad ramki/szum       */
  MODE_BER_0x55,    /* pomiar BER dla trybu TX "TEST 0x55"                         */
  MODE_BER_TEXT,    /* pomiar BER dla trybu TX "TEST TEKST" (linie z licznikiem)  */
  MODE_COUNT
} RxMode;

/* Statystyki odbioru (zerowane przy zmianie trybu / predkosci / klawiszem 'r') */
typedef struct
{
  uint32_t bytes;        /* odebrane bajty (lacznie z bajtami z bledami)     */
  uint32_t t_first;      /* HAL_GetTick() pierwszego bajtu                   */
  uint32_t t_last;       /* HAL_GetTick() ostatniego bajtu                   */
  uint32_t fe;           /* bledy ramki (brak bitu stopu)                    */
  uint32_t ne;           /* bledy szumu (niezgodne probki bitu)              */
  uint32_t ore;          /* przepelnienie sprzetowe USART1                   */
  uint32_t breaks;       /* 0x00 + blad ramki = zanik swiatla (break)         */
  uint32_t bits;         /* bity porownane z wzorcem (tryby BER)             */
  uint32_t bit_errs;     /* bledne bity                                       */
  uint32_t bad_bytes;    /* bledne bajty                                      */
  uint32_t lines_ok;     /* tryb TEKST: linie bez bledow                     */
  uint32_t lines_bad;    /* tryb TEKST: linie z bledami bitowymi             */
  uint32_t lines_len;    /* tryb TEKST: linie o zlej dlugosci (nie liczone do BER) */
  uint32_t lines_lost;   /* tryb TEKST: linie brakujace (luka w numeracji)   */
  uint32_t resync;       /* tryb TEKST: utrata synchronizacji                */
} RxStats;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RB_SIZE            4096u   /* bufor Li-Fi -> PC, potega 2 */
#define BTN_DEBOUNCE_MS    30u
#define BTN_LONG_MS        1000u   /* dlugie nacisniecie B1 = zmiana predkosci USART1 */
#define STATS_PERIOD_MS    1000u   /* raport w trybach BER co 1 s */
#define LED_IDLE_MS        50u     /* po tylu ms ciszy LD2 pokazuje stan swiatla na D2 */
#define RELAY_CHUNK        64u
#define TXT_LINE_MAX       128u
#define TXT_NUM_POS        14u     /* "LiFi TX test #" ma 14 znakow, potem 5 cyfr */
#define TXT_NUM_DIGITS     5u

/* znaczniki bledow zapisywane razem z bajtem */
#define RXF_FE   0x01u
#define RXF_NE   0x02u
#define RXF_ORE  0x04u
#define RXF_PE   0x08u
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* Bufor kolowy: zapis w przerwaniu USART1 (Li-Fi), odczyt w petli glownej */
static volatile uint8_t  rb_data[RB_SIZE];
static volatile uint8_t  rb_flags[RB_SIZE];
static volatile uint16_t rb_head = 0;      /* zapisuje ISR   */
static volatile uint16_t rb_tail = 0;      /* czyta main()   */
static volatile uint32_t rb_overflow = 0;  /* zgubione bajty (bufor pelny) */
static uint8_t lifi_rx_byte;

/* Komendy z PC (USART2): jeden znak */
static uint8_t pc_rx_byte;
static volatile int16_t pc_cmd = -1;

static RxMode   rx_mode = MODE_RELAY;
static const uint32_t baud_table[] = { 2400u, 9600u, 19200u };
static uint8_t  baud_idx = 1;              /* start: 9600 bps (jak w .ioc i w TX) */
static RxStats  st;

/* Wzorzec linii z nadajnika - MUSI byc identyczny jak w firmware TX */
static const char txt_fmt[] = "LiFi TX test #%05lu ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789\r\n";
static char     txt_line[TXT_LINE_MAX];
static uint16_t txt_len = 0;
static bool     txt_synced = false;   /* widziano juz '\n' - poczatek linii znany */
static bool     txt_have_num = false; /* znany numer ostatniej linii             */
static uint32_t txt_num = 0;

static uint16_t hex_col = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void pc_print(const char *s);
static void pc_write(const uint8_t *d, uint16_t len);
static bool rb_pop(uint8_t *b, uint8_t *fl);
static void rb_flush(void);
static void lifi_rx_start(void);
static void stats_reset(void);
static void stats_print(void);
static void fmt_sci(char *out, size_t n, uint32_t num, uint32_t den);
static void process_relay(void);
static void process_hex(void);
static void process_ber55(void);
static void process_text(void);
static void text_eval_line(void);
static void set_mode(RxMode m);
static void set_baud(uint8_t idx);
static void button_poll(void);
static void pc_command_poll(void);
static void led_update(void);
static void print_banner(void);
static void print_help(void);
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
  /* PA10 (D2) z lekkim podciagnieciem: przy odlaczonym przewodzie linia = spoczynek (1) */
  {
    GPIO_InitTypeDef g = {0};
    g.Pin       = GPIO_PIN_10;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &g);
  }
  stats_reset();
  HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  lifi_rx_start();
  print_banner();

  uint32_t t_stats = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    button_poll();
    pc_command_poll();

    switch (rx_mode)
    {
      case MODE_RELAY:    process_relay(); break;
      case MODE_HEX:      process_hex();   break;
      case MODE_BER_0x55: process_ber55(); break;
      case MODE_BER_TEXT: process_text();  break;
      default:            set_mode(MODE_RELAY); break;
    }

    if ((rx_mode == MODE_BER_0x55 || rx_mode == MODE_BER_TEXT) &&
        (HAL_GetTick() - t_stats) >= STATS_PERIOD_MS)
    {
      t_stats = HAL_GetTick();
      stats_print();
    }

    led_update();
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
/* ---------------- Wyjscie do PC (USART2, 115200) ---------------- */
static void pc_write(const uint8_t *d, uint16_t len)
{
  HAL_UART_Transmit(&huart2, d, len, 10u + len);
}

static void pc_print(const char *s)
{
  pc_write((const uint8_t *)s, (uint16_t)strlen(s));
}

static void print_help(void)
{
  pc_print("B1 krotko : zmiana trybu (MOSTEK -> HEX -> BER 0x55 -> BER TEKST)\r\n"
           "B1 >1 s   : zmiana predkosci Li-Fi (2400 / 9600 / 19200 bps)\r\n"
           "Klawisze z PC: m=tryb  b=predkosc  1/2/3=2400/9600/19200  s=statystyki  r=zeruj  h=pomoc\r\n"
           "LD2: miga = odbior danych; w ciszy swieci = swiatlo na fotodiodzie (D2=1), zgaszona = brak swiatla\r\n");
}

static void print_banner(void)
{
  char buf[96];
  pc_print("\r\n=== Li-Fi ODBIORNIK (RX) NUCLEO-F401RE ===\r\n");
  print_help();
  snprintf(buf, sizeof buf, "USART1 (D2) = %lu bps 8-N-1, tryb: MOSTEK Li-Fi -> PC\r\n",
           (unsigned long)baud_table[baud_idx]);
  pc_print(buf);
}

/* ---------------- Bufor kolowy ---------------- */
static bool rb_pop(uint8_t *b, uint8_t *fl)
{
  if (rb_tail == rb_head)
  {
    return false;
  }
  *b  = rb_data[rb_tail];
  *fl = rb_flags[rb_tail];
  rb_tail = (uint16_t)((rb_tail + 1u) & (RB_SIZE - 1u));
  return true;
}

static void rb_flush(void)
{
  rb_tail = rb_head;
}

static void lifi_rx_start(void)
{
  HAL_UART_Receive_IT(&huart1, &lifi_rx_byte, 1);
}

/* Odbior bajtu: USART1 (Li-Fi) albo USART2 (komenda z PC) */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart1)
  {
    /* HAL ustawia ErrorCode PRZED wywolaniem tego callbacku dla bajtu z bledem;
       HAL_UART_Receive_IT() go potem zeruje, wiec czytamy go tutaj. */
    uint32_t ec = huart1.ErrorCode;
    uint8_t  fl = 0;
    if (ec & HAL_UART_ERROR_FE)  { fl |= RXF_FE;  }
    if (ec & HAL_UART_ERROR_NE)  { fl |= RXF_NE;  }
    if (ec & HAL_UART_ERROR_ORE) { fl |= RXF_ORE; }
    if (ec & HAL_UART_ERROR_PE)  { fl |= RXF_PE;  }

    uint16_t next = (uint16_t)((rb_head + 1u) & (RB_SIZE - 1u));
    if (next != rb_tail)
    {
      rb_data[rb_head]  = lifi_rx_byte;
      rb_flags[rb_head] = fl;
      rb_head = next;
    }
    else
    {
      rb_overflow++;
    }
    HAL_UART_Receive_IT(&huart1, &lifi_rx_byte, 1);
  }
  else if (huart == &huart2)
  {
    pc_cmd = pc_rx_byte;
    HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  }
}

/* Blad przerywajacy odbior (np. overrun bez danych) -> wznow odbior */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart1 && huart1.RxState == HAL_UART_STATE_READY)
  {
    lifi_rx_start();
  }
  else if (huart == &huart2 && huart2.RxState == HAL_UART_STATE_READY)
  {
    HAL_UART_Receive_IT(&huart2, &pc_rx_byte, 1);
  }
}

/* ---------------- Statystyki ---------------- */
static void stats_reset(void)
{
  memset(&st, 0, sizeof st);
  rb_overflow  = 0;
  txt_len      = 0;
  txt_synced   = false;
  txt_have_num = false;
  hex_col      = 0;
}

/* wspolne liczenie bledow sprzetowych dla kazdego odebranego bajtu */
static void stats_count(uint8_t b, uint8_t fl)
{
  uint32_t now = HAL_GetTick();
  if (st.bytes == 0u)
  {
    st.t_first = now;
  }
  st.t_last = now;
  st.bytes++;
  if (fl & RXF_FE)  { st.fe++;  }
  if (fl & RXF_NE)  { st.ne++;  }
  if (fl & RXF_ORE) { st.ore++; }
  if (b == 0x00u && (fl & RXF_FE))
  {
    st.breaks++;
  }
}

/* num/den w zapisie naukowym "m.mme-X" bez printf("%f") (newlib-nano) */
static void fmt_sci(char *out, size_t n, uint32_t num, uint32_t den)
{
  if (den == 0u)
  {
    snprintf(out, n, "-");
    return;
  }
  if (num == 0u)
  {
    snprintf(out, n, "0");
    return;
  }
  uint64_t a = num, b = den;
  int e = 0;
  while (a < b)        { a *= 10u; e--; }
  while (a >= 10u * b) { b *= 10u; e++; }
  uint32_t m = (uint32_t)((a * 100u + b / 2u) / b);   /* 100..1000 */
  if (m >= 1000u)
  {
    m /= 10u;
    e++;
  }
  snprintf(out, n, "%lu.%02lue%d", (unsigned long)(m / 100u), (unsigned long)(m % 100u), e);
}

static void stats_print(void)
{
  static const char *const names[MODE_COUNT] = { "MOSTEK", "HEX", "BER 0x55", "BER TEKST" };
  char buf[200];
  char ber[32], ber_max[24];
  uint32_t dt   = st.t_last - st.t_first;
  uint32_t rate = (dt > 0u) ? (uint32_t)(((uint64_t)(st.bytes - 1u) * 1000u) / dt) : 0u;
  bool light    = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET);

  snprintf(buf, sizeof buf,
           "\r\n[RX %s] %lu bps | %lu B (%lu B/s) | FE %lu NE %lu ORE %lu | przerwy %lu | bufor zgub. %lu | D2=%s\r\n",
           names[rx_mode], (unsigned long)baud_table[baud_idx],
           (unsigned long)st.bytes, (unsigned long)rate,
           (unsigned long)st.fe, (unsigned long)st.ne, (unsigned long)st.ore,
           (unsigned long)st.breaks, (unsigned long)rb_overflow,
           light ? "1 (swiatlo)" : "0 (BRAK swiatla)");
  pc_print(buf);

  if (rx_mode == MODE_BER_0x55 || rx_mode == MODE_BER_TEXT)
  {
    fmt_sci(ber, sizeof ber, st.bit_errs, st.bits);
    if (st.bit_errs == 0u && st.bits > 0u)
    {
      /* brak bledow: podaj gorne ograniczenie BER < 1/N */
      fmt_sci(ber_max, sizeof ber_max, 1u, st.bits);
      snprintf(ber, sizeof ber, "0 (< %s)", ber_max);
    }
    snprintf(buf, sizeof buf,
             "  bity: %lu bledne / %lu | bajty bledne: %lu | BER = %s\r\n",
             (unsigned long)st.bit_errs, (unsigned long)st.bits,
             (unsigned long)st.bad_bytes, ber);
    pc_print(buf);
  }
  if (rx_mode == MODE_BER_TEXT)
  {
    snprintf(buf, sizeof buf,
             "  linie: OK %lu | z bledami %lu | zla dlugosc %lu | utracone %lu | resync %lu\r\n",
             (unsigned long)st.lines_ok, (unsigned long)st.lines_bad,
             (unsigned long)st.lines_len, (unsigned long)st.lines_lost,
             (unsigned long)st.resync);
    pc_print(buf);
  }
}

/* ---------------- Tryby pracy ---------------- */
/* MOSTEK: surowe bajty do PC (np. odbior pliku w CoolTerm). Zanik swiatla (0x00 z
   bledem ramki) jest pomijany, zeby nie wstawiac zer do odbieranego pliku. */
static void process_relay(void)
{
  uint8_t chunk[RELAY_CHUNK];
  uint16_t n = 0;
  uint8_t b, fl;
  while (n < RELAY_CHUNK && rb_pop(&b, &fl))
  {
    stats_count(b, fl);
    if (b == 0x00u && (fl & RXF_FE))
    {
      continue;
    }
    chunk[n++] = b;
  }
  if (n > 0u)
  {
    pc_write(chunk, n);
  }
}

/* HEX: 16 bajtow w linii, '!' przed bajtem z bledem ramki/szumu */
static void process_hex(void)
{
  char out[RELAY_CHUNK * 4u + 4u];
  uint16_t n = 0;
  uint8_t b, fl;
  static const char hx[] = "0123456789ABCDEF";
  while (n < RELAY_CHUNK * 4u - 4u && rb_pop(&b, &fl))
  {
    stats_count(b, fl);
    out[n++] = (fl & (RXF_FE | RXF_NE)) ? '!' : ' ';
    out[n++] = hx[b >> 4];
    out[n++] = hx[b & 0x0Fu];
    if (++hex_col >= 16u)
    {
      hex_col = 0;
      out[n++] = '\r';
      out[n++] = '\n';
    }
  }
  if (n > 0u)
  {
    pc_write((uint8_t *)out, n);
  }
}

/* BER 0x55: kazdy bajt porownywany z 0x55 ('U').
   Uwaga: utraconych bajtow nie da sie tu wykryc - porownaj "B" z licznikiem TX. */
static void process_ber55(void)
{
  uint8_t b, fl;
  while (rb_pop(&b, &fl))
  {
    stats_count(b, fl);
    uint8_t diff = (uint8_t)(b ^ 0x55u);
    st.bits += 8u;
    if (diff != 0u || (fl & RXF_FE))
    {
      st.bad_bytes++;
    }
    st.bit_errs += (uint32_t)__builtin_popcount(diff);
  }
}

/* Ocena jednej linii z trybu TX "TEST TEKST" */
static void text_eval_line(void)
{
  char exp_line[80];
  int exp_len = snprintf(exp_line, sizeof exp_line, txt_fmt, 0UL);
  bool num_ok = (txt_len == (uint16_t)exp_len);
  uint32_t rx_num = 0;

  for (uint16_t i = 0; num_ok && i < TXT_NUM_DIGITS; i++)
  {
    char c = txt_line[TXT_NUM_POS + i];
    if (c < '0' || c > '9')
    {
      num_ok = false;
    }
    else
    {
      rx_num = rx_num * 10u + (uint32_t)(c - '0');
    }
  }

  if (txt_len != (uint16_t)exp_len)
  {
    /* zgubiony/dodany bajt albo uszkodzony '\n' - nie da sie porownac bit po bicie */
    st.lines_len++;
    if (txt_have_num)
    {
      txt_num++;
    }
    return;
  }

  uint32_t num;
  if (!txt_have_num)
  {
    if (!num_ok)
    {
      return;              /* czekamy na linie z czytelnym numerem */
    }
    num = rx_num;
    txt_have_num = true;
  }
  else
  {
    num = txt_num + 1u;
    if (num_ok && rx_num != num)
    {
      /* czy to przeklamanie cyfr (malo bitow roznicy), czy prawdziwa luka? */
      char cand[TXT_NUM_DIGITS + 1u];
      uint32_t d = 0;
      snprintf(cand, sizeof cand, "%05lu", (unsigned long)(num % 100000u));
      for (uint16_t i = 0; i < TXT_NUM_DIGITS; i++)
      {
        d += (uint32_t)__builtin_popcount((uint8_t)(cand[i] ^ txt_line[TXT_NUM_POS + i]));
      }
      if (d > 2u)
      {
        if (rx_num > num && (rx_num - num) < 1000u)
        {
          st.lines_lost += rx_num - num;
        }
        else
        {
          st.resync++;     /* np. restart nadajnika */
        }
        num = rx_num;
      }
    }
  }
  txt_num = num;

  snprintf(exp_line, sizeof exp_line, txt_fmt, (unsigned long)(num % 100000u));
  uint32_t errs = 0, bad = 0;
  for (uint16_t i = 0; i < txt_len; i++)
  {
    uint8_t diff = (uint8_t)((uint8_t)txt_line[i] ^ (uint8_t)exp_line[i]);
    if (diff != 0u)
    {
      bad++;
      errs += (uint32_t)__builtin_popcount(diff);
    }
  }
  st.bits      += (uint32_t)txt_len * 8u;
  st.bit_errs  += errs;
  st.bad_bytes += bad;
  if (bad == 0u)
  {
    st.lines_ok++;
  }
  else
  {
    st.lines_bad++;
  }
}

static void process_text(void)
{
  uint8_t b, fl;
  while (rb_pop(&b, &fl))
  {
    stats_count(b, fl);
    if (!txt_synced)
    {
      if (b == '\n')
      {
        txt_synced = true;   /* od nastepnego bajtu zaczyna sie pelna linia */
        txt_len = 0;
      }
      continue;
    }
    txt_line[txt_len++] = (char)b;
    if (b == '\n')
    {
      text_eval_line();
      txt_len = 0;
    }
    else if (txt_len >= TXT_LINE_MAX)
    {
      st.resync++;
      txt_synced = false;
      txt_len = 0;
    }
  }
}

static void set_mode(RxMode m)
{
  static const char *const names[MODE_COUNT] = {
    "MOSTEK Li-Fi -> PC (surowe bajty)",
    "HEX (podglad bajtow, ! = blad ramki)",
    "BER 0x55 (ustaw TX w tryb TEST 0x55)",
    "BER TEKST (ustaw TX w tryb TEST TEKST)"
  };
  char buf[128];

  if (rx_mode == MODE_BER_0x55 || rx_mode == MODE_BER_TEXT)
  {
    stats_print();           /* podsumowanie konczonego pomiaru */
  }
  rx_mode = m;
  rb_flush();
  stats_reset();
  snprintf(buf, sizeof buf, "\r\n[RX] tryb: %s | %lu bps\r\n",
           names[m], (unsigned long)baud_table[baud_idx]);
  pc_print(buf);
}

static void set_baud(uint8_t idx)
{
  char buf[96];
  baud_idx = (uint8_t)(idx % (sizeof baud_table / sizeof baud_table[0]));
  HAL_UART_AbortReceive(&huart1);
  huart1.Init.BaudRate = baud_table[baud_idx];
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  rb_flush();
  stats_reset();
  lifi_rx_start();
  snprintf(buf, sizeof buf, "\r\n[RX] predkosc Li-Fi: %lu bps (musi byc taka sama jak na TX!)\r\n",
           (unsigned long)baud_table[baud_idx]);
  pc_print(buf);
}

static void pc_command_poll(void)
{
  int16_t c = pc_cmd;
  if (c < 0)
  {
    return;
  }
  pc_cmd = -1;
  switch (c)
  {
    case 'm': case 'M': set_mode((RxMode)((rx_mode + 1) % MODE_COUNT)); break;
    case 'b': case 'B': set_baud((uint8_t)(baud_idx + 1u)); break;
    case '1':           set_baud(0); break;
    case '2':           set_baud(1); break;
    case '3':           set_baud(2); break;
    case 's': case 'S': stats_print(); break;
    case 'r': case 'R': rb_flush(); stats_reset(); pc_print("\r\n[RX] statystyki wyzerowane\r\n"); break;
    case 'h': case 'H': case '?': print_help(); break;
    default: break;
  }
}

/* LD2: w trakcie odbioru miga z kazdym bajtem; po LED_IDLE_MS ciszy pokazuje
   poziom na D2 (swieci = swiatlo nad progiem komparatora). Pomaga przy
   ustawianiu potencjometru i przy tescie MIGANIE z nadajnika. */
static void led_update(void)
{
  static uint32_t last_bytes = 0;
  static uint32_t t_act = 0;
  uint32_t now = HAL_GetTick();

  if (st.bytes != last_bytes)
  {
    last_bytes = st.bytes;
    t_act = now;
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
  }
  else if ((now - t_act) >= LED_IDLE_MS)
  {
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10));
  }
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
      set_baud((uint8_t)(baud_idx + 1u));
    }
    else
    {
      set_mode((RxMode)((rx_mode + 1) % MODE_COUNT));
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
