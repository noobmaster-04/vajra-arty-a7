module h14_target(input wire clk,rst,scl,sda,output reg low);
 (* ASYNC_REG="TRUE", SHREG_EXTRACT="NO" *) reg [1:0] c,d;
 reg pc,pd;
 localparam IDLE=0,ADDR=1,ACK1=2,ACK2=3,DATA=4,SEND=5,LAST=6;
 reg [2:0] state;
 reg [2:0] n;
 reg [7:0] shift,reply;
 reg reading;
 always @(posedge clk) begin
   if(rst) begin
     c<=3;d<=3;pc<=1;pd<=1;low<=0;state<=IDLE;n<=0;shift<=0;reply<=8'ha5;reading<=0;
   end else begin
     c<={c[0],scl};d<={d[0],sda};pc<=c[1];pd<=d[1];
     if(pc && c[1] && pd!=d[1]) begin
       state<=d[1]?IDLE:ADDR; n<=0;low<=0;shift<=0;reading<=0;
     end else if(!pc && c[1]) begin
       if(state==ADDR || state==DATA) begin
         shift<={shift[6:0],d[1]}; n<=n+1'b1;
         if(n==7) begin
           if(state==ADDR) begin
             reading<=d[1];state<=shift[6:0]==7'h42 ? ACK1:IDLE;
           end else begin reply<=~{shift[6:0],d[1]};state<=ACK1;end
         end
       end else if(state==LAST) state<=IDLE;
     end else if(pc && !c[1]) begin
       case(state)
         ACK1: begin low<=1;state<=ACK2;end
         ACK2: begin
           n<=0;shift<=reply;
           if(reading) begin low<=~reply[7];state<=SEND;end
           else begin low<=0;state<=DATA;end
         end
         SEND: begin
           if(n==7) begin low<=0;state<=LAST;end
           else begin low<=~shift[6];shift<={shift[6:0],1'b0};n<=n+1'b1;end
         end
         default: low<=0;
       endcase
     end
   end
 end
endmodule
