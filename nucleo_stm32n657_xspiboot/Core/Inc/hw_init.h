/**
 * @file    hw_init.h
 * @brief   Initialisation matérielle nécessaire au NPU (cf. hw_init.c).
 */
#ifndef HW_INIT_H
#define HW_INIT_H

/** Horloge + reset + cache + droits RIF du NPU. */
void NPU_Config(void);

/** NOR XSPI2 en mode memory-mapped @ 0x70000000. Retourne 0 si OK, -1 sinon. */
int XSPI_NOR_Config(void);

/** Pare-feux mémoire (RISAF) : ouvre les SRAM AXI, le NPU et XSPI2. */
void RISAF_Config(void);

#endif /* HW_INIT_H */
