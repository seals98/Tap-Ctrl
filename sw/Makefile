# PC 시뮬레이션 전용. 보드용 빌드는 Vitis 에서 src/ 만 추가한다.
CC     ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror

sim: build/jtag_sim
	./build/jtag_sim

trace: build/jtag_sim
	JTAG_TRACE=1 ./build/jtag_sim

build/jtag_sim: $(wildcard src/*.c src/*.h sim/*.c sim/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -Isim -Isrc $(filter %.c,$^) -o $@

# SoC 스캔 체인 검증 예제 (스캔 핀 직접 연결 / JTAG DR)
scan: build/scan_pins_sim build/scan_dr_sim
	SCAN_PINS=1 ./build/scan_pins_sim
	./build/scan_dr_sim

# 고장을 주입했을 때 FAIL 로 검출되어야 성공이다.
scan-fault: build/scan_pins_sim build/scan_dr_sim
	! SCAN_PINS=1 SCAN_FAULT=chain ./build/scan_pins_sim
	! SCAN_PINS=1 SCAN_FAULT=logic ./build/scan_pins_sim
	! SCAN_FAULT=chain ./build/scan_dr_sim
	! SCAN_FAULT=logic ./build/scan_dr_sim

SCAN_DEPS = src/axi_jtag.c src/axi_jtag.h $(wildcard scan/*.c scan/*.h sim/*.c sim/*.h)

build/scan_pins_sim: SCAN_ACCESS = SCAN_VIA_PINS
build/scan_dr_sim:   SCAN_ACCESS = SCAN_VIA_JTAG_DR
build/scan_pins_sim build/scan_dr_sim: $(SCAN_DEPS)
	mkdir -p build
	$(CC) $(CFLAGS) -DSCAN_ACCESS=$(SCAN_ACCESS) -Isim -Isrc -Iscan $(filter %.c,$^) -o $@

clean:
	rm -rf build

.PHONY: sim trace scan scan-fault clean
