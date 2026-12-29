module exu (
	input[31:0] rs1_data,
	input[31:0] rs2_data,
	input[31:0] imm,

	input alu_op,
	input alu_src2_imm,
	input alu_src1_zero,

	output reg [31:0] alu_result
);
	
	wire[31:0] src1 = alu_src1_zero ? 32'd0 : rs1_data;
	wire[31:0] src2 = alu_src2_imm ? imm : rs2_data;

	always @(*) begin
		alu_result = 32'd0;

		case(alu_op)
			1'b0: alu_result = src1 + src2; // ALU_ADD
			default:;
		endcase
	end

endmodule
