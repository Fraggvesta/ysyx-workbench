module wbu (
	input [31:0] alu_result,
	input [31:0] pc,
	input [31:0] load_data,
	input [1:0] wbu_sel,
	input is_jump,

	output reg [31:0] rd_data,
	output [31:0] next_pc
);
	
	wire [31:0] pc_plus4 = pc + 32'd4;
	assign next_pc = is_jump ? {alu_result[31:1], 1'b0} : pc_plus4;

	always @(*) begin
		case(wbu_sel)
			2'b00: rd_data = alu_result;
			2'b01: rd_data = pc_plus4;
			2'b10: rd_data = load_data;
			default: rd_data = 32'd0;
		endcase
	end
endmodule
