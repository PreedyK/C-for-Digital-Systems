#include <stdint.h>

#define SERIAL_TXD (*(volatile uint8_t*)0x40000000)
#define SERIAL_READY (*(volatile uint32_t*)0x40000004)
#define SERIAL_RXD (*(volatile uint8_t*)0x40000008)
#define SERIAL_INTENSET (*(volatile uint32_t*)0x40000010)

#define SERIAL_TXD_IRQ
#define SERIAL_RXD_IRQ

#define BUFFER_SIZE 64

char tx_buffer[BUFFER_SIZE];
int tx_head = 0;
int tx_tail = 0;
int transmitting = 0;

char rx_buffer[BUFFER_SIZE];
int rx_head = 0;
int rx_tail = 0;

void serial_init(void) {
    tx_head = 0;
    tx_tail = 0;
    transmitting = 0;

    rx_head = 0;
    rx_tail = 0;

    SERIAL_INTENSET = (1 << SERIAL_RXD_IRQ);
}

void serial_write(char c) {
    int next = (tx_head + 1) % BUFFER_SIZE;

    if (next != tx_tail) {
        tx_buffer[tx_head] = c;
        tx_head = next;
    }

    if (!transmitting && tx_head != tx_tail) {
        transmitting = 1;

        if (SERIAL_READY) {
            SERIAL_TXD = tx_buffer[tx_tail];
            tx_tail = (tx_tail + 1) % BUFFER_SIZE;
        }
    }
}

void serial_tx_handler(void) {
    if (tx_head != tx_tail) {
        SERIAL_TXD = tx_buffer[tx_tail];
        tx_tail = (tx_tail + 1) % BUFFER_SIZE;
    } else {
        transmitting = 0;
    }
}

void serial_rx_handler(void) {
    char c = SERIAL_RXD;

    int next = (rx_head + 1) % BUFFER_SIZE;

    if (next != rx_tail) {
        rx_buffer[rx_head] = c;
        rx_head = next;
    }
}

int serial_read(char *buffer, int max_length) {
    int count = 0;

    if (max_length <= 0) {
        return 0;
    }

    while (count < max_length - 1) {
        while (rx_head == rx_tail) {
        }

        char c = rx_buffer[rx_tail];
        rx_tail = (rx_tail + 1) % BUFFER_SIZE;

        buffer[count++] = c;

        if (c == '\n') {
            break;
        }
    }

    buffer[count] = '\0';

    return count;
}
