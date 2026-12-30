/* PC 시뮬레이션용 대체 헤더. 구현은 sim_axi_jtag.c 에 있다. */
#ifndef XIL_IO_H
#define XIL_IO_H
#include "xil_types.h"
void Xil_Out32(UINTPTR addr, u32 val);
u32 Xil_In32(UINTPTR addr);
#endif
