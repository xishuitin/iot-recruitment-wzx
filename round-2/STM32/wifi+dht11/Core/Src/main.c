/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * ??:
  * 1. PA0:?? LED ??
  * 2. PA1~PA4:??????
  * 3. USART1:?????????????
  * 4. DHT11:?? 2 ??????????
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usart.h"
#include "gpio.h"
#include "dht11.h"
#include <string.h>
#include <stdio.h>

/* Private define ------------------------------------------------------------*/
#define RX_BUF_LEN       32U
#define TX_BUF_LEN       64U
#define DHT_PERIOD_MS    2000U
#define FLOW_PERIOD_MS   300U

/* Private variables ---------------------------------------------------------*/
volatile uint32_t g_msTicks =0;
uint32_t millis(void)
{
	return g_msTicks; 
	}
/* UART ??:??????? */
static uint8_t rx_buf[RX_BUF_LEN];
static volatile uint8_t rx_len = 0;
static volatile uint8_t rx_overflow = 0;

/* ??????????????? */
static char cmd_buf[RX_BUF_LEN];
static volatile uint8_t cmd_pending = 0;

/* ????????????? */
static volatile uint8_t single_flag = 0;
static volatile uint8_t flow_flag = 0;

/* ??????,?????? */
static uint8_t flow_step = 0;

/* DHT11 ?? */
static uint8_t temp = 0;
static uint8_t humi = 0;
static uint8_t dht_read_ok = 0;

/* UART ???????:????????? */
static uint8_t tx_buf[TX_BUF_LEN];
static volatile uint8_t uart_tx_busy = 0;

/* ???? */
static uint32_t last_dht_time = 0;
static uint32_t last_flow_time = 0;
static uint32_t last_print_time = 0;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void Process_Command(void);
static void Update_LEDs(uint32_t now);
static void Update_DHT11(uint32_t now);
static void UART_SendTelemetry(void);
static void Update_Telemetry(uint32_t now);
/* Private user code ---------------------------------------------------------*/

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART1_UART_Init();
		MX_USART3_UART_Init();

    /* ??? DHT11 ? DWT ????? */
    DHT11_Init();
		HAL_UART_Transmit(&huart3,
                  (uint8_t *)"USART3 DEBUG START\r\n",
                  20,
                  100);

    /* ?? USART1 ??????? */
    if (HAL_UART_Receive_IT(&huart1, &rx_buf[0], 1) != HAL_OK)
    {
        Error_Handler();
    }

    last_dht_time = millis();
    last_flow_time = millis();
		last_print_time = millis();

    while (1)
    {
        uint32_t now = millis();

        /* 1. ?????????? */
        Process_Command();

        /* 2. ?? LED ???? */
        Update_LEDs(now);

        /* 3. ???? DHT11 ??????,???????? */
        Update_DHT11(now);
			
			Update_Telemetry(now);
    }
}

/* ?????????????? */
static void Process_Command(void)
{
    char local_cmd[RX_BUF_LEN];
    uint32_t primask;

    if (cmd_pending == 0U)
    {
        return;
    }

    /* ???:??????????????? */
    primask = __get_PRIMASK();
    __disable_irq();

    if (cmd_pending != 0U)
    {
        memcpy(local_cmd, cmd_buf, RX_BUF_LEN);
        local_cmd[RX_BUF_LEN - 1U] = '\0';
        cmd_pending = 0U;
    }
    else
    {
        local_cmd[0] = '\0';
    }

    if (primask == 0U)
    {
        __enable_irq();
    }

    if (strcmp(local_cmd, "CMD:LED_ON") == 0)
    {
        single_flag = 1U;
    }
    else if (strcmp(local_cmd, "CMD:LED_OFF") == 0)
    {
        single_flag = 0U;
    }
    else if (strcmp(local_cmd, "CMD:FLOW_ON") == 0)
    {
        flow_flag = 1U;
    }
    else if (strcmp(local_cmd, "CMD:FLOW_OFF") == 0)
    {
        flow_flag = 0U;
    }
}

/* LED ?????? */
static void Update_LEDs(uint32_t now)
{
    if (single_flag != 0U)
    {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
    }

    if (flow_flag != 0U)
    {
        if ((uint32_t)(now - last_flow_time) >= FLOW_PERIOD_MS)
        {
            last_flow_time = now;

            /* ??? PA1~PA4 */
            HAL_GPIO_WritePin(GPIOA,
                              GPIO_PIN_1 | GPIO_PIN_2 |
                              GPIO_PIN_3 | GPIO_PIN_4,
                              GPIO_PIN_RESET);

            /* ????????? LED */
            switch (flow_step)
            {
                case 0:
                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
                    break;

                case 1:
                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET);
                    break;

                case 2:
                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
                    break;

                case 3:
                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
                    break;

                default:
                    flow_step = 0U;
                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
                    break;
            }

            flow_step++;
            if (flow_step >= 4U)
            {
                flow_step = 0U;
            }
        }
    }
    else
    {
        HAL_GPIO_WritePin(GPIOA,
                          GPIO_PIN_1 | GPIO_PIN_2 |
                          GPIO_PIN_3 | GPIO_PIN_4,
                          GPIO_PIN_RESET);

        flow_step = 0U;
        last_flow_time = now;
    }
}

/* DHT11 ???? */
static void Update_DHT11(uint32_t now)
{
    /* ???????????;???????????? */
    DHT11_Task();

    /* ?? 2 ??????? */
    if ((uint32_t)(now - last_dht_time) >= DHT_PERIOD_MS)
    {
        if (DHT11_Start() == 0U)
        {
            last_dht_time = now;
        }
    }

    /* ???????????? */
    if (DHT11_IsReady() != 0U)
    {
        if (DHT11_GetData(&temp, &humi) == 0U)
        {
            dht_read_ok = 1U;
        }
        else
        {
            dht_read_ok = 0U;
        }


    }
}

static void Update_Telemetry(uint32_t now)
{
	if((uint32_t)(now - last_print_time)>=5000U)
	{
		last_print_time = now;
		
		UART_SendTelemetry();
	}
}
static void UART_SendTelemetry(void)
{
    char line[TX_BUF_LEN];
    int len;

    if (dht_read_ok != 0U)
    {
        len = snprintf(line, sizeof(line),
                       "DATA:T:%u,H:%u,step:%u\r\n",
                       (unsigned int)temp,
                       (unsigned int)humi,
                       (unsigned int)flow_step);
    }
    else
    {
        len = snprintf(line, sizeof(line),
                       "DHT_ERR,step:%u\r\n",
                       (unsigned int)flow_step);
    }

    if (len <= 0)
    {
        return;
    }

    if ((size_t)len >= sizeof(line))
    {
        len = sizeof(line) - 1;
    }

    /* USART3:????? */
    HAL_UART_Transmit(&huart3,
                      (uint8_t *)line,
                      (uint16_t)len,
                      100);

    /* USART1:????? ESP32 */
    if (uart_tx_busy != 0U)
    {
        return;
    }

    memcpy(tx_buf, line, (size_t)len);
    uart_tx_busy = 1U;

    if (HAL_UART_Transmit_IT(&huart1,
                             tx_buf,
                             (uint16_t)len) != HAL_OK)
    {
        uart_tx_busy = 0U;
    }
}

/* UART ????????? */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uint8_t ch = rx_buf[rx_len];

        if (ch == '\n')
        {
            if ((rx_overflow == 0U) && (cmd_pending == 0U))
            {
                size_t len;

                rx_buf[rx_len] = '\0';
                len = strlen((char *)rx_buf);

                /* ?? CRLF:????? '\r' */
                if ((len > 0U) && (rx_buf[len - 1U] == '\r'))
                {
                    rx_buf[len - 1U] = '\0';
                }

                memcpy(cmd_buf, rx_buf, RX_BUF_LEN);
                cmd_buf[RX_BUF_LEN - 1U] = '\0';
                cmd_pending = 1U;
            }

            /* ????,?????? */
            rx_len = 0U;
            rx_overflow = 0U;
            memset(rx_buf, 0, sizeof(rx_buf));
        }
        else
        {
            if (rx_len < (RX_BUF_LEN - 1U))
            {
                rx_len++;
            }
            else
            {
                /* ?????:????????,??????? */
                rx_overflow = 1U;
            }
        }

        /* ????????? */
        if (HAL_UART_Receive_IT(&huart1, &rx_buf[rx_len], 1) != HAL_OK)
        {
            /* ????? HAL_UART_ErrorCallback ?? */
        }
    }
}

/* UART ???????? */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uart_tx_busy = 0U;
    }
}

/* UART ????:?????????????? */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        (void)HAL_UART_AbortReceive_IT(&huart1);

        rx_len = 0U;
        rx_overflow = 0U;
        memset(rx_buf, 0, sizeof(rx_buf));

        (void)HAL_UART_Receive_IT(&huart1, &rx_buf[0], 1);
    }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

/* Error Handler */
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
