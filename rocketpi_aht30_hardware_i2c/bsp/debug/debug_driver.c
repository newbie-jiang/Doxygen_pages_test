#include "debug_driver.h"
#include "usart.h"

#ifdef __GNUC__  // GCC 编译器
    int _write(int file, char *ptr, int len) {
        HAL_UART_Transmit(&huart2, (unsigned char*)ptr, len, HAL_MAX_DELAY);
        return len;
    }

    int _read(int file, char *ptr, int len) {
    HAL_UART_Receive(&huart2, (unsigned char*)ptr, len, HAL_MAX_DELAY);
    return len;
}
#elif defined(__ARMCC_VERSION)  // Keil 编译器
    int fputc(int ch, FILE *f) {
        HAL_UART_Transmit(&huart2, (unsigned char*)&ch, 1, HAL_MAX_DELAY);
        return ch;
    }

    int fgetc(FILE *f) {
					uint8_t ch;
					HAL_UART_Receive(&huart2, &ch, 1, HAL_MAX_DELAY);
				  return ch;
    }		
#else
    #error "Unsupported compiler"
#endif
