#include <stdio.h>
#include <cstdint>


static uint32_t PC;
static uint32_t M[1048576] = {

  0x12345537,  // 00: lui  a0, 0x12345
  0x67850513,  // 04: addi a0, a0, 0x678
  0x10000593,  // 08: addi a1, zero, 0x100

  0x00a5a023,  // 0c: sw   a0, 0(a1)
  0x0005a603,  // 10: lw   a2, 0(a1)
  0x0005c683,  // 14: lbu  a3, 0(a1)
  0x0015c703,  // 18: lbu  a4, 1(a1)
  0x0025c783,  // 1c: lbu  a5, 2(a1)
  0x0035c283,  // 20: lbu  t0, 3(a1)

  0x0ef00313,  // 24: addi t1, zero, 0xef
  0x00658023,  // 28: sb   t1, 0(a1)
  0x0cd00313,  // 2c: addi t1, zero, 0xcd
  0x006580a3,  // 30: sb   t1, 1(a1)
  0x0ab00313,  // 34: addi t1, zero, 0xab
  0x00658123,  // 38: sb   t1, 2(a1)
  0x09000313,  // 3c: addi t1, zero, 0x90
  0x006581a3,  // 40: sb   t1, 3(a1)
  0x0005a383,  // 44: lw   t2, 0(a1)

  0x00858593,  // 48: addi a1, a1, 8
  0xfea5ae23,  // 4c: sw   a0, -4(a1)
  0xffc5a403,  // 50: lw   s0, -4(a1)
  0xffb5c483,  // 54: lbu  s1, -5(a1)
	0x00100073,
};

static uint32_t R[16];

bool ref_inst_cycle () {
	uint32_t inst = M[PC >> 2];
	uint32_t opcode = inst & 0x7F;
	uint32_t funct3 = (inst >> 12) & 0x07;

	bool is_addi = (opcode == 0x13) && (funct3 == 0);
	bool is_jalr = (opcode == 0x67) && (funct3 == 0);
	bool is_add  = (opcode == 0x33) && (funct3 == 0);
	bool is_lui  = (opcode == 0x37);
	bool is_lw  = (opcode == 0x03) && (funct3 == 2);
	bool is_lbu = (opcode == 0x03) && (funct3 == 4);
	bool is_sw  = (opcode == 0x23) && (funct3 == 2);
	bool is_sb  = (opcode == 0x23) && (funct3 == 0);
	bool is_ebreak = (inst == 0x00100073);

	uint32_t rd  = (inst >> 7)  & 0x1F;
	uint32_t rs1 = (inst >> 15) & 0x1F;
	uint32_t rs2 = (inst >> 20) & 0x1F;

	if (is_addi) {
		int imm = (int32_t)inst >> 20;
		if (rd != 0) R[rd] = R[rs1] + imm;
		PC+=4;
	}
	else if (is_jalr) {
		int imm = (int32_t)inst >> 20;
		if (rd != 0)	R[rd] = PC + 4;
		PC = (R[rs1] + imm) & 0xFFFFFFFE;
	}
	else if (is_add) {
		if (rd != 0) R[rd] = R[rs1] + R[rs2];
		PC+=4;
	}
	else if (is_lui) {
		int imm = (int32_t)inst >> 12;
		if (rd != 0) R[rd] = imm << 12;
		PC+=4;
	}
	else if(is_lw) {
		int imm = (int32_t)inst >> 20;
		uint32_t addr = R[rs1] + imm;
		R[rd] = M[addr >> 2];
		PC+=4;
	}
	else if(is_sw) {
		int imm = ((int32_t)(inst & 0xFE000000) >> 20) | ((inst >> 7) & 0x1F);
		uint32_t addr = R[rs1] + imm;
		M[addr >> 2] = R[rs2];
		PC+=4;
	}
	else if(is_lbu) {
		int imm = (int32_t)inst >> 20;
		uint32_t addr = R[rs1] + imm;
		uint32_t word = M[addr >> 2];
		uint8_t shift = addr & 3;
		int32_t byte = (word >> (shift * 8)) & 0xFF;
		R[rd] = byte;
		PC+=4;
	}
	else if(is_sb) {
		int imm = ((int32_t)(inst & 0xFE000000) >> 20) | ((inst >> 7) & 0x1F);
		uint32_t addr = R[rs1] + imm;
		uint8_t shift = (addr & 3) * 8;
		uint32_t byte = (R[rs2] & 0xFF) << shift;
		uint32_t mask =	~(0xFFu << shift);
		M[addr >> 2] = (M[addr >> 2] & mask) | byte; 
		PC+=4;
	}
	else if(is_ebreak) {
		printf("Program hit ebreak\n");
		printf("a2: %X a3: %X a4: %X a5: %X t0: %X	t2: %X	a1: %X	s0: %X s1: %X\n",
			 R[12], R[13], R[14], R[15], R[5], R[7], R[11], R[8], R[9]);
		return false;
	}

	return true;
}

