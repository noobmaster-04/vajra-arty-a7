# Internal BSCAN JTAG clock
create_clock -name tck_internal -period 200.000 [get_pins bse2_inst/TCK]
