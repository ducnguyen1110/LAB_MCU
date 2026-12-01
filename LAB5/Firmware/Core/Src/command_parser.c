#include "command_parser.h"

typedef enum { WAIT_START, READ_BODY, DISCARD_BODY } ParserState;

static ParserState state;
static char body[3];
static uint8_t length;

void CommandParser_Reset(void)
{
    state = WAIT_START;
    length = 0;
}

LabCommand CommandParser_Feed(uint8_t byte)
{
    if (byte == '!') {
        state = READ_BODY;
        length = 0;
        return COMMAND_NONE;
    }
    if (state != READ_BODY) {
        return COMMAND_NONE;
    }
    if (byte == '#') {
        state = WAIT_START;
        if (length == 3U && body[0] == 'R' && body[1] == 'S' && body[2] == 'T') {
            return COMMAND_RST;
        }
        if (length == 2U && body[0] == 'O' && body[1] == 'K') {
            return COMMAND_OK;
        }
    } else if (length < sizeof(body)) {
        body[length++] = (char)byte;
    } else {
        state = DISCARD_BODY;
    }
    return COMMAND_NONE;
}
