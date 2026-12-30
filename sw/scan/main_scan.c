/*
 * MicroBlaze 베어메탈 예제: SoC 스캔 체인 검증
 *   검사 1) 체인 길이   검사 2) 체인 flush   검사 3) 캡처 (조합 논리)
 *
 * 주의: 스캔은 SoC 플립플롭의 값을 덮어쓴다. 정상 동작 중에 실행하지 말고,
 *       검사가 끝나면 SoC 를 리셋할 것.
 */
#include "scan_test.h"
#include "xil_printf.h"
#include "xparameters.h"

#ifndef AXI_JTAG_BASEADDR
#ifdef XPAR_AXI_JTAG_0_BASEADDR
#define AXI_JTAG_BASEADDR XPAR_AXI_JTAG_0_BASEADDR
#else
#error "AXI_JTAG_BASEADDR 를 Vivado Address Editor 의 주소로 정의하세요"
#endif
#endif

/* ---- 아래 값은 가상 타깃용이다. 실제 SoC 의 값으로 반드시 바꿀 것 ---- */
#ifndef SCAN_ACCESS
#define SCAN_ACCESS SCAN_VIA_PINS       /* 또는 SCAN_VIA_JTAG_DR */
#endif

static const scan_chain_t chain = {
    .base = AXI_JTAG_BASEADDR, .access = SCAN_ACCESS,
    .ir_len = 6, .ir_scan = 0x02, .chain_len = 40,
};

/*
 * 실제로는 ATPG 툴이 만든 패턴(STIL/WGL)을 변환해서 넣는다.
 * 벡터 0, 1 의 기대값은 전부 0 과 전부 1 이므로, 모든 셀에서 논리 출력의
 * stuck-at-1 과 stuck-at-0 을 검출한다.
 */
#define NUM_VEC 3
static const u32 vec_data[NUM_VEC][3][SCAN_WORDS(40)] = {
    /*  load (cell 31..0, 39..32)   expect                      mask */
    { { 0xFFFFFFFFU, 0xFFU }, { 0x00000000U, 0x00U }, { 0xFFFFFFFFU, 0xFFU } },
    { { 0x55555555U, 0x55U }, { 0xFFFFFFFFU, 0xFFU }, { 0xFFFFFFFFU, 0xFFU } },
    { { 0x3456789AU, 0x12U }, { 0x2E7D44D7U, 0x1BU }, { 0xFFFFFFFFU, 0xFFU } },
};
/* -------------------------------------------------------------------- */

static int report(const char *name, int rc)
{
    xil_printf("%s: %s\r\n", name, (rc == SCAN_OK) ? "PASS" :
               (rc == JTAG_TIMEOUT) ? "FAIL (AXI-JTAG timeout)" : "FAIL");
    return rc;
}

static int run_tests(void)
{
    scan_vector_t vec[NUM_VEC];
    u32 len = 0, bit = 0, v = 0, cell = 0;
    int rc;

    for (u32 i = 0; i < NUM_VEC; i++) {
        vec[i].load = vec_data[i][0];
        vec[i].expect = vec_data[i][1];
        vec[i].mask = vec_data[i][2];
    }

    rc = scan_select(&chain);
    if (rc != JTAG_OK)
        return report("[0] select ", rc);

    rc = scan_measure_length(&chain, &len);
    if (rc == SCAN_OK && len != chain.chain_len)
        rc = SCAN_FAIL;
    if (report("[1] length ", rc) != SCAN_OK) {
        xil_printf("    measured %d, expected %d (0 = chain broken)\r\n",
                   (int)len, (int)chain.chain_len);
        return rc;
    }

    rc = scan_flush_test(&chain, &bit);
    if (report("[2] flush  ", rc) != SCAN_OK) {
        xil_printf("    first mismatch at bit %d\r\n", (int)bit);
        return rc;
    }

    rc = scan_capture_test(&chain, vec, NUM_VEC, &v, &cell);
    if (report("[3] capture", rc) != SCAN_OK)
        xil_printf("    vector %d, cell %d\r\n", (int)v, (int)cell);
    return rc;
}

int main(void)
{
    int rc;

    xil_printf("\r\n== SoC scan chain test ==\r\n");
    rc = run_tests();
    (void)scan_release(&chain);
    xil_printf("RESULT: %s\r\n", (rc == SCAN_OK) ? "PASS" : "FAIL");
    return (rc == SCAN_OK) ? 0 : 1;
}
