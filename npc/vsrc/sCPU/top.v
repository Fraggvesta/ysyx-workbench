module top(
	input clk,
	output [7:0] result
);

	wire[7:0] instr;
	wire[1:0] rd, rs1, rs2, opcode;
	wire[3:0] imm, addr;
	reg [7:0] pc, pc_next, out;
	reg[7:0] rf[3:0];
	
	assign opcode = instr[7:6];
	assign rd = instr[5:4];
	assign rs1 = instr[3:2];
	assign rs2 = instr[1:0];
	assign imm = instr[3:0];
	assign addr = instr[5:2];
	wire we = (opcode == 2'b00) || (opcode == 2'b10);

	rom rom_inst(
		.instr(instr),
		.pc(pc)
	);

	always @(posedge clk) begin
		pc <= pc_next;
		if(we) rf[rd] <= out;
	end

	always @(*) begin
		pc_next = pc + 8'd1;
		case(opcode)
			2'b00: out = rf[rs1] + rf[rs2];
			2'b10: out = {4'b0000, imm};
			2'b11: if(rf[0] != rf[rs2]) pc_next = {4'b0000, addr};
		default:;
		endcase
	end
	
	assign result = rf[2]; 
endmodule
