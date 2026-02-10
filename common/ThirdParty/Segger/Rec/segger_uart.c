/**********************************************************
*          SEGGER MICROCONTROLLER SYSTEME GmbH
*   Solutions for real time microcontroller applications
***********************************************************
File    : HIF_UART.c
Purpose : Terminal control for Flasher using USART1 on PA9/PA10
--------- END-OF-HEADER ---------------------------------*/


#include "SEGGER_SYSVIEW.h"

#if (SEGGER_UART_REC == 1)
#include "SEGGER_RTT.h"
#include "stm32l4xx.h"

#define OS_FSYS             32000000L   
#define RCC_BASE_ADDR       0x40021000
#define GPIO_BASE_ADDR      0x48000000  // GPIOA (PA2/PA3)
#define USART_BASE_ADDR     0x40004400  // USART2

// --- Offsety Rejestrów RCC ---
#define OFF_AHB2ENR         0x4C        // GPIO Clock Enable
#define OFF_APB1ENR1        0x58        // USART2 Clock Enable

// --- Mapowanie Rejestrów RCC ---
#define RCC_AHB2ENR         *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_AHB2ENR)
#define RCC_APB1ENR1        *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_APB1ENR1)

// --- Mapowanie Rejestrów GPIO (GPIOA) ---
#define GPIO_MODER          *(volatile uint32_t*)(GPIO_BASE_ADDR + 0x00)
#define GPIO_AFRL           *(volatile uint32_t*)(GPIO_BASE_ADDR + 0x20) 

// --- Mapowanie Rejestrów USART (USART2) ---
#define USART_ISR           *(volatile uint32_t*)(USART_BASE_ADDR + 0x1C)
#define USART_RDR           *(volatile uint32_t*)(USART_BASE_ADDR + 0x24)
#define USART_TDR           *(volatile uint32_t*)(USART_BASE_ADDR + 0x28)
#define USART_BRR           *(volatile uint32_t*)(USART_BASE_ADDR + 0x0C)
#define USART_CR1           *(volatile uint32_t*)(USART_BASE_ADDR + 0x00)
#define USART_CR2           *(volatile uint32_t*)(USART_BASE_ADDR + 0x04)
#define USART_CR3           *(volatile uint32_t*)(USART_BASE_ADDR + 0x08)

// --- Parametry Przerwań i Pinów ---
#define USART_IRQn          USART2_IRQn  // Przerwanie dla USART2
#define GPIO_UART_TX_BIT    2            // PA2
#define GPIO_UART_RX_BIT    3            // PA3
#define UART_BASECLK        OS_FSYS      // PCLK1 = HCLK 

// --- Bity Flag USART (L4) ---
#define USART_RXNE          5
#define USART_TC            6
#define USART_TXE           7
#define USART_TXEIE         7
#define USART_RXNEIE        5

// Parametry PIN-ów (PB10, PB11)
#define UART_BASECLK        OS_FSYS 

typedef void UART_ON_RX_FUNC(uint8_t Data);
typedef int  UART_ON_TX_FUNC(uint8_t* pChar);

typedef UART_ON_TX_FUNC* UART_ON_TX_FUNC_P;
typedef UART_ON_RX_FUNC* UART_ON_RX_FUNC_P;


static UART_ON_RX_FUNC_P _cbOnRx;
static UART_ON_TX_FUNC_P _cbOnTx;


void HIF_UART_Init(uint32_t Baudrate, UART_ON_TX_FUNC_P cbOnTx, UART_ON_RX_FUNC_P cbOnRx);


#define _SERVER_HELLO_SIZE        (4)
#define _TARGET_HELLO_SIZE        (4)

static const U8 _abHelloMsg[_TARGET_HELLO_SIZE] = { 'S', 'V', (SEGGER_SYSVIEW_VERSION / 10000), (SEGGER_SYSVIEW_VERSION / 1000) % 10 };  // "Hello" message expected by SysView: [ 'S', 'V', <PROTOCOL_MAJOR>, <PROTOCOL_MINOR> ]

static struct {
  U8         NumBytesHelloRcvd;
  U8         NumBytesHelloSent;
  int        ChannelID;
} _SVInfo = {0,0,1};

static void _StartSysView(void) {
  int r;

  r = SEGGER_SYSVIEW_IsStarted();
  if (r == 0) {
    SEGGER_SYSVIEW_Start();
  }
}

static void _cbOnUARTRx(U8 Data) {
  if (_SVInfo.NumBytesHelloRcvd < _SERVER_HELLO_SIZE) {  
    _SVInfo.NumBytesHelloRcvd++;
    goto Done;
  }
  _StartSysView();
  SEGGER_RTT_WriteDownBuffer(_SVInfo.ChannelID, &Data, 1);  
Done:
  return;
}

static int _cbOnUARTTx(U8* pChar) {
  int r;

  if (_SVInfo.NumBytesHelloSent < _TARGET_HELLO_SIZE) {  
    *pChar = _abHelloMsg[_SVInfo.NumBytesHelloSent];
    _SVInfo.NumBytesHelloSent++;
    r = 1;
    goto Done;
  }
  r = SEGGER_RTT_ReadUpBufferNoLock(_SVInfo.ChannelID, pChar, 1);
  if (r < 0) {  // Failed to read from up buffer?
    r = 0;
  }
Done:
  return r;
}

void SEGGER_UART_init(U32 baud)
{
	HIF_UART_Init(baud, _cbOnUARTTx, _cbOnUARTRx);
}


/*********************************************************************
*
*       HIF_UART_WaitForTxEnd
*/
void HIF_UART_WaitForTxEnd(void) {
  while ((USART_ISR & (1 << USART_TXE)) == 0);
  while ((USART_ISR & (1 << USART_TC)) == 0);

}

/*********************************************************************
*
*       HIF_UART_EnableTXEInterrupt()
*/
void HIF_UART_EnableTXEInterrupt(void) {
  USART_CR1 |= (1 << USART_TXEIE);
}

/*********************************************************************
*
*       HIF_UART_Init()
*/
void HIF_UART_Init(uint32_t Baudrate, UART_ON_TX_FUNC_P cbOnTx, UART_ON_RX_FUNC_P cbOnRx) {
  _cbOnRx = cbOnRx;
  _cbOnTx = cbOnTx;
  USART2->CR1 |= (1 << 5); // RXNEIE
  NVIC_SetPriority(USART2_IRQn, 6);
  NVIC_EnableIRQ(USART2_IRQn);
}

/*********************************************************************
*
*       USART2_IRQHandler
*/
void USART2_IRQHandler(void);
void USART2_IRQHandler(void) {
  int UsartStatus;
  uint8_t v;
  int r;

  UsartStatus = USART_ISR;

  // RX
  if (UsartStatus & (1 << USART_RXNE)) {
    v = (uint8_t)USART_RDR;
    if (_cbOnRx) {
       _cbOnRx(v);
    }
  }

  // TX
  if (UsartStatus & (1 << USART_TXE)) {
    if (_cbOnTx == NULL) {
      return;
    }
    r = _cbOnTx(&v);
    if (r == 0) {
      USART_CR1 &= ~(1UL << USART_TXEIE);
    } else {
      USART_TDR = v;
    }
  }
}

#endif
