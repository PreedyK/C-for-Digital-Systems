#include <stdint.h>
#define SERIAL_PID 4
#define SERIAL_PRINT 1

#define BUFFER_SIZE 64

#define SERIAL_TXD (*(volatile unsigned int*)0x40000000)
#define SERIAL_READY (*(volatile unsigned int*)0x40000004)
#define SERIAL_INTENSET (*(volatile unsigned int*)0x40000010)

char buffer[BUFFER_SIZE];

int head = 0;
int tail = 0;
int transmitting = 0;

typedef struct {
    char character;
    uint8_t padding[55];
} msg_serial_print;

void print(char* str) {
    message_t msg;
    
    while (*str != '\0') {
        msg.msg_type = SERIAL_PRINT;
        msg.serial_print.character = *str;

        send(SERIAL_PID, &msg);
        str++;
    }
}

void serial_process(void) {
    message_t msg;
    message_t irq_msg;

    irq_subscribe(SERIAL_TXD_IRQ);
    SERIAL_INTENSET = 1;

    while (1) {
        receive(ANY, &msg);
        if (msg.msg_type == SERIAL_PRINT) {
            char character = msg.serial_print.character;
            int next = (head + 1) % BUFFER_SIZE;

            while (next == tail) {
                receive(KERNEL_PID, &irq_msg);
                if (irq_msg.msg_type == SYS_IRQ && irq_msg.sys_irq.irq == SERIAL_TXD_IRQ) {
                    if(tail != head) {
                        SERIAL_TXD = buffer[tail];
                        tail = (tail + 1) % BUFFER_SIZE;
                    }
                }
            }

            buffer[head] = character;
            head = next;

            if (!transmitting) {
                while ((SERIAL_READY & 1) == 0){
                }
                transmitting = 1;
                SERIAL_TXD = buffer[tail];
                tail = (tail + 1) % BUFFER_SIZE;
            }
        }

        else if (msg.msg_type == SYS_IRQ && msg.sys_irq.irq == SERIAL_TXD_IRQ) {
            if (tail != head) {
                SERIAL_TXD = buffer[tail];
                tail = (tail + 1) % BUFFER_SIZE;
                
            } else {
                transmitting = 0;
            }
        }
    }
}
