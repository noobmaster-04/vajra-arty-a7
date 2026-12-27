// SPI mode 3. Oversample at core_clk; 8 core cycles per half period.
module h15_spi(input wire clk,rst,cs_n,sck,mosi,output wire miso,oe);
 (* ASYNC_REG="TRUE", SHREG_EXTRACT="NO" *) reg [1:0] cs,ck,di;
 reg prev;
 reg [4:0] count;
 reg [7:0] rx,tx;
 assign oe = !rst && !cs[1] && count>=8 && count<=16;
 assign miso=tx[7];
 always @(posedge clk) begin
   if(rst) begin cs<=3; ck<=3; di<=0; prev<=1; count<=0; rx<=0; tx<=0; end
   else begin
     cs<={cs[0],cs_n}; ck<={ck[0],sck}; di<={di[0],mosi}; prev<=ck[1];
     if(cs[1]) begin count<=0; rx<=0; tx<=0; end
     else if(!prev && ck[1] && count<16) begin
       if(count<8) rx<={rx[6:0],di[1]};
       count<=count+1'b1;
     end else if(prev && !ck[1]) begin
       if(count==8) tx<=~rx;
       else if(count>8) tx<={tx[6:0],1'b0};
     end
   end
 end
endmodule
