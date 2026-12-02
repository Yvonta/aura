#pragma once

#include "commons.h"
#include "config.h"
#include "linkedlist.h"
#include "log.h"

#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int fd;
    uint8_t channel;
    BOOL state;
} LCUSRELAY;

/* Open a serial port (e.g. "/dev/ttyUSB0") at 9600 8N1.
 * Returns true on success, false on error. */
LCUSRELAY *LCUSRELAY_CREATE(const char *device, uint8_t channel);

/* Close the serial port and optionally turn the relay off first. */
void LCUSRELAY_DESTROY(LCUSRELAY *relay, BOOL turnofffirst);

/* Explicitly turn the relay on (true) or off (false). */
BOOL LCUSRELAY_SET(LCUSRELAY *relay, BOOL on);

/* Toggle the current known state of the relay. */
BOOL LCUSRELAY_TOGGLE(LCUSRELAY *relay);

/* Send a raw 4-byte command with calculated checksum. */
BOOL LCUSRELAY_SENDCMD(LCUSRELAY *relay, uint8_t channel, uint8_t state_byte);

