#include <nvboard.h>
#include <Vtop.h>
#include <iostream>
#include <stdlib.h>
#include <assert.h>
#include "verilated_fst_c.h"
#include "svdpi.h"
#include "Vtop__Dpi.h"
#include <cstdlib>

static uint32_t M[256] = {
  0x12345537,  // 00: lui  a0, 0x12345
  0x67850513,  // 04: addi a0, a0, 0x678
  0x10000593,  // 08: addi a1, zero, 0x100
  0x00a5a023,  // 0c: sw   a0, 0(a1)
  0x00a5a223,  // 10: sw   a0, 4(a1)
  0x0005a603,  // 14: lw   a2, 0(a1)
  0x0ef00313,  // 18: addi t1, zero, 0xef
  0x00658023,  // 1c: sb   t1, 0(a1)
  0x0cd00313,  // 20: addi t1, zero, 0xcd
  0x006580a3,  // 24: sb   t1, 1(a1)
  0x0ab00313,  // 28: addi t1, zero, 0xab
  0x00658123,  // 2c: sb   t1, 2(a1)
  0x09000313,  // 30: addi t1, zero, 0x90
  0x006581a3,  // 34: sb   t1, 3(a1)
  0x0005a683,  // 38: lw   a3, 0(a1)
  0x0045a703,  // 3c: lw   a4, 4(a1)
  0x00a58323,  // 40: sb   a0, 6(a1)
  0x0045a783,  // 44: lw   a5, 4(a1)
  0x00c58593,  // 48: addi a1, a1, 12
  0xfea5ae23,  // 4c: sw   a0, -4(a1)
  0xffc5a403,  // 50: lw   s0, -4(a1)
	0x05c02283,
	0x00100073,  // 54: ebreak
	0xdeadbeef,
};


static VerilatedFstC* tfp;
static uint64_t sim_time = 0;
static Vtop top; 
void nvboard_bind_all_pins(Vtop* top);
static bool finished = false;

extern "C" int pmem_read (int addr) {
	return (uint32_t)M[addr >> 2];
}

extern "C" void pmem_write(int waddr, int wdata, char wmask) {
	uint32_t full = 0;
	for (int i = 0; i < 4; i++) {
		if ((wmask >> i) & 1) full |= 0xFFu << (i * 8);
	}

		M[waddr >> 2] = (M[waddr >> 2] & (~full)) | (wdata & full);
}

void dut_single_cycle() {
	top.clk = 0; top.eval(); tfp->dump(sim_time++);
	top.clk = 1; top.eval(); tfp->dump(sim_time++);
}

extern void terminate() {
	finished = true;
}

int main () {
	Verilated::traceEverOn(true);
	tfp = new VerilatedFstC;
	top.trace(tfp, 10);
	tfp->open("wave.fst");
	nvboard_bind_all_pins(&top);
	nvboard_init();
	int stop = 0;
	while(!finished) {
		nvboard_update();
		dut_single_cycle();
	}
	tfp->close();
	std::cout << "Program hit ebreak\n";
	return 0;
}

	
