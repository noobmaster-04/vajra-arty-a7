open_project ./fpga_project/c-class/c-class.xpr

file mkdir reports_final

set impl [get_runs core_impl_1]
set synth [get_runs core_synth_1]

launch_runs core_synth_1 -jobs 2
wait_on_run core_synth_1
puts "===== VERIFYING SYNTHESIS ====="

set status [get_property STATUS $synth]
puts $status

if {![string match "*Complete*" $status]} {
    error "Synthesis is incomplete"
}

if {[get_property NEEDS_REFRESH $synth]} {
    error "Synthesis results are out of date"
}

set cdc_script [file normalize ./jtag_cdc_post_synth.tcl]

if {![file exists $cdc_script]} {
    error "CDC constraint script missing"
}

puts "===== ATTACHING CDC CONSTRAINTS ====="

set_property STEPS.OPT_DESIGN.TCL.PRE \
    $cdc_script $impl

puts [get_property STEPS.OPT_DESIGN.TCL.PRE $impl]

puts "===== STARTING IMPLEMENTATION ====="

launch_runs core_impl_1 \
    -to_step write_bitstream \
    -jobs 2

wait_on_run core_impl_1

set impl_status [get_property STATUS $impl]

puts "IMPLEMENTATION STATUS: $impl_status"

if {![string match "*Complete*" $impl_status]} {
    error "Implementation did not complete"
}

open_run core_impl_1

puts "===== GENERATING FINAL REPORTS ====="

report_timing_summary \
    -delay_type min_max \
    -report_unconstrained \
    -check_timing_verbose \
    -max_paths 30 \
    -file reports_final/timing_routed.rpt

report_utilization \
    -file reports_final/utilization.rpt

report_utilization -hierarchical \
    -file reports_final/utilization_hierarchical.rpt

report_cdc -details \
    -file reports_final/cdc_routed.rpt

report_clock_interaction \
    -file reports_final/clock_interaction.rpt

report_clocks \
    -file reports_final/clocks.rpt

report_exceptions \
    -file reports_final/exceptions.rpt

report_bus_skew \
    -file reports_final/bus_skew.rpt

report_drc \
    -file reports_final/drc.rpt

report_methodology \
    -file reports_final/methodology.rpt

check_timing -verbose \
    -file reports_final/check_timing.rpt

report_power \
    -file reports_final/power_estimate.rpt

report_route_status \
    -file reports_final/route_status.rpt

puts "===== FINAL TIMING METRICS ====="

foreach metric {STATS.WNS STATS.TNS STATS.WHS STATS.THS} {
    puts "$metric = [get_property $metric $impl]"
}

puts "===== BITSTREAM LOCATION ====="

set run_dir [get_property DIRECTORY $impl]

puts [glob -nocomplain $run_dir/*.bit]

puts "===== VAJRA BUILD V3 COMPLETE ====="

close_project
exit
