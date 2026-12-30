module idu(
	input[31:0] inst,
	output[4:0] rd,
	output[4:0] rs1, 
	output[4:0] rs2,
	
	output reg [31:0] imm,
	output reg alu_op,
	output reg gpr_we,
	output reg [1:0] wbu_sel,
	output reg is_jump,
	output reg alu_src2_imm,
	output reg alu_src1_zero,
	output reg mem_re,
	output reg mem_we,
	output reg [1:0] mem_size,
	output is_ebreak
);
	localparam ALU_ADD = 1'b0;
	localparam [1:0] ALU = 2'b00, PC = 2'b01, MEM = 2'b10;

	wire [6:0] opcode = inst[6:0];
	assign rd = inst[11:7];
	assign rs1 = inst[19:15];
	assign rs2 = inst[24:20];
	/* verilator lint_off UNUSEDSIGNAL */
	wire [31:0] imm_i = {{20{inst[31]}}, inst[31:20]};
	wire [31:0] imm_u = {{12{inst[31]}}, inst[31:12]};
	wire [31:0] imm_s = {{20{inst[31]}} ,inst[31:25], inst[11:7]};
	wire [2:0] funct3 = inst[14:12]; 
	wire [6:0] funct7 = inst[31:25];
	/* verilator lint_on UNUSEDSIGNAL */
	assign is_ebreak = (inst == 32'h00100073);
	
	always @(*) begin

		alu_op = ALU_ADD;
		gpr_we = 1'b0;
		wbu_sel = ALU;
		is_jump = 1'b0;
		imm = 32'd0;	
		alu_src2_imm = 1'b0;
		alu_src1_zero = 1'b0;
		mem_we = 1'b0;
		mem_re = 1'b0;
		mem_size = 2'b00;

			case(opcode)
				7'b0110011: begin // R-type
					gpr_we = 1'b1;
					case (funct3)
						3'b000: alu_op = ALU_ADD; // ADD
						default:;
					endcase				
				end

				7'b010011: begin  // I-type
					gpr_we = 1'b1;
					alu_src2_imm = 1'b1;
					imm = imm_i;
					case (funct3)
						3'b000: alu_op = ALU_ADD;
						default:;
					endcase 
				end

				7'b1100111: begin  // JALR
					gpr_we = 1'b1;
					wbu_sel = PC;
					is_jump = 1'b1;
					imm = imm_i;
					alu_src2_imm = 1'b1;
				end

				7'b0110111: begin // LUI
					gpr_we = 1'b1;
					imm = {imm_u[19:0], {12{1'b0}}};
					alu_src2_imm = 1'b1;
					alu_src1_zero = 1'b1;
				end

				7'b0000011: begin // LOAD
					gpr_we = 1'b1;
					alu_src2_imm = 1'b1;
					wbu_sel = MEM;
					imm = imm_i;
					mem_re = 1'b1;
					mem_size = funct3[1:0];
				end

				7'b0100011: begin // STORE
					mem_we = 1'b1;
					alu_src2_imm = 1'b1;
					imm = imm_s;
					mem_size = funct3[1:0];
				end

				default:;
			endcase
	end
	


	
endmodule
