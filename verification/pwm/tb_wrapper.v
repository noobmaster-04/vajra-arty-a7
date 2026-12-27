`timescale 1ns/1ps

module tb_wrapper;

    reg CLK = 0;
    reg RST_N = 0;

    always #10 CLK = ~CLK;

    mkTbVajraPWM dut (
        .CLK(CLK),
        .RST_N(RST_N)
    );

    initial begin
        $dumpfile("build/pwm_test/pwm.vcd");
        $dumpvars(0, tb_wrapper);

        repeat (10) @(negedge CLK);
        RST_N = 1;

        repeat (100000) @(posedge CLK);

        $fatal(1, "FAIL: Simulation timeout");
    end

endmodule
