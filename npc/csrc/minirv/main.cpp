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
  0x03000513,  // 00: addi a0, zero, 0x30
  0x00052583,  // 04: lw   a1, 0(a0)
  0x00054603,  // 08: lbu  a2, 0(a0)
  0x00154683,  // 0c: lbu  a3, 1(a0)
  0x00254703,  // 10: lbu  a4, 2(a0)
  0x00354783,  // 14: lbu  a5, 3(a0)
  0x00452283,  // 18: lw   t0, 4(a0)
  0x00754303,  // 1c: lbu  t1, 7(a0)
  0x00850393,  // 20: addi t2, a0, 8
  0xffc3a403,  // 24: lw   s0, -4(t2)
  0xff83c503,  // 28: lbu  a0, -8(t2)
  0x00100073,  // 2c: ebreak
  0x12345678,  // 30: data
  0x90abcdef,  // 34: data
};

static VerilatedFstC* tfp;
static uint64_t sim_time = 0;
static Vtop top; 
void nvboard_bind_all_pins(Vtop* top);

extern "C" int pmem_read (int addr) {
	return (uint32_t)M[addr >> 2];
}

/*extern void pmem_write(input int waddr, input int wdata, input byte wmask) {
	M[addr >> 2] = wdata & wmask;
} */

void dut_single_cycle() {
	top.clk = 0; top.eval(); tfp->dump(sim_time++);
	top.clk = 1; top.eval(); tfp->dump(sim_time++);
}

extern void terminate() {
	std::cout << "Program hit ebreak\n";
	tfp->close();
  std::exit(0);
}

int main () {
	Verilated::traceEverOn(true);
	tfp = new VerilatedFstC;
	top.trace(tfp, 10);
	tfp->open("wave.fst");
	nvboard_bind_all_pins(&top);
	nvboard_init();
	int stop = 0;
	while(1) {
		nvboard_update();
		dut_single_cycle();
	}

	return 0;
}

	
