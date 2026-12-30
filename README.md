# Tap-Ctrl

VMK180(Versal)에서 MicroBlaze 로 AXI to JTAG Converter(PG437)를 제어하는 예제.

```
MicroBlaze --AXI4-Lite--> AXI to JTAG Converter --TCK/TMS/TDI/TDO--> 타깃
```

| 파일 | 내용 |
|---|---|
| `sw/src/axi_jtag.c` | 드라이버: 시프트, 리셋, IR/DR 스캔 |
| `sw/src/main.c` | 예제: IDCODE 읽기, BYPASS 확인 |
| `sw/scan/` | 예제: SoC 스캔 체인 검증 (길이, flush, 캡처) |
| `sw/sim/` | 보드 없이 PC 에서 실행하기 위한 가상 IP + TAP |

## PC 에서 실행

```sh
cd sw
make sim      # 결과만 출력
make trace    # TCK 마다 TAP 상태 출력
make scan     # 스캔 체인 검증
make scan-fault   # 고장을 주입해 검출되는지 확인
```

## 보드에서 실행

1. Vitis 에서 MicroBlaze 용 Empty C Application 을 만들고 `sw/src/` 의 파일만 추가한다.
   `sw/sim/` 은 BSP 헤더와 충돌하므로 추가하지 않는다.
2. `xparameters.h` 에 `XPAR_AXI_JTAG_0_BASEADDR` 가 없으면 `AXI_JTAG_BASEADDR` 를
   Vivado Address Editor 의 주소로 정의한다.
3. 레지스터 오프셋을 PG437 과 대조한다. (OpenOCD `xlnx_axi_xvc` 드라이버를 기준으로 작성했다.)

스캔 핀이 직접 나와 있는 SoC 는 `SCAN_VIA_PINS` (기본값), TAP 의 DR 로 연결된 SoC 는
`SCAN_VIA_JTAG_DR` 을 쓴다. 핀 연결은 TCK=scan_clk, TMS=scan_en, TDI=scan_in, TDO=scan_out.

스캔 체인 예제는 `sw/src/axi_jtag.*` 와 `sw/scan/` 을 추가한다. `main()` 이 겹치므로
`sw/src/main.c` 는 제외한다. `main_scan.c` 의 IR 길이, 명령, 체인 길이, 벡터는 가상
타깃용이므로 실제 SoC 의 값으로 바꿔야 한다.
