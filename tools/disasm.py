"""Annotated listing of a segment: objdump with import names and string/data references resolved."""
import os
import re,subprocess,sys,tempfile
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import nedump
KIT=Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/mbbs-62-td/toolchain'
def implib(p):
    """Ordinal -> name from an import library's IMPDEF records."""
    d=Path(p).read_bytes(); r={}
    for m in re.finditer(rb'\x88..\x00\xa0\x01\x01',d,re.S):
        o=m.end(); n=d[o]; name=d[o+1:o+1+n].decode(); o+=1+n; k=d[o]; o+=1+k
        r[d[o]|d[o+1]<<8]=name
    return r
def listing(path,seg=1):
    import io,contextlib
    with contextlib.redirect_stdout(io.StringIO()): d,segs,mods,imp=nedump.ne(path)
    libs={'MAJORBBS':implib(KIT/'kit/DLIB/GALIMP.LIB'),'GALGSBL':implib(KIT/'kit/DLIB/GSBLIMP.LIB')}
    o,l,f,mn,rel=segs[seg-1]
    data=bytearray(d[o:o+l]); at={}
    for r in rel:
        n=nedump.relname(r,mods,d,imp); m=re.match(r'(\w+)\.(\d+)$',n)
        if m and m[1] in libs: n=libs[m[1]].get(int(m[2]),n)
        off=r[2]
        if r[1]&4: at[off]=(r[0],n); continue
        while off!=0xffff:
            nx=data[off]|data[off+1]<<8; at[off]=(r[0],n); data[off:off+2]=b'\0\0'
            if r[0]==3: data[off+2:off+4]=b'\0\0'
            off=nx
    with tempfile.NamedTemporaryFile(suffix='.bin') as t:
        t.write(data); t.flush()
        out=subprocess.run(['objdump','-D','-b','binary','-m','i8086','-M','intel','--insn-width=12',t.name],capture_output=True,text=True).stdout
    for line in out.splitlines():
        m=re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+)\t(.*)',line)
        if not m: continue
        a=int(m[1],16); n=len(m[2].split())
        refs=['%s%s'%({2:'seg ',3:'',5:'off '}.get(at[x][0],'?'),at[x][1]) for x in range(a,a+n) if x in at]
        yield a,bytes(data[a:a+n]),m[3].strip(),refs
if __name__=='__main__':
    lo,hi=(int(x,16) for x in sys.argv[2:4]) if len(sys.argv)>3 else (0,1<<16)
    seg=int(sys.argv[4]) if len(sys.argv)>4 else 1
    for a,b,t,r in listing(sys.argv[1],seg):
        if lo<=a<hi: print('%04x  %-40s %s'%(a,t,' | '.join(r)))
