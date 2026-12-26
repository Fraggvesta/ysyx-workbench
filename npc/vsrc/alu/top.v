module top(
	input [3:0] a,
	input [3:0] b,
	input [2:0] sel,

	output reg [3:0] result,
	output reg carry,
	output reg zero,
	output reg overflow
);

	wire [3:0] b_inv = ~b;
	always @(*) begin
		zero = 1'b0;
		overflow = 1'b0;
		carry = 1'b0;
		case(sel)
			3'b000: begin
			 	{carry, result} = a + b;
				overflow = (a[3] == b[3]) && (result[3] != a[3]);
				zero = ~(| result);
			end
			3'b001: begin
				{carry, result} = a + b_inv + 1'b1; 
				overflow = (a[3] != b[3]) && (result[3] != a[3]);
				zero = ~(| result);
			end
			3'b010: result = ~a;
			3'b011: result = a & b;
			3'b100:	result = a | b;
			3'b101:	result = a ^ b;
			3'b110:	result = {3'b000, $signed(a) < $signed(b)};
			3'b111:	result = {3'b000, a == b};
		endcase
	end
	
endmodule
