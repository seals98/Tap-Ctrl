/* AXI to JTAG Converter (PG437) 용 최소 드라이버 */
#ifndef AXI_JTAG_H
#define AXI_JTAG_H

#include "xil_types.h"

/* 레지스터 오프셋 (OpenOCD xlnx_axi_xvc 드라이버 기준, PG437 과 대조할 것) */
#define AXI_JTAG_LENGTH  0x00   /* 시프트할 비트 수 (1~32)            */
#define AXI_JTAG_TMS     0x04   /* TMS 비트열, bit0 부터 출력          */
#define AXI_JTAG_TDI     0x08   /* TDI 비트열, bit0 부터 출력          */
#define AXI_JTAG_TDO     0x0C   /* 캡처된 TDO, 먼저 나온 비트가 bit0   */
#define AXI_JTAG_CTRL    0x10   /* bit0: 1 을 쓰면 시작, 완료되면 0    */

#define JTAG_OK          0
#define JTAG_TIMEOUT     (-1)

/* 모든 함수는 JTAG_OK 또는 JTAG_TIMEOUT 을 반환한다. tdo 는 NULL 가능. */

/* [1단계] TCK 를 nbits(1~32) 번 내보낸다. IP 를 직접 다루는 유일한 함수. */
int jtag_shift(UINTPTR base, u32 nbits, u32 tms, u32 tdi, u32 *tdo);

/* [2단계] TAP 상태 이동. 모두 Run-Test/Idle 에서 끝난다. */
int jtag_reset(UINTPTR base);
int jtag_scan_ir(UINTPTR base, u32 nbits, u32 tdi, u32 *tdo);
int jtag_scan_dr(UINTPTR base, u32 nbits, u32 tdi, u32 *tdo);

/* 32비트보다 긴 DR 스캔. nbits >= 1, 배열은 word0 의 bit0 부터 전송한다. */
int jtag_scan_dr_buf(UINTPTR base, u32 nbits, const u32 *tdi, u32 *tdo);

#endif
