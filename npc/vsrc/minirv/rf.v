module rf (
	input clk,
	input [3:0] rd,
	input [31:0] rd_data,
	input [3:0] rs1,
	input [3:0] rs2,
	input gpr_we,

	output [31:0] rs1_data,
	output [31:0] rs2_data
);
	
	reg[31:0] gpr[15:0];
	always @(posedge clk) begin
		if(gpr_we && rd != 0) gpr[rd] <= rd_data;
	end
	
 assign rs1_data = gpr[rs1];
 assign rs2_data = gpr[rs2];
endmodule
