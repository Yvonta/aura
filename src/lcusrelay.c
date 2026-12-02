#include "lcusrelay.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define LCUS_HEADER 0xA0

BOOL configure_serial_9600_8n1(int fd) {
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty) != 0) {
        return FALSE;
    }

    cfsetospeed(&tty, B9600);
    cfsetispeed(&tty, B9600);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8 | CLOCAL | CREAD;
    tty.c_cflag &= ~(PARENB | CSTOPB | CRTSCTS);

    tty.c_iflag &= ~(IXON | IXOFF | IXANY | IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);
    tty.c_lflag = 0;
    tty.c_oflag = 0;

    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 1;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        return FALSE;
    }

    tcflush(fd, TCIOFLUSH);
    return TRUE;
}

BOOL write_all(int fd, const uint8_t *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return FALSE;
        }
        if (n == 0) {
            return FALSE;
        }
        total += (size_t)n;
    }
    return TRUE;
}

LCUSRELAY *LCUSRELAY_CREATE(const char *device, uint8_t channel) 
{
    if(!device || channel == 0) 
    {
      return NULL;
    }
    
    LCUSRELAY *relay = malloc(sizeof(LCUSRELAY));
    if(!relay)
    {
      return NULL;
    }
    memset(relay, 0, sizeof(LCUSRELAY));
    relay->fd = -1;
    relay->channel = channel;
    relay->state = FALSE;

    int fd = open(device, O_RDWR | O_NOCTTY);
    if (fd < 0) 
    {
      free(relay);
      return NULL;
    }

    if (!configure_serial_9600_8n1(fd)) 
    {
      close(fd);
      free(relay);
      return NULL;
    }

    relay->fd = fd;
    return relay;
}

void LCUSRELAY_DESTROY(LCUSRELAY *relay, BOOL turn_off_first) {
    if (!relay) {
        return;
    }

    if (relay->fd >= 0) {
        if (turn_off_first) {
            LCUSRELAY_SET(relay, FALSE);
        }
        close(relay->fd);
        relay->fd = -1;
    }

    relay->state = FALSE;
    
    free(relay);
}

BOOL LCUSRELAY_SENDCMD(LCUSRELAY *relay, uint8_t channel, uint8_t state_byte) {
    if (!relay || relay->fd < 0) 
    {
        return FALSE;
    }
    
    if(relay->state == (state_byte != 0x00))
    {
       return TRUE;
    }

    uint8_t packet[4];
    packet[0] = LCUS_HEADER;
    packet[1] = channel;
    packet[2] = state_byte;
    packet[3] = (uint8_t)(packet[0] + packet[1] + packet[2]);

    if (!write_all(relay->fd, packet, sizeof(packet))) {
        return FALSE;
    }

    relay->state = (state_byte != 0x00);
    return TRUE;
}

BOOL LCUSRELAY_SET(LCUSRELAY *relay, BOOL on) {
    if (!relay) {
        return FALSE;
    }
    return LCUSRELAY_SENDCMD(relay, relay->channel, on ? 0x01 : 0x00);
}

BOOL LCUSRELAY_TOGGLE(LCUSRELAY *relay) {
    if (!relay) {
        return FALSE;
    }
    return LCUSRELAY_SET(relay, !relay->state);
}
