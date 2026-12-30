module top (
	input clk
);
	/* verilator lint_off UNUSEDSIGNAL */	
	wire [4:0] rd, rs1, rs2; 
	/* verilator lint_on UNUSEDSIGNAL */
	wire [31:0]  next_pc, imm, inst;
	wire alu_op, gpr_we, is_jump, alu_src2_imm, alu_src1_zero, mem_re, mem_we, is_ebreak;
	wire [31:0] rd_data, rs1_data, rs2_data, alu_result, load_data;
	wire [1:0] wbu_sel, mem_size;
	reg [31:0] pc;

	import "DPI-C" function void terminate(); 

	always @(posedge clk) begin
		if(is_ebreak) terminate();
	end	

	ifu ifu_instance(
		.pc(pc), .inst(inst)
	);

	idu idu_instance(
		.inst(inst), .rd(rd), .rs1(rs1), .rs2(rs2),
		.imm(imm), .alu_op(alu_op), .gpr_we(gpr_we),
		.wbu_sel(wbu_sel), .is_jump(is_jump), .alu_src2_imm(alu_src2_imm),
		.alu_src1_zero(alu_src1_zero), .mem_re(mem_re), .mem_we(mem_we),
	 	.mem_size(mem_size), .is_ebreak(is_ebreak)
	);

	exu exu_instance(
		.rs1_data(rs1_data), .rs2_data(rs2_data),
		.imm(imm), .alu_op(alu_op),
		.alu_src2_imm(alu_src2_imm), .alu_src1_zero(alu_src1_zero), 
		.alu_result(alu_result)
	);

	lsu lsu_instance(
		.clk(clk), .addr(alu_result), .mem_wdata_not_shifted(rs2_data),
	 	.mem_re(mem_re), .mem_we(mem_we), 
		.mem_size(mem_size), .load_data(load_data) 
	);

	wbu wbu_instance(
		.alu_result(alu_result), .pc(pc),
		.load_data(load_data), .wbu_sel(wbu_sel),
		.is_jump(is_jump), .rd_data(rd_data), .next_pc(next_pc)
	);

	rf rf_instance(
		.clk(clk), .rd(rd[3:0]), .rd_data(rd_data), .rs1(rs1[3:0]), .gpr_we(gpr_we),
		.rs2(rs2[3:0]), .rs1_data(rs1_data), .rs2_data(rs2_data)	
	);

	always @(posedge clk) begin
		pc <= next_pc;
	end

endmodule
