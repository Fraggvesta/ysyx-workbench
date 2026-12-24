#include <nvboard.h>
#include <Vtop.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static Vtop top; 
void nvboard_bind_all_pins(Vtop* top);

void single_cycle() {
	top.clk = 0; top.eval();
	top.clk = 1; top.eval();
}

void reset(int n) {
	top.rst = 1;
	while (n -- > 0) single_cycle();
	top.rst = 0;
}

int main () {
	nvboard_bind_all_pins(&top);
	nvboard_init();
	reset(10);  // reset for 10 cycles
	while(1) {
		nvboard_update();
		single_cycle();
	}

	return 0;
}
