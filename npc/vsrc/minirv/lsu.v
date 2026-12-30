module lsu (
	input clk,
	input [31:0] addr,
	input [31:0] mem_wdata_not_shifted,
	input mem_re,
/* verilator lint_off UNUSEDSIGNAL */
	input mem_we,
/* verilator lint_on UNUSEDSIGNAL */		
	input [1:0] mem_size,
	output reg [31:0] load_data
);

	import "DPI-C" function int pmem_read(input int raddr);
	import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);
	
	reg [3:0] wmask;
	wire [31:0] mem_rdata = mem_re ? pmem_read(addr) : 32'd0;
	wire [4:0] shift = {addr[1:0], 3'b000};
	wire [7:0] load_byte = mem_rdata[shift +: 8];
	wire [15:0] load_hw = addr[1] ? mem_rdata[31:16] : mem_rdata[15:0];
	wire [31:0] mem_wdata = mem_wdata_not_shifted << shift;

	always @(*) begin
		case(mem_size)
			2'b00: load_data = {{24{1'b0}}, load_byte}; //TODO: now it takes func3[1:0] but in the end it will need whole func3 to differ between signed and unsigned
			2'b01: load_data = {{16{1'b0}}, load_hw};
			2'b10: load_data = mem_rdata;
			default: load_data = 32'd0;
		endcase	
		case(mem_size)
			2'b00: wmask = 4'b0001 << addr[1:0];
			2'b01: wmask = 4'b0011 << addr[1:0];
			2'b10: wmask = 4'b1111;
			default: wmask = 4'b0000;
		endcase
	end


	always @(posedge clk) begin
		if(mem_we) pmem_write(addr, mem_wdata, {4'b0, wmask});	
	end
endmodule
