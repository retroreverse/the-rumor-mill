"""Print the NE header, segments, relocations, names and entries of a DLL."""
import struct,sys
def ne(p):
    d=open(p,'rb').read(); n=struct.unpack_from('<I',d,0x3c)[0]
    u=lambda o:struct.unpack_from('<H',d,n+o)[0]
    print('size',len(d),'ne@%x'%n,'linker %d.%d'%(d[n+2],d[n+3]))
    print('header',{k:hex(u(o)) for k,o in dict(ent=4,entlen=6,flags=0xc,dgroup=0xe,heap=0x10,stack=0x12,ip=0x14,cs=0x16,sp=0x18,ss=0x1a,nseg=0x1c,nmod=0x1e,nrlen=0x20,seg=0x22,rsrc=0x24,res=0x26,mod=0x28,imp=0x2a,align=0x32,os=0x36).items()})
    al=u(0x32) or 9; imp=n+u(0x2a); mods=[]
    for i in range(u(0x1e)):
        o=imp+struct.unpack_from('<H',d,n+u(0x28)+2*i)[0]; mods.append(d[o+1:o+1+d[o]].decode())
    print('modules',mods); segs=[]
    for i in range(u(0x1c)):
        s,l,f,m=struct.unpack_from('<4H',d,n+u(0x22)+8*i); o=s<<al; rel=[]
        if f&0x100:
            c=struct.unpack_from('<H',d,o+l)[0]
            for k in range(c):
                rel.append(struct.unpack_from('<BBHHH',d,o+l+2+8*k))
        segs.append((o,l,f,m,rel)); print('seg',i+1,'off %x len %x flags %x min %x relocs %d'%(o,l,f,m,len(rel)))
    def names(o):
        r=[]
        while d[o]:
            r.append((d[o+1:o+1+d[o]].decode('latin1'),struct.unpack_from('<H',d,o+1+d[o])[0])); o+=3+d[o]
        return r
    print('resident',names(n+u(0x26))); print('nonres',names(struct.unpack_from('<I',d,n+0x2c)[0]))
    o=n+u(4); k=1
    while d[o]:
        c,t=d[o],d[o+1]; o+=2
        for _ in range(c):
            if t==0: pass
            elif t==0xff: print('entry',k,'mov seg %d:%04x fl %x'%(d[o+3],struct.unpack_from('<H',d,o+4)[0],d[o])); o+=6
            else: print('entry',k,'seg %d:%04x fl %x'%(t,struct.unpack_from('<H',d,o+1)[0],d[o])); o+=3
            k+=1
    return d,segs,mods,imp
def relname(r,mods,d,imp):
    st,fl,off,a,b=r
    k=fl&3
    if k==0: return 'INT %x:%04x'%(a&255,b)
    if k==1: return '%s.%d'%(mods[a-1],b)
    if k==2: o=imp+b; return '%s.%s'%(mods[a-1],d[o+1:o+1+d[o]].decode())
    return 'OSFIX %d,%d'%(a,b)
if __name__=='__main__':
    d,segs,mods,imp=ne(sys.argv[1])
    if len(sys.argv)>2:
        for i,s in enumerate(segs):
            for r in s[4]: print(i+1,'%04x'%r[2],'t%d f%d'%r[:2],relname(r,mods,d,imp))
