/*
 * PC 시뮬레이션: AXI to JTAG Converter 레지스터 + 가상 타깃 TAP 1개.
 * 환경변수 JTAG_TRACE=1 이면 TCK 마다 TAP 상태를 출력한다.
 * 환경변수 SCAN_FAULT=chain|logic 이면 스캔 체인에 고장을 주입한다.
 * 환경변수 SCAN_PINS=1 이면 TAP 대신 스캔 핀이 직접 연결된 타깃이 된다.
 * AMD IP 의 정확한 모델이 아니라 드라이버의 시퀀스를 확인하기 위한 것이다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xil_io.h"
#include "xparameters.h"

#define IR_LEN      6
#define IR_IDCODE   0x09U
#define IR_SCAN     0x02U         /* 스캔 체인을 DR 로 선택하는 가상 명령 */
#define IDCODE      0x1234A093U   /* 가상의 값 */

enum { TLR, RTI, SDS, CDR, SHDR, E1D, PDR, E2D, UDR,
       SIS, CIR, SHIR, E1I, PIR, E2I, UIR };

static const char *const name[] = {
    "Test-Logic-Reset", "Run-Test/Idle", "Select-DR", "Capture-DR",
    "Shift-DR", "Exit1-DR", "Pause-DR", "Exit2-DR", "Update-DR",
    "Select-IR", "Capture-IR", "Shift-IR", "Exit1-IR", "Pause-IR",
    "Exit2-IR", "Update-IR" };

/* next[상태][TMS] : IEEE 1149.1 TAP 상태 천이표 */
static const int next[16][2] = {
    [TLR]  = {RTI, TLR},   [RTI] = {RTI, SDS},  [SDS] = {CDR, SIS},
    [CDR]  = {SHDR, E1D},  [SHDR] = {SHDR, E1D}, [E1D] = {PDR, UDR},
    [PDR]  = {PDR, E2D},   [E2D] = {SHDR, UDR}, [UDR] = {RTI, SDS},
    [SIS]  = {CIR, TLR},   [CIR] = {SHIR, E1I}, [SHIR] = {SHIR, E1I},
    [E1I]  = {PIR, UIR},   [PIR] = {PIR, E2I},  [E2I] = {SHIR, UIR},
    [UIR]  = {RTI, SDS} };

static int state = PDR;           /* 전원 인가 직후의 임의 상태를 흉내 */
static u32 ir = 0, ir_sr, dr_sr;
static u32 reg_len, reg_tms, reg_tdi, reg_tdo;

/*
 * 가상 SoC 스캔 체인. ff[0] 이 TDO 쪽, ff[SCAN_LEN-1] 이 TDI 쪽이다.
 * 조합 논리: ff[i] <= ff[i] ^ ff[i+1]  (마지막 셀은 ff[0] 과 XOR)
 */
#define SCAN_LEN    40
static u32 ff[SCAN_LEN];

static int fault(const char *kind)
{
    const char *f = getenv("SCAN_FAULT");
    return f && strcmp(f, kind) == 0;
}

static void scan_capture(void)                  /* scan_en=0, 1 클럭 */
{
    u32 d[SCAN_LEN];
    for (int i = 0; i < SCAN_LEN; i++)
        d[i] = ff[i] ^ ff[(i + 1) % SCAN_LEN];
    if (fault("logic")) d[5] = 0;               /* 논리 출력 stuck-at-0 */
    memcpy(ff, d, sizeof(ff));
}

static u32 scan_shift(u32 tdi)                  /* scan_en=1, 1 클럭 */
{
    u32 out = ff[0];
    memmove(&ff[0], &ff[1], (SCAN_LEN - 1) * sizeof(ff[0]));
    ff[SCAN_LEN - 1] = tdi;
    if (fault("chain")) ff[17] = 0;             /* 체인 단선 stuck-at-0 */
    return out;
}

/* TCK 1 주기. TDO 를 반환한다. */
static u32 tck(u32 tms, u32 tdi)
{
    int from = state;
    int dr_len = (ir == IR_IDCODE) ? 32 : 1;     /* 그 외 명령은 BYPASS */
    u32 tdo = 0;

    if (getenv("SCAN_PINS")) {                   /* TMS = scan_en */
        if (tms) return scan_shift(tdi);
        tdo = ff[0];
        scan_capture();
        return tdo;
    }

    switch (state) {
    case CDR:  if (ir == IR_SCAN) scan_capture();
               dr_sr = (ir == IR_IDCODE) ? IDCODE : 0; break;
    case CIR:  ir_sr = 0x01; break;
    case SHDR: if (ir == IR_SCAN) { tdo = scan_shift(tdi); break; }
               tdo = dr_sr & 1; dr_sr = (dr_sr >> 1) | (tdi << (dr_len - 1)); break;
    case SHIR: tdo = ir_sr & 1; ir_sr = (ir_sr >> 1) | (tdi << (IR_LEN - 1)); break;
    }

    state = next[state][tms];
    if (state == TLR) ir = IR_IDCODE;
    if (state == UIR) ir = ir_sr;

    if (getenv("JTAG_TRACE"))
        printf("    TMS=%u TDI=%u TDO=%u  %s -> %s\n",
               tms, tdi, tdo, name[from], name[state]);
    return tdo;
}

static void bad(const char *what, unsigned long v)
{
    fprintf(stderr, "SIM ERROR: %s 0x%lx\n", what, v);
    exit(2);
}

void Xil_Out32(UINTPTR addr, u32 val)
{
    switch (addr - XPAR_AXI_JTAG_0_BASEADDR) {
    case 0x00: reg_len = val; break;
    case 0x04: reg_tms = val; break;
    case 0x08: reg_tdi = val; break;
    case 0x10:
        if (!(val & 1)) break;
        if (reg_len < 1 || reg_len > 32) bad("LENGTH", reg_len);
        reg_tdo = 0;
        for (u32 i = 0; i < reg_len; i++)
            reg_tdo |= tck((reg_tms >> i) & 1, (reg_tdi >> i) & 1) << i;
        break;
    default: bad("write address", (unsigned long)addr);
    }
}

u32 Xil_In32(UINTPTR addr)
{
    switch (addr - XPAR_AXI_JTAG_0_BASEADDR) {
    case 0x0C: return reg_tdo;
    case 0x10: return 0;          /* 즉시 완료 */
    default: bad("read address", (unsigned long)addr);
    }
    return 0;
}
