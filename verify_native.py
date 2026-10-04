"""Inspect production imports/exports and reject isolated unsupported hosts."""
from pathlib import Path
import struct,json,ctypes,shutil,subprocess
root=Path(__file__).resolve().parent
dll=root/'package/fd_exit_fix/Scripts/fd_exit_fix.dll'
b=dll.read_bytes();pe=struct.unpack_from('<I',b,0x3c)[0];opt=pe+24
assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==0x8664
assert struct.unpack_from('<H',b,opt)[0]==0x20b
n=struct.unpack_from('<H',b,pe+6)[0];osize=struct.unpack_from('<H',b,pe+20)[0]
sections=[struct.unpack_from('<IIII',b,opt+osize+i*40+8) for i in range(n)]
def offset(rva):
    for vs,va,rs,rp in sections:
        if va<=rva<va+max(vs,rs):return rp+rva-va
    raise ValueError(hex(rva))
def u32(p):return struct.unpack_from('<I',b,p)[0]
def string(rva):
    p=offset(rva);return b[p:b.index(b'\0',p)].decode('ascii')
p=offset(u32(opt+112));count=u32(p+24);names=offset(u32(p+32))
exports={string(u32(names+i*4)) for i in range(count)}
assert exports=={'fd_exitfix_enable'}
p=offset(u32(opt+120));imports={}
while u32(p) or u32(p+12):
    name=string(u32(p+12));thunks=offset(u32(p) or u32(p+16));items=[]
    while (value:=struct.unpack_from('<Q',b,thunks)[0]):
        items.append('#'+str(value&65535) if value>>63 else string(value+2));thunks+=8
    imports[name]=items;p+=20
assert not any(k.lower()=='ue4ss.dll' for k in imports)
assert not set(sum(imports.values(),[]))&{'OpenProcess','WriteProcessMemory','CreateRemoteThread'}
reject=root/'_build/production-reject';reject.mkdir(exist_ok=True)
copy=reject/'fd_exit_fix.dll';shutil.copy2(dll,copy)
native=ctypes.CDLL(str(copy));native.fd_exitfix_enable.argtypes=[ctypes.c_void_p];native.fd_exitfix_enable.restype=ctypes.c_int
assert native.fd_exitfix_enable(None)==0
status=(reject/'exit-fix-status.txt').read_text()
assert status.split()[3:]==['0','unsupported_host']
fake=root/'_build/Paralogue-Win64-Shipping.exe'
subprocess.run([str(fake),str(copy)],check=True)
status=(reject/'exit-fix-status.txt').read_text()
assert status.split()[3:]==['0','unsupported_game_hash']
report={'passed':True,'exports':sorted(exports),'import_libraries':sorted(imports),
        'wrong_host_rejected':True,'wrong_game_hash_rejected':True,
        'actual_game_launched':False,'runtime_verified':False}
(root/'native-import-verification.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report))
