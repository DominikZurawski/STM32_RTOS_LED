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

//USART1 configuration
// #define OS_FSYS 80000000L   // MCU core frequency of Flasher ARM Pro V4
// #define RCC_BASE_ADDR       0x40023800

// #define OFF_AHB1ENR         0x30        // AHB1 peripheral clock enable register
// #define OFF_APB1ENR         0x40        // APB1 peripheral clock enable register
// #define OFF_APB2ENR         0x44        // APB2 peripheral clock enable register

// #define RCC_AHB1ENR         *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_AHB1ENR)
// #define RCC_APB1ENR         *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_APB1ENR)
// #define RCC_APB2ENR         *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_APB2ENR)

// #define GPIOA_BASE_ADDR     0x40020000

// #define OFF_MODER           0x00        // GPIOx_MODER    (GPIO port mode register)
// #define OFF_OTYPER          0x04        // GPIOx_OTYPER   (GPIO port output type register)
// #define OFF_OSPEEDR         0x08        // GPIOx_OSPEEDR  (GPIO port output speed register)
// #define OFF_PUPDR           0x0C        // GPIOx_PUPDR    (GPIO port pull-up/pull-down register)
// #define OFF_IDR             0x10        // GPIOx_IDR      (GPIO port input data register)
// #define OFF_ODR             0x14        // GPIOx_ODR      (GPIO port output data register)
// #define OFF_BSRR            0x18        // GPIOx_BSRR     (GPIO port bit set/reset register)
// #define OFF_LCKR            0x1C        // GPIOx_LCKR     (GPIO port configuration lock register)
// #define OFF_AFRL            0x20        // GPIOx_AFRL     (GPIO alternate function low register)
// #define OFF_AFRH            0x24        // GPIOx_AFRH     (GPIO alternate function high register)

// #define USART1_BASE_ADDR    0x40011000
// #define USART2_BASE_ADDR    0x40004400

// #define OFF_SR              0x00        // Status register
// #define OFF_DR              0x04        // Data register
// #define OFF_BRR             0x08        // Baudrate register
// #define OFF_CR1             0x0C        // Control register 1
// #define OFF_CR2             0x10        // Control register 2
// #define OFF_CR3             0x14        // Control register 3


// #define UART_BASECLK        OS_FSYS / 2       // USART2 runs on APB1 clock
// #define GPIO_BASE_ADDR      GPIOA_BASE_ADDR
// #define USART_BASE_ADDR     USART2_BASE_ADDR
// #define GPIO_UART_TX_BIT    2                // USART2 TX: Pin pa2
// #define GPIO_UART_RX_BIT    3                 // USART2 RX: Pin pa3
// #define USART_IRQn          USART2_IRQn

// #define GPIO_MODER          *(volatile uint32_t*)(GPIO_BASE_ADDR + OFF_MODER)
// #define GPIO_AFRH           *(volatile uint32_t*)(GPIO_BASE_ADDR + OFF_AFRH)
// #define GPIO_AFRL           *(volatile uint32_t*)(GPIO_BASE_ADDR + OFF_AFRL)

// #define USART_SR            *(volatile uint32_t*)(USART_BASE_ADDR + OFF_SR)
// #define USART_DR            *(volatile uint32_t*)(USART_BASE_ADDR + OFF_DR)
// #define USART_BRR           *(volatile uint32_t*)(USART_BASE_ADDR + OFF_BRR)
// #define USART_CR1           *(volatile uint32_t*)(USART_BASE_ADDR + OFF_CR1)
// #define USART_CR2           *(volatile uint32_t*)(USART_BASE_ADDR + OFF_CR2)
// #define USART_CR3           *(volatile uint32_t*)(USART_BASE_ADDR + OFF_CR3)

// #define USART_RXNE              5     // Read data register not empty flag (SR)
// #define USART_TC                6     // Transmission complete flag (SR)
// #define USART_RX_ERROR_FLAGS  0xB     // Parity, framing, overrun error flags (SR)
// #define USART_RXNEIE            5     // Read data register not empty interrupt enable (CR1)
// #define USART_TCIE              6     // Transmission complete interrupt enable (CR1)
// #define USART_TXE               7     // Transmit data register empty (Does NOT indicate that byte has already been sent just indicates that it has been copied to the shift register)
// #define USART_TXEIE             7     // Transmit data register empty interrupt enable

#define OS_FSYS             32000000L   // Zgodnie z konfiguracją zegarów w main.c

// --- Adresy Bazowe dla STM32L476RG (USART2 na PA2/PA3) ---
#define RCC_BASE_ADDR       0x40021000
#define GPIO_BASE_ADDR      0x48000000  // GPIOA (dla PA2/PA3)
#define USART_BASE_ADDR     0x40004400  // USART2

// --- Offsety Rejestrów RCC ---
#define OFF_AHB2ENR         0x4C        // GPIO Clock Enable
#define OFF_APB1ENR1        0x58        // USART2 Clock Enable

// --- Mapowanie Rejestrów RCC ---
#define RCC_AHB2ENR         *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_AHB2ENR)
#define RCC_APB1ENR1        *(volatile uint32_t*)(RCC_BASE_ADDR + OFF_APB1ENR1)

// --- Mapowanie Rejestrów GPIO (GPIOA) ---
#define GPIO_MODER          *(volatile uint32_t*)(GPIO_BASE_ADDR + 0x00)
#define GPIO_AFRL           *(volatile uint32_t*)(GPIO_BASE_ADDR + 0x20) // Używamy AFRL bo piny < 8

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
#define UART_BASECLK        OS_FSYS      // PCLK1 = HCLK (zgodnie z main.c)

// --- Bity Flag USART (L4) ---
#define USART_RXNE          5
#define USART_TC            6
#define USART_TXE           7
#define USART_TXEIE         7
#define USART_RXNEIE        5

// Parametry PIN-ów (PB10, PB11)
#define GPIO_UART_TX_BIT    10    // PB10
#define GPIO_UART_RX_BIT    11    // PB11
#define UART_BASECLK        OS_FSYS // Zazwyczaj PCLK=SysClk w L4 (sprawdź main.c)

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
  if (_SVInfo.NumBytesHelloRcvd < _SERVER_HELLO_SIZE) {  // Not all bytes of <Hello> message received by SysView yet?
    _SVInfo.NumBytesHelloRcvd++;
    goto Done;
  }
  _StartSysView();
  SEGGER_RTT_WriteDownBuffer(_SVInfo.ChannelID, &Data, 1);  // Write data into corresponding RTT buffer for application to read and handle accordingly
Done:
  return;
}

static int _cbOnUARTTx(U8* pChar) {
  int r;

  if (_SVInfo.NumBytesHelloSent < _TARGET_HELLO_SIZE) {  // Not all bytes of <Hello> message sent to SysView yet?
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
  //
  // Wait until transmission has finished (e.g. before changing baudrate).
  //
  // while ((USART_SR & (1 << USART_TXE)) == 0);  // Wait until transmit buffer empty (Last byte shift from data to shift register)
  // while ((USART_SR & (1 << USART_TC)) == 0);   // Wait until transmission is complete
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
// void HIF_UART_Init(uint32_t Baudrate, UART_ON_TX_FUNC_P cbOnTx, UART_ON_RX_FUNC_P cbOnRx) {
//   uint32_t v;
//   uint32_t Div;

//   // 1. Włącz zegary (USART2, GPIOA)
//   RCC_APB1ENR1 |= (1 << 17);
//   RCC_AHB2ENR  |= (1 << 0);

//   // 2. Konfiguracja AF7 dla PA2 i PA3
//   v  = GPIO_AFRL;
//   v &= ~((15UL << (GPIO_UART_TX_BIT * 4)) | (15UL << (GPIO_UART_RX_BIT * 4)));
//   v |=  (( 7UL << (GPIO_UART_TX_BIT * 4)) | ( 7UL << (GPIO_UART_RX_BIT * 4)));
//   GPIO_AFRL = v;

//   // 3. Konfiguracja MODER
//   v  = GPIO_MODER;
//   v &= ~((3UL << (GPIO_UART_TX_BIT * 2)) | (3UL << (GPIO_UART_RX_BIT * 2)));
//   v |=  ((2UL << (GPIO_UART_TX_BIT * 2)) | (2UL << (GPIO_UART_RX_BIT * 2)));
//   GPIO_MODER = v;

//   // 4. Inicjalizacja USART2
//   USART_CR1 &= ~1; // Wyłącz UE

//   USART_CR1 = 0
//             | (0 << 28) | (0 << 12) | (1 << 15) | (0 << 10)
//             | (1 <<  5) | (1 <<  3) | (1 <<  2);

//   // 5. Ustawienie Baudrate
//   Div = (2 * UART_BASECLK) / Baudrate;
//   uint32_t brr = Div & 0xFFF0;
//   brr |= (Div & 0x000F) >> 1;
//   USART_BRR = brr;

//   USART_CR1 |= 1; // Włącz UE

//   // 6. Przerwania
//   _cbOnRx = cbOnRx;
//   _cbOnTx = cbOnTx;
//   NVIC_SetPriority(USART_IRQn, 6);
//   NVIC_EnableIRQ(USART_IRQn);
// }
void HIF_UART_Init(uint32_t Baudrate, UART_ON_TX_FUNC_P cbOnTx, UART_ON_RX_FUNC_P cbOnRx) {
  // 1. Zignoruj Baudrate tutaj - zakładamy, że MX_USART2_UART_Init() w main() ustawił go na 115200.
  // Jeśli chcesz zmieniać dynamicznie, musiałbyś użyć HAL_UART_Init ponownie.
  
  // 2. Zapisz callbacki
  _cbOnRx = cbOnRx;
  _cbOnTx = cbOnTx;

  // 3. Włącz przerwania w rejestrach (HAL tego domyślnie nie robi dla RXNE/TXE w trybie ciągłym bez wywołania Receive_IT)
  // Włącz RXNE Interrupt (Odbieranie)
  USART2->CR1 |= (1 << 5); // RXNEIE

  // 4. Włącz przerwanie w NVIC (HAL to robi, ale dla pewności)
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
