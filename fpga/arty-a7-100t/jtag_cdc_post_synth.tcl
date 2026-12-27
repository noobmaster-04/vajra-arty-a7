# VAJRA internal JTAG CDC constraints
# Validated against D10 synthesized netlist

set soc_clk [get_clocks clk_out1_clk_divider]
set jtag_clk [get_clocks tck_internal]

set req_data [get_cells -hier -filter {
    NAME =~ core/sync_request_to_dm/syncFIFO1Data_reg*
}]

set resp_data [get_cells -hier -filter {
    NAME =~ core/sync_response_from_dm/syncFIFO1Data_reg*
}]

if {[llength $req_data] == 0 ||
    [llength $resp_data] == 0} {
    error "JTAG FIFO registers missing"
}

set_max_delay -datapath_only 20.000 \
-from $req_data -to $soc_clk

set_max_delay -datapath_only 20.000 \
-from $resp_data -to $jtag_clk

set sync_pins [get_pins {
    core/sync_request_to_dm/dSyncReg1_reg/D
    core/sync_request_to_dm/sSyncReg1_reg/D
    core/sync_response_from_dm/dSyncReg1_reg/D
    core/sync_response_from_dm/sSyncReg1_reg/D
}]

if {[llength $sync_pins] != 4} {
    error "Unexpected synchronizer count"
}

set_false_path -to $sync_pins

set reset_cells [get_cells -hier -filter {
    NAME =~ core/sync_response_from_dm/dResetSync_reg*
}]

set reset_pins [get_pins -of_objects $reset_cells \
-filter {REF_PIN_NAME == PRE}]

if {[llength $reset_pins] != 2} {
    error "Unexpected reset synchronizer count"
}

set_false_path \
-from [get_cells proc_reset_inst/U0/FDRE_inst] \
-to $reset_pins
