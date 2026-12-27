from elftools.elf.elffile import ELFFile
from pathlib import Path
with open('boot.shakti','rb') as f:
 e=ELFFile(f)
 assert e.header.e_entry==4096 and e.elfclass==64 and e.little_endian and e.header.e_machine=='EM_RISCV'
 m=bytearray(8192)
 for s in e.iter_sections():
  if s['sh_flags']&2 and s.data_size:
   a=s['sh_addr']-4096
   assert 0<=a and a+s.data_size<=6144
   if s['sh_type']!='SHT_NOBITS':m[a:a+s.data_size]=s.data()
 assert e.get_section_by_name('.symtab').get_symbol_by_name('trap')[0]['st_value']%4==0
p=Path('boot.mem')
p.write_text(''.join('%08x\n'%int.from_bytes(m[i:i+4],'little') for i in range(0,len(m),4)))
assert b''.join(bytes.fromhex(x)[::-1] for x in p.read_text().splitlines())==m
