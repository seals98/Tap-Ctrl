#include <stddef.h>
#include "axi_jtag.h"
#include "xil_io.h"

#define POLL_LIMIT 1000000U

int jtag_shift(UINTPTR base, u32 nbits, u32 tms, u32 tdi, u32 *tdo)
{
    u32 poll = POLL_LIMIT;

    Xil_Out32(base + AXI_JTAG_LENGTH, nbits);
    Xil_Out32(base + AXI_JTAG_TMS, tms);
    Xil_Out32(base + AXI_JTAG_TDI, tdi);
    Xil_Out32(base + AXI_JTAG_CTRL, 1);             /* 시작 */

    while (Xil_In32(base + AXI_JTAG_CTRL) & 1U) {   /* 완료 대기 */
        if (--poll == 0)
            return JTAG_TIMEOUT;
    }

    if (tdo != NULL)
        *tdo = Xil_In32(base + AXI_JTAG_TDO);
    return JTAG_OK;
}

/*
 * TMS=1 을 5번 주면 어떤 상태에서든 Test-Logic-Reset 으로 간다.
 * 그다음 TMS=0 한 번으로 Run-Test/Idle 로 이동한다.
 *   TMS 순서: 1 1 1 1 1 0  ->  LSB first 이므로 0b011111
 */
int jtag_reset(UINTPTR base)
{
    return jtag_shift(base, 6, 0x1F, 0, NULL);
}

/* Shift-IR/DR 상태에서 nbits 를 시프트하고 Run-Test/Idle 로 돌아온다. */
static int shift_and_exit(UINTPTR base, u32 nbits, u32 tdi, u32 *tdo)
{
    /* 마지막 비트에서만 TMS=1: 데이터를 내보내면서 Exit1 로 빠져나간다. */
    int rc = jtag_shift(base, nbits, 1U << (nbits - 1), tdi, tdo);

    if (rc != JTAG_OK)
        return rc;

    /* Exit1 -(1)-> Update -(0)-> Run-Test/Idle */
    return jtag_shift(base, 2, 0x1, 0, NULL);
}

int jtag_scan_ir(UINTPTR base, u32 nbits, u32 tdi, u32 *tdo)
{
    /* Idle -(1)-> Select-DR -(1)-> Select-IR -(0)-> Capture-IR -(0)-> Shift-IR */
    int rc = jtag_shift(base, 4, 0x3, 0, NULL);

    return (rc != JTAG_OK) ? rc : shift_and_exit(base, nbits, tdi, tdo);
}

int jtag_scan_dr(UINTPTR base, u32 nbits, u32 tdi, u32 *tdo)
{
    /* Idle -(1)-> Select-DR -(0)-> Capture-DR -(0)-> Shift-DR */
    int rc = jtag_shift(base, 3, 0x1, 0, NULL);

    return (rc != JTAG_OK) ? rc : shift_and_exit(base, nbits, tdi, tdo);
}

int jtag_scan_dr_buf(UINTPTR base, u32 nbits, const u32 *tdi, u32 *tdo)
{
    int rc = jtag_shift(base, 3, 0x1, 0, NULL);     /* Idle -> Shift-DR */

    while (rc == JTAG_OK && nbits > 0) {
        u32 n = (nbits > 32) ? 32 : nbits;
        /* 전체의 마지막 비트에서만 TMS=1. 그 전에는 Shift-DR 에 머문다. */
        u32 tms = (nbits == n) ? 1U << (n - 1) : 0;

        rc = jtag_shift(base, n, tms, *tdi++, tdo);
        if (tdo != NULL)
            tdo++;
        nbits -= n;
    }

    /* Exit1-DR -> Update-DR -> Idle */
    return (rc != JTAG_OK) ? rc : jtag_shift(base, 2, 0x1, 0, NULL);
}
