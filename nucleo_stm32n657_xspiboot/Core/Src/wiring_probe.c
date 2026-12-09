/**
 * @file    wiring_probe.c
 * @brief   Détection automatique du câblage de la souris (FXLS8974) sur CN3.
 *
 * @details Principe : les fils de la souris arrivent sur des GPIO de CN3,
 *          mais on ne sait pas lequel est SCK, MISO, MOSI ou CS. On essaie
 *          donc toutes les affectations possibles (bus SPI logiciel) et on
 *          garde celle qui lit WHO_AM_I = 0x86 deux fois (MISO tiré haut
 *          puis bas, pour écarter un faux positif). INT1 est trouvée après
 *          la configuration du capteur : c'est la broche qui change d'état
 *          quand le data-ready s'active.
 *
 *          Si VDD ou GND de la souris ne tombent pas sur VDDIO5 / GND, aucune
 *          affectation ne répond : on essaie alors d'alimenter la souris par
 *          une GPIO (sortie à 1 = VCC, sortie à 0 = GND ; le FXLS8974
 *          consomme moins de 1 mA). Le fil concerné est signalé dans la
 *          console pour pouvoir le remettre au bon endroit.
 */

#include "wiring_probe.h"
#include "board.h"
#include "timer.h"
#include "sensor_config.h"
#include <stdio.h>
#include <stddef.h>

/* Broches GPIO de CN3 autour du bloc utilisé (UM3417 tableau 20). Exclues :
 * PC13 (bouton B1), PC14/PC15 (quartz 32 kHz), PH0/PH1 (quartz HSE),
 * alimentations et BOOTx. */
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
    const char   *name;
    uint8_t       cn3;
} cand_t;

/* Les 7 broches sur lesquelles on branche une rangée de la nappe, dans
 * n'importe quel ordre (VDD et GND compris : la souris est alimentée par
 * deux de ces GPIO, le FXLS8974 consomme moins de 1 mA). */
static const cand_t k_cand[] =
{
    { GPIOE, GPIO_PIN_4,  "PE4",  21U },
    { GPIOC, GPIO_PIN_3,  "PC3",  25U },
    { GPIOH, GPIO_PIN_4,  "PH4",  26U },
    { GPIOF, GPIO_PIN_5,  "PF5",  28U },
    { GPIOC, GPIO_PIN_10, "PC10", 30U },
    { GPIOF, GPIO_PIN_6,  "PF6",  32U },
    { GPIOA, GPIO_PIN_2,  "PA2",  34U },
};
#define N_CAND ((int)(sizeof(k_cand) / sizeof(k_cand[0])))

/* Résultat de la recherche (indices dans k_cand, -1 = aucun). */
static int s_sck = -1, s_miso = -1, s_mosi = -1, s_cs = -1;
static int s_vcc = -1, s_gnd = -1, s_vcc2 = -1;
static uint8_t s_int_before[N_CAND];
static uint8_t s_rx1;          /* 2e octet reçu de la dernière lecture */
static int     s_hits;         /* nombre de réponses « pilotées » affichées */
#define MAX_HITS 40

/*******************************************************************************
 * Accès GPIO bas niveau
 ******************************************************************************/

static void cfg(int i, uint32_t mode, uint32_t pull)
{
    GPIO_InitTypeDef g = {0};
    g.Pin   = k_cand[i].pin;
    g.Mode  = mode;
    g.Pull  = pull;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(k_cand[i].port, &g);
}

static inline void wr(int i, int v)
{
    k_cand[i].port->BSRR = v ? (uint32_t)k_cand[i].pin
                             : ((uint32_t)k_cand[i].pin << 16);
}

static inline int rd(int i)
{
    return (k_cand[i].port->IDR & k_cand[i].pin) ? 1 : 0;
}

static void out(int i, int v)
{
    wr(i, v);   /* niveau posé avant de passer en sortie : pas de glitch */
    cfg(i, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL);
}

static void release(int i)
{
    cfg(i, GPIO_MODE_INPUT, GPIO_NOPULL);
}

static void bit_delay(void)
{
    volatile uint32_t n;
    for (n = 0U; n < SPI_BITBANG_DELAY; n++)
    {
    }
}

static int is_power(int i)
{
    return (i == s_vcc) || (i == s_gnd) || (i == s_vcc2);
}

/*******************************************************************************
 * Lecture WHO_AM_I avec une affectation donnée
 ******************************************************************************/

static uint8_t who_read(int sck, int miso, int mosi, int cs, uint32_t miso_pull)
{
    const uint8_t tx[3] = { (uint8_t)(FXLS8974_WHO_I_AM | 0x80U), 0U, 0U };
    uint8_t rx[3] = { 0U, 0U, 0U };

    out(cs, 1);
    out(sck, 0);
    out(mosi, 0);
    cfg(miso, GPIO_MODE_INPUT, miso_pull);
    bit_delay();

    wr(cs, 0);
    bit_delay();
    for (int b = 0; b < 3; b++)
    {
        uint8_t t = tx[b];
        for (int k = 0; k < 8; k++)
        {
            wr(mosi, (t & 0x80U) != 0U);
            bit_delay();
            wr(sck, 1);
            rx[b] = (uint8_t)((rx[b] << 1) | (uint8_t)rd(miso));
            wr(sck, 0);
            bit_delay();
            t = (uint8_t)(t << 1);
        }
    }
    wr(cs, 1);
    bit_delay();

    release(sck);
    release(miso);
    release(mosi);
    release(cs);
    s_rx1 = rx[1];
    return rx[2];
}

/* Essaie toutes les affectations SCK/MISO/MOSI/CS sur les broches libres. */
static int search_spi(void)
{
    for (int cs = 0; cs < N_CAND; cs++)
    {
        if (is_power(cs)) { continue; }
        for (int sck = 0; sck < N_CAND; sck++)
        {
            if ((sck == cs) || is_power(sck)) { continue; }
            for (int mosi = 0; mosi < N_CAND; mosi++)
            {
                if ((mosi == cs) || (mosi == sck) || is_power(mosi)) { continue; }
                for (int miso = 0; miso < N_CAND; miso++)
                {
                    if ((miso == cs) || (miso == sck) || (miso == mosi) ||
                        is_power(miso)) { continue; }

                    uint8_t u2 = who_read(sck, miso, mosi, cs, GPIO_PULLUP);
                    uint8_t u1 = s_rx1;
                    uint8_t d2 = who_read(sck, miso, mosi, cs, GPIO_PULLDOWN);
                    uint8_t d1 = s_rx1;

                    /* MISO piloté par quelqu'un : même valeur quel que soit
                     * le tirage, et pas une ligne collée à 0 ou à 1. */
                    if ((u2 == d2) && (u1 == d1) &&
                        !((u1 == 0x00U) && (u2 == 0x00U)) &&
                        !((u1 == 0xFFU) && (u2 == 0xFFU)) &&
                        (s_hits < MAX_HITS))
                    {
                        s_hits++;
                        printf("  réponse: VDD=%u GND=%u SCK=%u MISO=%u MOSI=%u CS=%u"
                               " -> %02x %02x\r\n",
                               (s_vcc >= 0) ? k_cand[s_vcc].cn3 : 31U,
                               (s_gnd >= 0) ? k_cand[s_gnd].cn3 : 22U,
                               k_cand[sck].cn3, k_cand[miso].cn3,
                               k_cand[mosi].cn3, k_cand[cs].cn3, u1, u2);
                    }

                    if ((u2 == d2) && ((u2 == 0x86U) || (u1 == 0x86U)))
                    {
                        s_sck = sck; s_miso = miso; s_mosi = mosi; s_cs = cs;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Phase 3 : une GPIO à 0 (GND), 4 rôles SPI, et TOUTES les autres broches
 * à 1 (souris à deux alimentations, VDD + VDDIO, ou INT). */
static int s_hi_mask;
static int search_rest_high(int gnd)
{
    for (int cs = 0; cs < N_CAND; cs++)
    {
        if (cs == gnd) { continue; }
        for (int sck = 0; sck < N_CAND; sck++)
        {
            if ((sck == cs) || (sck == gnd)) { continue; }
            for (int mosi = 0; mosi < N_CAND; mosi++)
            {
                if ((mosi == cs) || (mosi == sck) || (mosi == gnd)) { continue; }
                for (int miso = 0; miso < N_CAND; miso++)
                {
                    if ((miso == cs) || (miso == sck) || (miso == mosi) ||
                        (miso == gnd)) { continue; }

                    int mask = 0;
                    for (int i = 0; i < N_CAND; i++)
                    {
                        if ((i != gnd) && (i != cs) && (i != sck) &&
                            (i != mosi) && (i != miso))
                        {
                            out(i, 1);
                            mask |= (1 << i);
                        }
                    }
                    if (mask != s_hi_mask) { delay_ms(3U); s_hi_mask = mask; }

                    uint8_t u2 = who_read(sck, miso, mosi, cs, GPIO_PULLUP);
                    uint8_t u1 = s_rx1;
                    uint8_t d2 = who_read(sck, miso, mosi, cs, GPIO_PULLDOWN);
                    uint8_t d1 = s_rx1;

                    if ((u2 == d2) && (u1 == d1) &&
                        !((u1 == 0x00U) && (u2 == 0x00U)) &&
                        !((u1 == 0xFFU) && (u2 == 0xFFU)) &&
                        (s_hits < MAX_HITS))
                    {
                        s_hits++;
                        printf("  réponse: GND=%u SCK=%u MISO=%u MOSI=%u CS=%u, 1 sur",
                               k_cand[gnd].cn3, k_cand[sck].cn3, k_cand[miso].cn3,
                               k_cand[mosi].cn3, k_cand[cs].cn3);
                        for (int i = 0; i < N_CAND; i++)
                        {
                            if (mask & (1 << i)) { printf(" %u", k_cand[i].cn3); }
                        }
                        printf(" -> %02x %02x\r\n", u1, u2);
                    }
                    if ((u2 == d2) && ((u2 == 0x86U) || (u1 == 0x86U)))
                    {
                        s_sck = sck; s_miso = miso; s_mosi = mosi; s_cs = cs;
                        s_gnd = gnd;
                        for (int i = 0; i < N_CAND; i++)
                        {
                            if (!(mask & (1 << i))) { continue; }
                            if (s_vcc < 0) { s_vcc = i; } else { s_vcc2 = i; }
                        }
                        printf("  -> les broches CN3");
                        for (int i = 0; i < N_CAND; i++)
                        {
                            if (mask & (1 << i)) { printf(" %u", k_cand[i].cn3); }
                        }
                        printf(" sont laissées à 1 (alimentation)\r\n");
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Coupe l'alimentation de secours (toutes les broches à 0 pendant 20 ms pour
 * décharger la souris), puis applique vcc / gnd (-1 = aucune). */
static void apply_power(int vcc, int gnd)
{
    for (int i = 0; i < N_CAND; i++) { out(i, 0); }
    delay_ms(20U);
    for (int i = 0; i < N_CAND; i++) { release(i); }

    s_vcc = vcc;
    s_gnd = gnd;
    if (gnd >= 0) { out(gnd, 0); }
    if (vcc >= 0) { out(vcc, 1); }
    delay_ms(10U);   /* démarrage du capteur */
}

/*******************************************************************************
 * Diagnostic
 ******************************************************************************/

static void print_pin_states(void)
{
    printf("CABLAGE: état des broches (pull-up / pull-down) :\r\n");
    for (int i = 0; i < N_CAND; i++)
    {
        cfg(i, GPIO_MODE_INPUT, GPIO_PULLUP);
        delay_ms(1U);
        int up = rd(i);
        cfg(i, GPIO_MODE_INPUT, GPIO_PULLDOWN);
        delay_ms(1U);
        int dn = rd(i);
        release(i);

        const char *txt = (up && !dn) ? "libre (rien ne la pilote)"
                        : (!up && !dn) ? "tenue BAS (GND ou sortie à 0)"
                        : (up && dn)   ? "tenue HAUT (VDD ou sortie à 1)"
                                       : "incohérente";
        printf("  CN3 %2u  %-4s : %s\r\n", k_cand[i].cn3, k_cand[i].name, txt);
    }
}

static void set_pin(board_pin_t *p, int i)
{
    if (i < 0) { p->port = NULL; p->pin = 0U; }
    else       { p->port = k_cand[i].port; p->pin = k_cand[i].pin; }
}

static void print_role(const char *role, int i)
{
    printf("  %-4s -> CN3 %2u (%s)\r\n", role, k_cand[i].cn3, k_cand[i].name);
}

/*******************************************************************************
 * API
 ******************************************************************************/

int wiring_probe_run(void)
{
    int found;

    printf("\r\n=== Détection automatique du câblage de la souris ===\r\n");
    for (int i = 0; i < N_CAND; i++) { release(i); }
    print_pin_states();

    /* Phase 1 : alimentation par VDDIO5 / GND, seul l'ordre des fils de
     * signal est inconnu. */
    printf("CABLAGE: phase 1 (fils de signal dans n'importe quel ordre)...\r\n");
    s_vcc = -1; s_gnd = -1;
    found = search_spi();

    /* Phase 2 : VDD et GND de la souris sur deux des 7 GPIO. */
    if (!found)
    {
        printf("CABLAGE: phase 2 (VDD et GND parmi les 7 fils)...\r\n");
        for (int a = 0; (a < N_CAND) && !found; a++)
        {
            for (int b = 0; (b < N_CAND) && !found; b++)
            {
                if (a == b) { continue; }
                apply_power(a, b);
                found = search_spi();
            }
        }
        if (!found) { apply_power(-1, -1); s_vcc = -1; s_gnd = -1; }
    }

    /* Phase 3 : GND sur une GPIO, toutes les broches non SPI à 1. */
    if (!found)
    {
        printf("CABLAGE: phase 3 (GND + plusieurs broches d'alimentation)...\r\n");
        for (int g = 0; (g < N_CAND) && !found; g++)
        {
            apply_power(-1, g);
            s_gnd = -1;          /* g reste à 0 mais is_power() ne le filtre pas */
            s_hi_mask = 0;
            found = search_rest_high(g);
        }
        if (!found) { apply_power(-1, -1); s_vcc = -1; s_gnd = -1; }
    }

    if (!found)
    {
        printf("CABLAGE: ECHEC - le capteur ne répond sur aucune combinaison.\r\n");
        printf("CABLAGE: -> brancher l'AUTRE rangée de la nappe sur les mêmes\r\n");
        printf("CABLAGE:    broches CN3 21 25 26 28 30 32 34, puis RESET.\r\n");
        board_init_accel_spi();   /* câblage par défaut */
        board_init_accel_int1();
        return 0;
    }

    set_pin(&g_accel_pins.sck,  s_sck);
    set_pin(&g_accel_pins.miso, s_miso);
    set_pin(&g_accel_pins.mosi, s_mosi);
    set_pin(&g_accel_pins.cs,   s_cs);
    set_pin(&g_accel_pins.vcc,  s_vcc);
    set_pin(&g_accel_pins.gnd,  s_gnd);
    set_pin(&g_accel_pins.vcc2, s_vcc2);
    board_init_accel_spi();

    printf("CABLAGE: CAPTEUR TROUVE (WHO_AM_I = 0x86) avec :\r\n");
    print_role("SCK",  s_sck);
    print_role("MISO", s_miso);
    print_role("MOSI", s_mosi);
    print_role("CS",   s_cs);
    if (s_vcc >= 0)
    {
        print_role("VDD", s_vcc);
        printf("CABLAGE: (le firmware alimente la souris par cette broche)\r\n");
    }
    if (s_vcc2 >= 0)
    {
        print_role("VDD2", s_vcc2);
    }
    if (s_gnd >= 0)
    {
        print_role("GND", s_gnd);
        printf("CABLAGE: (le firmware tient cette broche à 0 = masse)\r\n");
    }
    printf("CABLAGE: le firmware utilise ce câblage tel quel.\r\n");
    return 1;
}

static int is_spi_or_power(int i)
{
    return (i == s_sck) || (i == s_miso) || (i == s_mosi) || (i == s_cs) ||
           is_power(i);
}

void wiring_probe_int1_before(void)
{
    if (s_cs < 0) { return; }   /* capteur non trouvé : INT1 par défaut */
    for (int i = 0; i < N_CAND; i++)
    {
        if (is_spi_or_power(i)) { continue; }
        cfg(i, GPIO_MODE_INPUT, GPIO_PULLUP);
    }
    delay_ms(2U);
    for (int i = 0; i < N_CAND; i++)
    {
        s_int_before[i] = is_spi_or_power(i) ? 2U : (uint8_t)rd(i);
    }
}

void wiring_probe_int1_after(void)
{
    if (s_cs < 0) { return; }
    delay_ms(20U);   /* plusieurs périodes d'échantillonnage */

    int int1 = -1;
    for (int i = 0; i < N_CAND; i++)
    {
        if (s_int_before[i] == 2U) { continue; }
        if ((int)s_int_before[i] != rd(i))
        {
            /* Préférence au passage 1 -> 0 (INT1 actif bas). */
            if ((int1 < 0) || (s_int_before[i] == 1U)) { int1 = i; }
        }
    }

    if (int1 >= 0)
    {
        set_pin(&g_accel_pins.int1, int1);
        print_role("INT", int1);
    }
    else
    {
        printf("CABLAGE: INT introuvable : data-ready simulé à 800 Hz.\r\n");
        g_accel_pins.int1.port = NULL;
        g_accel_pins.int1.pin  = 0U;
    }

    /* Remet les broches libres au repos et les LED non prises en sortie. */
    for (int i = 0; i < N_CAND; i++)
    {
        if (!board_pin_is_claimed(k_cand[i].port, k_cand[i].pin)) { release(i); }
    }
    if (g_accel_pins.int1.port != NULL) { board_init_accel_int1(); }
    board_init_leds();
}
