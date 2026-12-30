/* JTAG 으로 접근하는 SoC 스캔 체인 검증 */
#ifndef SCAN_TEST_H
#define SCAN_TEST_H

#include "axi_jtag.h"

#define SCAN_MAX_LEN    1024U                       /* 지원하는 최대 체인 길이 */
#define SCAN_WORDS(n)   (((n) + 31U) / 32U)

#define SCAN_OK          0
#define SCAN_FAIL        1       /* 비교 불일치. JTAG 오류는 JTAG_TIMEOUT(-1) */

/* 타깃 정보: SoC 의 BSDL 또는 DFT 문서에서 확인한다. */
typedef struct {
    UINTPTR base;                /* AXI to JTAG Converter 주소             */
    u32 ir_len;                  /* IR 길이 (1~32)                         */
    u32 ir_scan;                 /* 스캔 체인을 DR 로 선택하는 명령        */
    u32 chain_len;               /* 스캔 셀 개수 (1~SCAN_MAX_LEN)          */
} scan_chain_t;

/* 비트 n = TDO 쪽에서 n 번째 셀 (bit0 이 TDO 에 가장 가까운 셀) */
typedef struct {
    const u32 *load;             /* 체인에 넣을 값                         */
    const u32 *expect;           /* 캡처 후 기대값                         */
    const u32 *mask;             /* 1 인 비트만 비교 (X 는 0)              */
} scan_vector_t;

/* 리셋 후 스캔 명령을 IR 에 로드한다. 다른 함수보다 먼저 호출한다. */
int scan_select(const scan_chain_t *c);

/* 검사 1: 체인 길이 측정. 찾지 못하면 SCAN_FAIL. */
int scan_measure_length(const scan_chain_t *c, u32 *len);

/* 검사 2: 0011 반복 패턴을 통과시켜 체인 자체를 검사한다. */
int scan_flush_test(const scan_chain_t *c, u32 *fail_bit);

/* 검사 3: 로드 -> 캡처 -> 읽기로 셀 사이의 조합 논리를 검사한다. */
int scan_capture_test(const scan_chain_t *c, const scan_vector_t *vec,
                      u32 num_vec, u32 *fail_vec, u32 *fail_cell);

#endif
