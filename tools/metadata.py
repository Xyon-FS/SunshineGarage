import hashlib,struct,sys
from pathlib import Path
def screen_info(data,symbol=b'APP_SCREEN'):
    assert data.startswith(b'\x7fELF\x02\x01')
    offset, = struct.unpack_from('<Q',data,40)
    stride, count = struct.unpack_from('<HH',data,58)
    sections = [struct.unpack_from('<IIQQQQIIQQ',data,offset+i*stride) for i in range(count)]
    found = []
    for section in sections:
        if section[1] != 2:  # SHT_SYMTAB
            continue
        strings = sections[section[6]][4]
        for i in range(section[4],section[4]+section[5],section[9]):
            name,index,addr,size = struct.unpack_from('<IxxHQQ',data,i)
            if data.startswith(symbol+b'\0',strings+name):
                owner = sections[index]
                start = owner[4] + addr - owner[3]
                assert 0 < size <= len(data)-start and data.startswith(b'RBF0',start)
                found.append((start,size))
    result, = found
    return result

data=Path(sys.argv[1]).read_bytes()
off,size=screen_info(data)
_,needs=screen_info(data,b'APP_NEEDS_SCREEN')
h=2166136261
for b in data[off:off+size]:
    h=((h^b)*16777619)&0xffffffff
target=Path(sys.argv[2])
defs={"SIZE353":str(len(data))+"L","SHA353":'"'+hashlib.sha256(data).hexdigest()+'"',"SCREEN353":str(h)+"u","SCREEN_BYTES353":str(size)+"u","NEEDS_BYTES353":str(needs)+"u"}
target.write_text("".join(f"#define {k} {v}\n" for k,v in defs.items())+target.read_text())
