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

clean:
	rm -rf build

.PHONY: sim trace clean
