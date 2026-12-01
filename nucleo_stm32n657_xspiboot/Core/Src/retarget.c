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

/*
 * Stubs des autres appels système newlib. Sans eux, l'éditeur de liens prend
 * ceux de libnosys et affiche "_xxx is not implemented and will always fail",
 * qu'Eclipse CDT compte comme des erreurs de build.
 */
#include <errno.h>
#include <sys/stat.h>

int _close(int file) { (void)file; return -1; }

int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file) { (void)file; return 1; }

int _lseek(int file, int ptr, int dir) { (void)file; (void)ptr; (void)dir; return 0; }

int _read(int file, char *ptr, int len) { (void)file; (void)ptr; (void)len; return 0; }

int _getpid(void) { return 1; }

int _kill(int pid, int sig) { (void)pid; (void)sig; errno = EINVAL; return -1; }
