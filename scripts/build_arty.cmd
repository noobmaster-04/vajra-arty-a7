@echo off
setlocal
set "profile=system_console"
if /i "%~1"=="i2c_loopback" set "profile=i2c_loopback"
if /i "%~1"=="spi_loopback" set "profile=spi_loopback"
if not "%~1"=="" if /i not "%~1"=="%profile%" exit /b 2
cd /d "%~dp0..\out\%profile%" || exit /b 1
if exist fpga_project exit /b 1
set "viv=vivado.bat"
if defined VIVADO_BAT set "viv=%VIVADO_BAT%"
call "%viv%" -mode batch -nojournal -log ip.log -source tcl/create_ip_project.tcl -tclargs xc7a100tcsg324-1 64 RV64IMACSU 1 || exit /b 1
call "%viv%" -mode batch -nojournal -log project.log -source tcl/create_project.tcl -tclargs fpga_top xc7a100tcsg324-1 RV64IMACSU JTAG_BSCAN2E build/hw/verilog || exit /b 1
call "%viv%" -mode batch -nojournal -log implementation.log -source implement.tcl || exit /b 1
findstr /C:"All user specified timing constraints are met" reports_final\timing_routed.rpt || exit /b 1
dir fpga_project\c-class\c-class.runs\core_impl_1\fpga_top.bit || exit /b 1
if /i not "%profile%"=="i2c_loopback" exit /b 0
call "%viv%" -mode batch -nojournal -log update.log -source update_firmware.tcl -tclargs i2c_loopback.mem i2c_loopback || exit /b 1
findstr /C:"All user specified timing constraints are met" firmware_builds\i2c_loopback\timing.rpt || exit /b 1
dir firmware_builds\i2c_loopback\i2c_loopback.bit || exit /b 1
