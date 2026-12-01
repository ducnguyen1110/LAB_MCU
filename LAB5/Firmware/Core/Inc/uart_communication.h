#ifndef UART_COMMUNICATION_H
#define UART_COMMUNICATION_H

#include "command_parser.h"

void UARTCommunication_OnCommand(LabCommand command);
void UARTCommunication_Poll(void);
void UARTCommunication_ReportSensor(void);

#endif
