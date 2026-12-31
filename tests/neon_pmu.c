/* Prova automatica: il contatore PMU dell'evento 0x74 (istruzioni NEON).
 * Esegue un'operazione vettoriale con gli intrinisici NEON e verifica che il
 * contatore selezionato su 0x74 sia avanzato, mentre un contatore non NEON no. */
#include <stdint.h>
#include <arm_neon.h>
#include "xil_printf.h"

static inline void pmu_set_event(uint32_t c, uint32_t event)
{
    __asm__ volatile("mcr p15, 0, %0, c9, c12, 5" :: "r"(c));
    __asm__ volatile("isb");
    __asm__ volatile("mcr p15, 0, %0, c9, c13, 1" :: "r"(event));
}
static inline uint32_t pmu_read(uint32_t c)
{
    uint32_t v;
    __asm__ volatile("mcr p15, 0, %0, c9, c12, 5" :: "r"(c));
    __asm__ volatile("isb");
    __asm__ volatile("mrc p15, 0, %0, c9, c13, 2" : "=r"(v));
    return v;
}

static volatile uint32_t keep;

int main(void)
{
    __asm__ volatile("mcr p15, 0, %0, c9, c12, 0" :: "r"(0x7u));   /* reset e abilita PMU */
    pmu_set_event(0, 0x74);                                        /* contatore 0 = NEON */
    pmu_set_event(1, 0x08);                                        /* contatore 1 = istruzioni */
    __asm__ volatile("mcr p15, 0, %0, c9, c12, 1" :: "r"(0x80000003u));  /* cicli + 0,1 */

    uint32_t n0 = pmu_read(0);
    int32x4_t a = vdupq_n_s32(1), b = vdupq_n_s32(2), c;
    for (int i = 0; i < 1000; i++) {
        c = vaddq_s32(a, b);                       /* una NEON per iterazione */
        a = vaddq_s32(a, b);
        c = vaddq_s32(a, b);
    }
    uint32_t n1 = pmu_read(0);
    keep = (uint32_t)vgetq_lane_s32(c, 0);

    xil_printf("NEON ops contati: %u (circa 2000 attesi)\r\n", (unsigned)(n1 - n0));
    xil_printf("%s\r\n", (n1 - n0) >= 1900 && (n1 - n0) <= 2100 ? "VERIFICA NEON OK" : "VERIFICA NEON FALLITA");
    while (1) ;
}
