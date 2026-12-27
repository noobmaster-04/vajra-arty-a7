monitor halt
monitor mdw 0x1198 6
python
import gdb
def check(a,w):
    x=int.from_bytes(bytes(gdb.selected_inferior().read_memory(a,4)),'little')
    print('%08x got %08x expected %08x'%(a,x,w))
    if x!=w: raise gdb.GdbError("Mismatch. Keep halted.")
def write(t,a,v):
    gdb.execute('monitor mw%s 0x%x 0x%x'%(t,a,v))
check(0x119c,0xc503ff95)
check(0x11a0,0x891130c4)
for a in range(0x2610,0x261c,4): check(a,0)
try:
    for a,w in [(0x2610,0xc503ff95),(0x2614,0x891130c4)]:
        write('w',a,w)
        write('h',a+2,w>>16)
        check(a,w)
        write('h',a+2,0xbeef)
        check(a,0xbeef0000|(w&65535))
    for i,v in enumerate([0xaa,0xbb,0xcc,0xdd]): write('b',0x2618+i,v)
    check(0x2618,0xddccbbaa)
finally:
    for a in range(0x2610,0x261c,4): write('w',a,0)
print('PASS H13 scratch writes. Hart remains halted.')
end
