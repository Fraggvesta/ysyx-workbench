
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "Vtop.h"
#include "verilated.h"
#include <nvboard.h>

void nvboard_bind_all_pins(Vtop* top);	
int main ( ) {
	Vtop* top = new Vtop;
	nvboard_init();
	nvboard_bind_all_pins(top);
	
	while (1) {
		nvboard_update();
		top->eval();
		printf("a = %d, b = %d, f = %d\n", top->a, top->b, top->f);
		assert(top->f == (top->a ^ top->b));
	}
	
	return 0;
}
