#include <nvboard.h>
#include <Vtop.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static Vtop top; 
void nvboard_bind_all_pins(Vtop* top);

int main () {
	nvboard_bind_all_pins(&top);
	nvboard_init();
	while(1) {
		nvboard_update();
		top.eval();
		int a = top.a, b = top.b;
		int sa = a < 8 ? a : a - 16;
		int sb = b < 8 ? b : b - 16;

		switch (top.sel) {
			case 0:
				assert(top.result == ((a + b) & 0xf));
				assert(top.overflow == (sa + sb < -8 || sa + sb > 7));
				assert(top.carry == (a + b > 15));
				assert(top.zero == (top.result == 0));
				break;
			case 1:
				assert(top.result == ((a - b) & 0xf));
				assert(top.overflow == (sa - sb < -8 || sa - sb > 7));
				assert(top.carry == (a >= b));
				assert(top.zero == (top.result == 0));
				break;
			case 2: assert(top.result == (~a & 0xf)); break;
			case 3: assert(top.result == (a & b));    break;
			case 4: assert(top.result == (a | b));    break;
			case 5: assert(top.result == (a ^ b));    break;
			case 6: assert(top.result == (sa < sb));  break;
			case 7: assert(top.result == (a == b));   break;
		}	
	}

	return 0;
}

