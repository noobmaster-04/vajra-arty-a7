`timescale 1ns/1ps
module tb;
reg clk=0,rst=1,cs=1,ck=1,di=0;
wire so,oe;
h15_spi dut(clk,rst,cs,ck,di,so,oe);
always #10 clk=~clk;
integer i,j;
reg [7:0] q;
initial begin
 #101;rst=0;
 for(i=0;i<256;i=i+1)begin
 #200; if(oe!==0)$fatal;cs=0;#160;
 for(j=7;j>=0;j=j-1)begin
 ck=0;di=i[j];#160;if(oe!==0)$fatal;ck=1;#160;
 end
 for(j=7;j>=0;j=j-1)begin
 ck=0;#160;if(oe!==1)$fatal;q[j]=so;ck=1;#160;
 end
 cs=1;if(q!==~i[7:0])$fatal(1,"bad %x %x",i,q);
 end
 #200;if(oe!==0)$fatal;
 $display("PASS slave 256 patterns");$finish;
end
endmodule
