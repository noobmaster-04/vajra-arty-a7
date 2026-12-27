if {$argc != 2} {
    error "Expected firmware memory file and output name"
}

set firmware [file normalize [lindex $argv 0]]
set name [lindex $argv 1]

set checkpoint [file normalize \
    ./fpga_project/c-class/c-class.runs/core_impl_1/fpga_top_routed.dcp]

set outdir [file normalize ./firmware_builds/$name]

if {[file exists $outdir]} {error "Destination exists"}
file mkdir $outdir

if {![file exists $checkpoint]} {
    error "Original routed checkpoint missing"
}

if {![file exists $firmware]} {
    error "Firmware missing"
}

puts "===== READING FIRMWARE ====="

set f [open $firmware r]
set lines [split [string trim [read $f]] "\n"]
close $f

if {[llength $lines] != 2048} {
    error "Expected exactly 2048 memory words"
}

set words {}

foreach line $lines {
    set word [string trim $line]

    if {![regexp {^[0-9a-fA-F]{8}$} $word]} {
        error "Invalid firmware word: $word"
    }

    lappend words [string toupper $word]
}

puts "PASS: Firmware format verified"

open_checkpoint $checkpoint

puts "===== LOCATING BOOT BRAMS ====="

set cells [get_cells -hier -filter {
    REF_NAME == RAMB36E1 && NAME =~ *boot_dut_dmemMSB*
}]

if {[llength $cells] != 2} {
    error "Expected two boot BRAM cells"
}

set low ""
set high ""

proc read_init {cell prop} {
    set raw [get_property $prop $cell]

    if {![regexp -nocase {^256'h([0-9a-f]+)$} \
        $raw unused value]} {
        error "Unexpected INIT format: $raw"
    }

    return [string toupper $value]
}

puts "===== VERIFYING ORIGINAL FIRMWARE ====="

set original [file normalize ./build/hw/verilog/boot.mem]

set f [open $original r]
set oldwords [split [string trim [read $f]] "\n"]
close $f

if {[llength $oldwords] != 2048} {
    error "Invalid original boot memory"
}

for {set i 0} {$i < 128} {incr i} {

    set prop [format "INIT_%02X" $i]

    set oldlow ""
    set oldhigh ""

    for {set j 15} {$j >= 0} {incr j -1} {

        set index [expr {$i*16+$j}]

        set w [string toupper \
            [string trim [lindex $oldwords $index]]]

        append oldlow [string range $w 4 7]
        append oldhigh [string range $w 0 3]
    }

    if {$low eq "" && $oldlow ne $oldhigh} {
        foreach cell $cells {
            set val [read_init $cell $prop]
            if {$val eq $oldlow} {set low $cell}
            if {$val eq $oldhigh} {set high $cell}
        }
        if {$low eq "" || $high eq ""} {error "Wrong H14 checkpoint or BRAM layout"}
    }
    if {$low eq ""} {
       foreach cell $cells {if {[read_init $cell $prop] ne $oldlow} {error "Original INIT mismatch"}}
       continue
    }
    if {[read_init $low $prop] ne $oldlow ||
        [read_init $high $prop] ne $oldhigh} {
        error "Original BRAM mismatch at $prop"
    }
}

if {$low eq "" || $high eq ""} {error "Ambiguous BRAMs"}
puts "PASS: Original 2048 words verified"

puts "===== UPDATING BRAM CONTENTS ====="

for {set i 0} {$i < 128} {incr i} {

    set prop [format "INIT_%02X" $i]

    set lowdata ""
    set highdata ""

    for {set j 15} {$j >= 0} {incr j -1} {

        set index [expr {$i*16+$j}]
        set w [lindex $words $index]

        append lowdata [string range $w 4 7]
        append highdata [string range $w 0 3]
    }

    set_property $prop "256'h$lowdata" $low
    set_property $prop "256'h$highdata" $high

    if {[read_init $low $prop] ne $lowdata ||
        [read_init $high $prop] ne $highdata} {
        error "Firmware write verification failed at $prop"
    }
}

puts "PASS: All 256 initialization properties verified"

report_route_status \
    -file $outdir/route_status.rpt

report_timing_summary \
    -delay_type min_max \
    -file $outdir/timing.rpt

report_drc \
    -file $outdir/drc.rpt

write_checkpoint -force $outdir/$name.dcp

write_bitstream -force $outdir/$name.bit

puts "===== FIRMWARE UPDATE COMPLETE ====="
puts "BITSTREAM: $outdir/$name.bit"

close_design
exit
