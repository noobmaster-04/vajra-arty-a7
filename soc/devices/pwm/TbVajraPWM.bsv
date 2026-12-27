package TbVajraPWM;
  import pwm::*;
  import StmtFSM::*;

  (* synthesize *)
  module mkTbVajraPWM(Empty);
    User_ifc#(32, 32, 16) dut <- mkpwm_single_clock;
    Reg#(Bit#(16)) high_cycles <- mkReg(0);
    Reg#(Bit#(16)) rising_edges <- mkReg(0);
    Reg#(Bit#(16)) remaining <- mkReg(0);
    Reg#(Bit#(1)) previous <- mkReg(0);

    // Independent monitor samples consecutive bus-clock cycles.
    rule measure_samples (remaining != 0);
      let sample_value = dut.io.pwm_o;
      high_cycles <= high_cycles + zeroExtend(sample_value);
      rising_edges <= rising_edges + ((sample_value == 1 && previous == 0) ? 1 : 0);
      previous <= sample_value;
      remaining <= remaining - 1;
    endrule

    function Action require(Bool ok, String message);
      action
        if (!ok) begin
          $display("FAIL: %s", message);
          $finish(1);
        end
      endaction
    endfunction

    function Action writeReg(Bit#(32) addr, Bit#(32) data, AccessSize size);
      action
        let ok <- dut.write_req(addr, data, size);
        if (!ok) begin
          $display("FAIL: write at %h", addr);
          $finish(1);
        end
      endaction
    endfunction

    function Action startMeasure(Bit#(16) cycles);
      action
        high_cycles <= 0;
        rising_edges <= 0;
        previous <= dut.io.pwm_o;
        remaining <= cycles;
      endaction
    endfunction

    Stmt test = seq
      writeReg('h0, 8, HWord);
      writeReg('h4, 3, HWord);
      writeReg('hc, 0, HWord);
      writeReg('h8, 'h16, Byte);
      repeat (16) noAction;
      startMeasure(16);
      await(remaining == 0);
      require(high_cycles == 6 && rising_edges == 2,
              "divisor 0, period and duty 3/8");

      writeReg('hc, 1, HWord);
      repeat (16) noAction;
      startMeasure(16);
      await(remaining == 0);
      require(high_cycles == 6 && rising_edges == 2,
              "divisor 1, period and duty 3/8");

      writeReg('hc, 2, HWord);
      repeat (64) noAction;
      startMeasure(64);
      await(remaining == 0);
      require(high_cycles == 24 && rising_edges == 2,
              "divisor 2, period and duty 3/8");

      writeReg('hc, 5, HWord);
      repeat (160) noAction;
      startMeasure(160);
      await(remaining == 0);
      require(high_cycles == 60 && rising_edges == 2,
              "divisor 5, period and duty 3/8");

      writeReg('hc, 0, HWord);
      writeReg('h4, 0, HWord);
      repeat (16) noAction;
      require(dut.io.pwm_o == 0, "zero duty");
      writeReg('h4, 8, HWord);
      repeat (16) noAction;
      require(dut.io.pwm_o == 1, "full duty");
      writeReg('h8, 'h06, Byte);
      require(dut.io.pwm_o == 0, "output disabled");

      writeReg('h8, 'h90, Byte);
      repeat (4) noAction;
      require(dut.io.pwm_o == 0 && dut.sb_interrupt == 0,
              "counter reset");
      writeReg('h0, 4, HWord);
      writeReg('h8, 'h14, Byte);
      repeat (12) noAction;
      require(dut.io.pwm_o == 1 && dut.sb_interrupt == 1,
              "one-shot terminal interrupt");
      repeat (12) noAction;
      require(dut.sb_interrupt == 1, "one-shot stays at terminal");

      writeReg('h8, 'h90, Byte);
      repeat (4) noAction;
      writeReg('h8, 'h1c, Byte);
      repeat (16) noAction;
      startMeasure(16);
      await(remaining == 0);
      require(high_cycles == 4 && rising_edges == 4,
              "continuous timer terminal pulse");

      action
        let ok <- dut.write_req('h0, 8, Byte);
        require(!ok, "incorrect period access width");
      endaction
      action
        let r <- dut.read_req('h0, HWord);
        let {ok, data} = r;
        require(ok && data[15:0] == 4, "period readback");
      endaction
      $display("PASS: VAJRA PWM directed smoke tests");
      $finish(0);
    endseq;
    mkAutoFSM(test);
  endmodule
endpackage
