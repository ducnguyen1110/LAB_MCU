#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdint.h>

typedef enum { COMMAND_NONE, COMMAND_RST, COMMAND_OK } LabCommand;

void CommandParser_Reset(void);
LabCommand CommandParser_Feed(uint8_t byte);

#endif
