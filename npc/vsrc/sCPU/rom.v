module rom(
	input [7:0] pc,
  output reg [7:0] instr
);

  always @(*) begin
    case (pc)
      8'd0: instr = 8'b10001010;  // li r0, 10
      8'd1: instr = 8'b10010000;  // li r1, 0
      8'd2: instr = 8'b10100000;  // li r2, 0
      8'd3: instr = 8'b10110001;  // li r3, 1
      8'd4: instr = 8'b00010111;  // add r1, r1, r3
      8'd5: instr = 8'b00101001;  // add r2, r2, r1
      8'd6: instr = 8'b11010001;  // bner0 r1, 4
      8'd7: instr = 8'b11011111;  // bner0 r3, 7
      default: instr = 8'b0;
    endcase
  end
endmodule
