/* AXI to JTAG Converter 를 이용한 SoC 스캔 체인 검증 */
#ifndef SCAN_TEST_H
#define SCAN_TEST_H

#include "axi_jtag.h"

#define SCAN_MAX_LEN    1024U                       /* 지원하는 최대 체인 길이 */
#define SCAN_WORDS(n)   (((n) + 31U) / 32U)

#define SCAN_OK          0
#define SCAN_FAIL        1       /* 비교 불일치. JTAG 오류는 JTAG_TIMEOUT(-1) */

/*
 * SCAN_VIA_PINS   : SoC 의 스캔 핀을 직접 구동한다. TAP 은 사용하지 않는다.
 *                     TCK -> scan_clk    TMS -> scan_en (1=시프트, 0=캡처)
 *                     TDI -> scan_in     TDO <- scan_out
 * SCAN_VIA_JTAG_DR: 스캔 체인이 TAP 의 데이터 레지스터로 연결된 경우.
 */
typedef enum { SCAN_VIA_PINS, SCAN_VIA_JTAG_DR } scan_access_t;

/* 타깃 정보: SoC 의 BSDL 또는 DFT 문서에서 확인한다. */
typedef struct {
    UINTPTR base;                /* AXI to JTAG Converter 주소             */
    scan_access_t access;
    u32 ir_len;                  /* IR 길이 (1~32), JTAG_DR 에서만 사용    */
    u32 ir_scan;                 /* 스캔 체인을 DR 로 선택하는 명령, 위와 같음 */
    u32 chain_len;               /* 스캔 셀 개수 (1~SCAN_MAX_LEN)          */
} scan_chain_t;

/* 비트 n = TDO 쪽에서 n 번째 셀 (bit0 이 TDO 에 가장 가까운 셀) */
typedef struct {
    const u32 *load;             /* 체인에 넣을 값                         */
    const u32 *expect;           /* 캡처 후 기대값                         */
    const u32 *mask;             /* 1 인 비트만 비교 (X 는 0)              */
} scan_vector_t;

/* 스캔 시작/종료. JTAG_DR 이면 스캔 명령을 로드/해제하고, PINS 면 할 일이 없다. */
int scan_select(const scan_chain_t *c);
int scan_release(const scan_chain_t *c);

/* 검사 1: 체인 길이 측정. 찾지 못하면 SCAN_FAIL. */
int scan_measure_length(const scan_chain_t *c, u32 *len);

/* 검사 2: 0011 반복 패턴을 통과시켜 체인 자체를 검사한다. */
int scan_flush_test(const scan_chain_t *c, u32 *fail_bit);

/* 검사 3: 로드 -> 캡처 -> 읽기로 셀 사이의 조합 논리를 검사한다. */
int scan_capture_test(const scan_chain_t *c, const scan_vector_t *vec,
                      u32 num_vec, u32 *fail_vec, u32 *fail_cell);

#endif
