
#include "dht11.h"

/* DHT11 ???? */
typedef enum
{
    DHT_IDLE = 0,
    DHT_START_LOW,
    DHT_RELEASE_WAIT,
    DHT_WAIT_RESP_LOW,
    DHT_WAIT_RESP_HIGH,
    DHT_WAIT_FIRST_LOW,
    DHT_WAIT_BIT_HIGH,
    DHT_WAIT_BIT_FALL,
    DHT_FINISH,
    DHT_ERROR
} DHT11_State;

/* ???? */
static DHT11_State dht_state = DHT_IDLE;

static uint8_t dht_buf[5];
static uint8_t bit_count = 0;

static uint32_t dht_time = 0;
static uint8_t dht_ready = 0;
static uint8_t dht_result = 1;

static uint8_t dht_temp = 0;
static uint8_t dht_humi = 0;

/* DWT???? */
static uint32_t micros(void)
{
    return DWT->CYCCNT / (SystemCoreClock / 1000000U);
}

/* ????,??????? */
static uint8_t time_elapsed(uint32_t start, uint32_t duration)
{
    return (uint32_t)(micros() - start) >= duration;
}

/* PA7???? */
static void DHT11_IO_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

/* PA7???? */
static void DHT11_IO_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

/* ??? */
void DHT11_Init(void)
{
    /* ??DWT??? */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    DHT11_IO_IN();

    dht_state = DHT_IDLE;
    dht_ready = 0;
}

/* ???? */
uint8_t DHT11_Start(void)
{
    if(dht_state != DHT_IDLE)
    {
        return 1;
    }

    dht_ready = 0;
    dht_result = 1;

    bit_count = 0;

    for(uint8_t i = 0; i < 5; i++)
    {
        dht_buf[i] = 0;
    }

    DHT11_IO_OUT();

    HAL_GPIO_WritePin(DHT11_PORT,
                      DHT11_PIN,
                      GPIO_PIN_RESET);

    dht_time = micros();

    dht_state = DHT_START_LOW;

    return 0;
}

/* ?????? */
void DHT11_Task(void)
{
    uint32_t now;

    switch(dht_state)
    {
        case DHT_IDLE:
            break;

        /* ????18ms */
        case DHT_START_LOW:

            if(time_elapsed(dht_time, 18000))
            {
                HAL_GPIO_WritePin(DHT11_PORT,
                                  DHT11_PIN,
                                  GPIO_PIN_SET);

                dht_time = micros();

                dht_state = DHT_RELEASE_WAIT;
            }

            break;

        /* ??30us????? */
        case DHT_RELEASE_WAIT:

            if(time_elapsed(dht_time, 30))
            {
                DHT11_IO_IN();

                dht_time = micros();

                dht_state = DHT_WAIT_RESP_LOW;
            }

            break;

        /* ?????????? */
        case DHT_WAIT_RESP_LOW:

            if(HAL_GPIO_ReadPin(DHT11_PORT,
                                DHT11_PIN) == GPIO_PIN_RESET)
            {
                dht_time = micros();
                dht_state = DHT_WAIT_RESP_HIGH;
            }
            else if(time_elapsed(dht_time, 100))
            {
                dht_state = DHT_ERROR;
            }

            break;

        /* ?????????? */
        case DHT_WAIT_RESP_HIGH:

            if(HAL_GPIO_ReadPin(DHT11_PORT,
                                DHT11_PIN) == GPIO_PIN_SET)
            {
                dht_time = micros();
                dht_state = DHT_WAIT_FIRST_LOW;
            }
            else if(time_elapsed(dht_time, 100))
            {
                dht_state = DHT_ERROR;
            }

            break;

        /* ???????????? */
        case DHT_WAIT_FIRST_LOW:

            if(HAL_GPIO_ReadPin(DHT11_PORT,
                                DHT11_PIN) == GPIO_PIN_RESET)
            {
                dht_time = micros();
                dht_state = DHT_WAIT_BIT_HIGH;
            }
            else if(time_elapsed(dht_time, 100))
            {
                dht_state = DHT_ERROR;
            }

            break;

        /* ???????? */
        case DHT_WAIT_BIT_HIGH:

            if(HAL_GPIO_ReadPin(DHT11_PORT,
                                DHT11_PIN) == GPIO_PIN_SET)
            {
                dht_time = micros();
                dht_state = DHT_WAIT_BIT_FALL;
            }
            else if(time_elapsed(dht_time, 100))
            {
                dht_state = DHT_ERROR;
            }

            break;

        /* ????????? */
        case DHT_WAIT_BIT_FALL:

            if(HAL_GPIO_ReadPin(DHT11_PORT,
                                DHT11_PIN) == GPIO_PIN_RESET)
            {
                now = micros();

                uint32_t high_time = now - dht_time;

                dht_buf[bit_count / 8] <<= 1;

                if(high_time > 45)
                {
                    dht_buf[bit_count / 8] |= 1;
                }

                bit_count++;

                if(bit_count >= 40)
                {
                    dht_state = DHT_FINISH;
                }
                else
                {
                    dht_time = now;
                    dht_state = DHT_WAIT_BIT_HIGH;
                }
            }
            else if(time_elapsed(dht_time, 100))
            {
                dht_state = DHT_ERROR;
            }

            break;

        /* ???? */
        case DHT_FINISH:

            if((uint8_t)(dht_buf[0] +
                         dht_buf[1] +
                         dht_buf[2] +
                         dht_buf[3]) == dht_buf[4])
            {
                dht_humi = dht_buf[0];
                dht_temp = dht_buf[2];

                dht_result = 0;
            }
            else
            {
                dht_result = 1;
            }

            dht_ready = 1;
            dht_state = DHT_IDLE;

            break;

        case DHT_ERROR:

            dht_result = 1;
            dht_ready = 1;
            dht_state = DHT_IDLE;

            break;

        default:

            dht_state = DHT_IDLE;
            break;
    }
}

/* ?????? */
uint8_t DHT11_IsReady(void)
{
    return dht_ready;
}

/* ???? */
uint8_t DHT11_GetData(uint8_t *temp, uint8_t *humi)
{
    if(dht_ready == 0)
    {
        return 1;
    }

    dht_ready = 0;

    if(dht_result != 0)
    {
        return 1;
    }

    *temp = dht_temp;
    *humi = dht_humi;

    return 0;
}
