/*
 * MicroBlaze 베어메탈 예제: 타깃 1개가 연결된 JTAG 체인에서
 *   예제 1) IDCODE 읽기      (DR 스캔)
 *   예제 2) BYPASS 연결 확인 (IR 스캔 + DR 스캔)
 */
#include <stddef.h>
#include "axi_jtag.h"
#include "xil_printf.h"
#include "xparameters.h"

/* xparameters.h 의 이름은 블록 디자인의 인스턴스 이름에 따라 달라진다. */
#ifndef AXI_JTAG_BASEADDR
#ifdef XPAR_AXI_JTAG_0_BASEADDR
#define AXI_JTAG_BASEADDR XPAR_AXI_JTAG_0_BASEADDR
#else
#error "AXI_JTAG_BASEADDR 를 Vivado Address Editor 의 주소로 정의하세요"
#endif
#endif

/* 예제 1: 리셋 직후 IDCODE 레지스터가 자동 선택되므로 IR 스캔이 필요 없다. */
static int read_idcode(u32 *idcode)
{
    int rc = jtag_reset(AXI_JTAG_BASEADDR);

    return (rc != JTAG_OK) ? rc
                           : jtag_scan_dr(AXI_JTAG_BASEADDR, 32, 0, idcode);
}

/*
 * 예제 2: BYPASS 명령은 IR 길이와 무관하게 항상 "모두 1" 이다.
 * IR 보다 길게 1 을 밀어 넣어도 되므로 타깃의 IR 길이를 몰라도 된다.
 * BYPASS 는 1비트 레지스터라서 TDO 는 TDI 가 1비트 늦게 나온 값이다.
 */
static int bypass_test(u32 pattern, u32 *tdo)
{
    int rc = jtag_scan_ir(AXI_JTAG_BASEADDR, 32, 0xFFFFFFFFU, NULL);

    return (rc != JTAG_OK) ? rc
                           : jtag_scan_dr(AXI_JTAG_BASEADDR, 32, pattern, tdo);
}

int main(void)
{
    const u32 pattern = 0xA5A5C3C3U;
    u32 idcode, tdo;

    xil_printf("\r\n== AXI to JTAG example ==\r\n");

    if (read_idcode(&idcode) != JTAG_OK) {
        xil_printf("FAIL: AXI-JTAG timeout\r\n");
        return 1;
    }
    xil_printf("IDCODE       = 0x%08x\r\n", idcode);

    /* IDCODE 의 bit0 은 규격상 항상 1. 전부 0/1 이면 TDO 가 고정된 것이다. */
    if (idcode == 0xFFFFFFFFU || (idcode & 1U) == 0U) {
        xil_printf("FAIL: check TDO/TCK wiring, target power, I/O voltage\r\n");
        return 1;
    }
    xil_printf("  version    = 0x%x\r\n", idcode >> 28);
    xil_printf("  part       = 0x%04x\r\n", (idcode >> 12) & 0xFFFFU);
    xil_printf("  manufacturer = 0x%03x\r\n", (idcode >> 1) & 0x7FFU);

    if (bypass_test(pattern, &tdo) != JTAG_OK) {
        xil_printf("FAIL: AXI-JTAG timeout\r\n");
        return 1;
    }
    xil_printf("BYPASS TDI   = 0x%08x\r\n", pattern);
    xil_printf("BYPASS TDO   = 0x%08x (expected 0x%08x)\r\n", tdo, pattern << 1);

    if (tdo != (pattern << 1)) {
        xil_printf("FAIL: BYPASS mismatch\r\n");
        return 1;
    }
    xil_printf("PASS\r\n");
    return 0;
}
