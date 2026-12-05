#include "main.h"
#include "uart_communication.h"
#include <stdio.h>

#define ACK_TIMEOUT_MS 3000U

typedef enum { IDLE, WAIT_ACK } CommunicationState;

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef hadc1;
static CommunicationState state;
static char packet[16];
static uint16_t packet_length;
static uint32_t sent_at;

static HAL_StatusTypeDef ReadSensor(uint32_t *sample)
{
    HAL_StatusTypeDef status = HAL_ADC_Start(&hadc1);
    if (status == HAL_OK) {
        status = HAL_ADC_PollForConversion(&hadc1, 10);
        if (status == HAL_OK) {
            *sample = HAL_ADC_GetValue(&hadc1);
        }
        HAL_ADC_Stop(&hadc1);
    }
    return status;
}

static void SendPacket(void)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)packet, packet_length, 50);
    sent_at = HAL_GetTick();
}

void UARTCommunication_OnCommand(LabCommand command)
{
    if (state == WAIT_ACK) {
        if (command == COMMAND_OK) {
            state = IDLE;
        }
        return;
    }
    if (command == COMMAND_RST) {
        uint32_t sample;
        if (ReadSensor(&sample) == HAL_OK) {
            packet_length = (uint16_t)snprintf(packet, sizeof(packet),
                                               "!ADC=%lu#\r\n", (unsigned long)sample);
            SendPacket();
            state = WAIT_ACK;
        }
    }
}

void UARTCommunication_Poll(void)
{
    if (state == WAIT_ACK && HAL_GetTick() - sent_at >= ACK_TIMEOUT_MS) {
        SendPacket();
    }
}

void UARTCommunication_ReportSensor(void)
{
    uint32_t sample;
    char line[8];
    if (ReadSensor(&sample) == HAL_OK) {
        int length = snprintf(line, sizeof(line), "%lu\r\n", (unsigned long)sample);
        HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)length, 50);
    }
}
