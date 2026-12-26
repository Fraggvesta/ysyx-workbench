#include <nvboard.h>
#include <Vtop.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "verilated_fst_c.h"
#include "Vtop___024root.h"

static VerilatedFstC* tfp;
static uint64_t sim_time = 0;
static Vtop top; 
void nvboard_bind_all_pins(Vtop* top);
void ref_inst_cycle();
uint8_t* ref_get_regs();
uint8_t ref_get_pc();

void dut_single_cycle() {
	top.clk = 0; top.eval(); tfp->dump(sim_time++);
	top.clk = 1; top.eval(); tfp->dump(sim_time++);
}

int check_regs(uint8_t *dut_regs, uint8_t *ref_regs) {
	for(int i = 0; i < 4; i++) {
		if(dut_regs[i] != ref_regs[i]) {
			return 1;
		}
	}

	return 0;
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
		uint8_t *dut_regs = &top.rootp->top__DOT__rf[0];
		uint8_t *ref_regs = ref_get_regs();
		nvboard_update();
		dut_single_cycle();
		ref_inst_cycle();
		int is_diff = check_regs(dut_regs, ref_regs);
		if (is_diff) {
			printf("PC values at stop - REF:%d DUT:%d\n", ref_get_pc(), top.rootp->top__DOT__pc);
			printf("GPR different\n");
			printf("Simulation stop\n");
			tfp->close();
			stop = 1;
		}

		if(top.rootp->top__DOT__pc != ref_get_pc()) {
			printf("PCs missmatch REF: %d DUT: %d\n", ref_get_pc(), top.rootp->top__DOT__pc);
			stop = 1;
		}
		
		if(stop) {break;}

		if(sim_time == 200) {
			tfp->close();
		}
	}

	return 0;
}

