/**
 * @file    retarget.c
 * @brief   Retarget stdio (printf) to the board console UART.
 *
 * @details A minimal fputc() retarget is enough for the debug prints and
 *          the data stream sent to the Python host tools.
 *
 *          Transmission is blocking (1 byte at a time, 100 ms timeout).
 *          The baud rate is CONSOLE_BAUDRATE (see board.h).
 */

#include <stdio.h>
#include <sys/unistd.h>
#include <sys/types.h>
#include "stm32n6xx_hal.h"
#include "board.h"

int fputc(int c, FILE *file)
{
    (void)file;

    uint8_t byte = (uint8_t)c;

    if (HAL_UART_Transmit(&CONSOLE_UART_HANDLE, &byte, 1U, 100U) != HAL_OK)
    {
        return EOF;
    }

    return c;
}

/*
 * newlib syscall backing printf: vfprintf -> __sfputc_r -> _write_r -> _write.
 * Without this, the printf output path ends in the libc stub (_write always
 * returns -1) and the console stays silent even though fputc above is linked.
 * fd is the standard file descriptor (stdout = 1).
 */
int _write(int file, const char *ptr, int len)
{
    (void)file;

    for (int i = 0; i < len; i++)
    {
        if (HAL_UART_Transmit(&CONSOLE_UART_HANDLE, (const uint8_t *)(ptr + i), 1U, 100U) != HAL_OK)
        {
            return -1;
        }
    }

    return len;
}
