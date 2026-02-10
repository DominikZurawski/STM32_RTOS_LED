#ifndef SEGGER_UART_H
#define SEGGER_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void SEGGER_UART_init(uint32_t baud);
void HIF_UART_EnableTXEInterrupt(void);
void HIF_UART_WaitForTxEnd(void);

#ifdef __cplusplus
}
#endif

#endif // SEGGER_UART_H
