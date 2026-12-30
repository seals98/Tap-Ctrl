#include <stddef.h>
#include "scan_test.h"

/* 길이 측정에 2*MAX+1 비트가 필요하다. */
#define BUF_WORDS SCAN_WORDS(2U * SCAN_MAX_LEN + 1U)

static u32 tx[BUF_WORDS];
static u32 rx[BUF_WORDS];

static u32 get_bit(const u32 *buf, u32 n)
{
    return (buf[n / 32U] >> (n % 32U)) & 1U;
}

/* 캡처 1 클럭 (scan_en=0) 후 nbits 시프트 (scan_en=1) */
static int pins_xfer(UINTPTR base, u32 nbits, const u32 *tdi, u32 *tdo)
{
    int rc = jtag_shift(base, 1, 0, 0, NULL);

    while (rc == JTAG_OK && nbits > 0) {
        u32 n = (nbits > 32) ? 32 : nbits;

        rc = jtag_shift(base, n, 0xFFFFFFFFU, *tdi++, tdo++);
        nbits -= n;
    }
    return rc;
}

/* 두 방식 모두 "캡처 1회 + nbits 시프트" 이므로 검사 코드는 공통이다. */
static int scan_xfer(const scan_chain_t *c, u32 nbits, const u32 *tdi, u32 *tdo)
{
    return (c->access == SCAN_VIA_PINS)
               ? pins_xfer(c->base, nbits, tdi, tdo)
               : jtag_scan_dr_buf(c->base, nbits, tdi, tdo);
}

int scan_release(const scan_chain_t *c)
{
    return (c->access == SCAN_VIA_PINS) ? JTAG_OK : jtag_reset(c->base);
}

int scan_select(const scan_chain_t *c)
{
    int rc;

    if (c->access == SCAN_VIA_PINS)
        return JTAG_OK;

    rc = jtag_reset(c->base);

    return (rc != JTAG_OK) ? rc
                           : jtag_scan_ir(c->base, c->ir_len, c->ir_scan, NULL);
}

/*
 * 0 을 MAX 개 넣어 체인을 비운 뒤 1 을 하나 넣는다.
 * 그 1 이 TDO 에 나올 때까지 걸린 클럭 수가 체인 길이이다.
 */
int scan_measure_length(const scan_chain_t *c, u32 *len)
{
    u32 i;
    int rc;

    for (i = 0; i < BUF_WORDS; i++)
        tx[i] = 0;
    tx[SCAN_MAX_LEN / 32U] = 1U << (SCAN_MAX_LEN % 32U);

    rc = scan_xfer(c, 2U * SCAN_MAX_LEN + 1U, tx, rx);
    if (rc != JTAG_OK)
        return rc;

    for (i = 0; i <= SCAN_MAX_LEN; i++) {
        if (get_bit(rx, SCAN_MAX_LEN + i)) {
            *len = i;
            return (i == 0) ? SCAN_FAIL : SCAN_OK;  /* 0 이면 TDO 가 1 고정 */
        }
    }
    *len = 0;
    return SCAN_FAIL;                               /* 1 이 나오지 않음 */
}

/*
 * 0011 반복은 0->0, 0->1, 1->1, 1->0 천이를 모두 만든다.
 * 스캔을 나누면 그 사이의 캡처가 체인을 덮어쓰므로, 한 번의 스캔으로
 * 2*L 비트를 연속 시프트하고 L 비트 늦게 나온 값을 비교한다.
 */
int scan_flush_test(const scan_chain_t *c, u32 *fail_bit)
{
    u32 len = c->chain_len;
    u32 i;
    int rc;

    for (i = 0; i < SCAN_WORDS(2U * len); i++)
        tx[i] = 0xCCCCCCCCU;

    rc = scan_xfer(c, 2U * len, tx, rx);
    if (rc != JTAG_OK)
        return rc;

    for (i = 0; i < len; i++) {
        if (get_bit(rx, len + i) != get_bit(tx, i)) {
            *fail_bit = i;
            return SCAN_FAIL;
        }
    }
    return SCAN_OK;
}

/*
 * 스캔 1회 = 캡처 (이전 패턴의 응답) + 시프트 (응답 읽기).
 * 응답을 읽으면서 다음 패턴을 동시에 넣으므로 스캔은 num_vec + 1 회이다.
 *
 *   스캔 0 : 넣기 = vec[0]   읽기 = 버림
 *   스캔 1 : 넣기 = vec[1]   읽기 = vec[0] 의 응답
 *   ...
 *   스캔 N : 넣기 = vec[N-1] 읽기 = vec[N-1] 의 응답
 */
int scan_capture_test(const scan_chain_t *c, const scan_vector_t *vec,
                      u32 num_vec, u32 *fail_vec, u32 *fail_cell)
{
    u32 s, i;

    for (s = 0; s <= num_vec; s++) {
        const u32 *load = vec[(s < num_vec) ? s : num_vec - 1U].load;
        int rc = scan_xfer(c, c->chain_len, load, rx);

        if (rc != JTAG_OK)
            return rc;
        if (s == 0)
            continue;

        for (i = 0; i < c->chain_len; i++) {
            if (get_bit(vec[s - 1U].mask, i) &&
                get_bit(rx, i) != get_bit(vec[s - 1U].expect, i)) {
                *fail_vec = s - 1U;
                *fail_cell = i;
                return SCAN_FAIL;
            }
        }
    }
    return SCAN_OK;
}
