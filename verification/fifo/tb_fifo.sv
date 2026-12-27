`timescale 1ns/1ps

module tb_fifo;

    parameter WIDTH = 41;
    parameter SRC_HALF = 100;
    parameter DST_HALF = 10;

    reg sCLK = 0;
    reg dCLK = 0;
    reg sRST = 1;

    reg sENQ = 0;
    reg dDEQ = 0;

    reg [WIDTH-1:0] sD_IN = 0;
    wire [WIDTH-1:0] dD_OUT;

    wire sFULL_N;
    wire dEMPTY_N;

    integer i;

    reg [WIDTH-1:0] expected;

    always #(SRC_HALF) sCLK = ~sCLK;

    initial begin
        #3;
        forever #(DST_HALF) dCLK = ~dCLK;
    end

    SyncFIFO1 #(
        .dataWidth(WIDTH)
    ) dut (
        .sCLK(sCLK),
        .dCLK(dCLK),
        .sRST(sRST),
        .sD_IN(sD_IN),
        .sENQ(sENQ),
        .dDEQ(dDEQ),
        .sFULL_N(sFULL_N),
        .dEMPTY_N(dEMPTY_N),
        .dD_OUT(dD_OUT)
    );

    initial begin

        #1;
        sRST = 0;

        #503;

        if (dEMPTY_N !== 0 || sFULL_N !== 0)
            $fatal(1, "FAIL: Reset state");

        sRST = 1;

        for (i = 0; i < 1000; i = i + 1) begin

            expected = {$urandom, $urandom};

            @(negedge sCLK);

            while (sFULL_N !== 1)
                @(negedge sCLK);

            sD_IN = expected;
            sENQ = 1;

            @(negedge sCLK);
            sENQ = 0;

            while (dEMPTY_N !== 1)
                @(negedge dCLK);

            repeat ($urandom_range(0,5))
                @(negedge dCLK);

            if (dD_OUT !== expected)
                $fatal(1,
                "FAIL: Transfer %0d Expected=%h Actual=%h",
                i, expected, dD_OUT);

            @(negedge dCLK);

            if (dEMPTY_N !== 1)
                $fatal(1, "FAIL: Data disappeared before dequeue");

            dDEQ = 1;

            @(posedge dCLK);
            #1;

            if (dEMPTY_N !== 0)
                $fatal(1, "FAIL: Dequeue was not accepted");

            @(negedge dCLK);
            dDEQ = 0;

            if (dEMPTY_N !== 0)
                $fatal(1, "FAIL: FIFO not empty after dequeue");

        end

        $display("PASS: %0d-bit FIFO, 1000 transfers", WIDTH);
        $finish;

    end

    initial begin
        #10000000;
        $fatal(1, "FAIL: Simulation timeout");
    end

endmodule
