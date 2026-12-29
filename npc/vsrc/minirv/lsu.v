module lsu (
	input [31:0] raddr,
	input mem_re,
/* verilator lint_off UNUSEDSIGNAL */
	input mem_we,
/* verilator lint_on UNUSEDSIGNAL */		
	input [1:0] mem_size,
	output reg [31:0] load_data
);

	import "DPI-C" function int pmem_read(input int raddr);
	wire [31:0] mem_rdata = mem_re ? pmem_read(raddr) : 32'd0;
	
	always @(*) begin
		case(mem_size)
			2'b00: load_data = {{24{1'b0}}, mem_rdata[7:0]}; //TODO: now it takes func3[1:0] but in the end it will need whole func3 to differ between signed and unsigned
			2'b01: load_data = {{16{1'b0}}, mem_rdata[15:0]};
			2'b10: load_data = mem_rdata;
			default: load_data = 32'd0;
		endcase
	end
endmodule
