#!/usr/bin/env python3
"""Check each function in a src/cxx-style .cc against the ROM, byte for byte.

Usage: cxx_check.py FILE.cc [-v all | -v FUNC...]

Each function is linked at its real address, so a wrong callee, vtable or
constant fails too. Needs a finished build (it reads symbols from the .elf).
-v prints the differing instructions.
"""
import sys,os,re,subprocess,tempfile,difflib
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if __name__ == '__main__' and len(sys.argv) > 1: sys.argv[1] = os.path.abspath(sys.argv[1])
os.chdir(ROOT)
M='mipsel-unknown-linux-gnu-'
def sh(*a,**k): return subprocess.run(a,capture_output=True,text=True,stdin=subprocess.DEVNULL,**k)
def syms():
    d={}
    for l in sh(M+'nm','build/SLES_010.90.elf').stdout.splitlines():
        p=l.split()
        if len(p)==3 and re.fullmatch(r'\w+',p[2]): d[p[2]]=int(p[0],16)
    return d
def compile(cc,t):
    r=sh('cpp','-x','c++','-P','-I','src/cxx','-I','include',cc,'-o',t+'/a.ii')
    if r.returncode: return r.stderr
    r=sh('tools/gcc-2.7.2-psx/cc1plus','-quiet','-O3','-G8','-fno-builtin','-mno-abicalls','-mcpu=3000',t+'/a.ii','-o',t+'/a.s')
    if r.returncode: return r.stderr
    warn=[l for l in r.stderr.splitlines() if 'warning' in l]
    r=sh('python3','tools/maspsx/maspsx.py','--aspsx-version=2.86','-G8','--expand-div',t+'/a.s'); open(t+'/m.s','w').write(r.stdout)
    r=sh('python3','tools/cxx_functions.py',cc,t+'/m.s',t+'/o')
    return r.stderr+r.stdout if r.returncode else ''
def main(cc,verbose=(),quiet=False,only=()):
    S=syms(); sizes={m[1]:int(m[3],16) for m in re.finditer(r'^(\w+) = (0x\w+);.*size:0x(\w+)',open('symbol_addrs.txt').read(),re.M)}
    rom=open('bin/SLES_010.90','rb').read(); out={}
    with tempfile.TemporaryDirectory() as t:
        e=compile(cc,t)
        if e: print('ERR',e[:3000]); return out
        open(t+'/s.ld','w').write(''.join(f'{k} = {v:#x};\n' for k,v in S.items() if not k.startswith('_gp'))+'_gp = 0x800A5954;\n')
        def one(f):
            L=[]; P=L.append
            n=f[:-2]
            if n not in S: P(f'  ?? {n} no address'); return n,None,L
            a=S[n]; T=t+'/'+n
            r=sh(M+'as','-march=r3000','-mtune=r3000','-no-pad-sections','-G8','-O1','-o',T+'.o',t+'/o/'+f)
            open(T+'.ld','w').write(open(t+'/s.ld').read().replace(f'\n{n} = {a:#x};\n','\n')+f'SECTIONS {{ .text {a:#x} : SUBALIGN(4) {{ *(.text) }} /DISCARD/ : {{ *(*) }} }}\n')
            r2=sh(M+'ld','-nostdlib','-T',T+'.ld','-o',T+'.elf',T+'.o')
            if r.returncode or r2.returncode: P('  ERR '+n+' '+(r.stderr+r2.stderr)[-400:]); return n,None,L
            sh(M+'objcopy','-O','binary','-j','.text',T+'.elf',T+'.bin'); b=open(T+'.bin','rb').read()
            sz=sizes.get(n) or min(v for v in S.values() if v>a)-a; tg=rom[a-0x80010000+0x800:][:sz]
            while len(b)>sz and b[-4:]==b'\0'*4: b=b[:-4]
            open(T+'.t','wb').write(tg); open(T+'.b','wb').write(b)
            D=lambda p:[re.sub(r'\s+',' ',l.split(':',1)[1]).strip() for l in sh(M+'objdump','-Dz','-b','binary','-m','mips:3000','-EL','--no-show-raw-insn',f'--adjust-vma={a}',p).stdout.splitlines() if re.match(r'\s*8\w+:',l)]
            A,B=D(T+'.t'),D(T+'.b'); ok=b==tg
            moved=[l for l in sh(M+'nm',T+'.elf').stdout.splitlines() if (m:=re.search(r'\.L(8\w{7})$',l)) and int(l.split()[0][-8:],16)!=int(m[1],16)]
            if moved: ok=False; P(f'  switch cases out of place in {n}: {len(moved)}')
            sm=difflib.SequenceMatcher(None,[re.sub(r'0x8[0-9a-f]{7}$','@',x) for x in A],[re.sub(r'0x8[0-9a-f]{7}$','@',x) for x in B],autojunk=False)
            same=sum(m.size for m in sm.get_matching_blocks()); res=(ok,same,len(A),len(B))
            P(f"  {'MATCH ' if ok else '      '}{n}: {same}/{len(A)} (mine {len(B)})")
            if (n in verbose or 'all' in verbose) and not ok:
                for op,i,j,k,l in sm.get_opcodes():
                    if op!='equal':
                        P(f'    -- T{i}'); L.extend('      T '+x for x in A[i:j]); L.extend('      M '+x for x in B[k:l])
            return n,res,L
        from concurrent.futures import ThreadPoolExecutor
        fs=[f for f in sorted(os.listdir(t+'/o'),key=lambda f:S.get(f[:-2],0)) if not only or f[:-2] in only]
        with ThreadPoolExecutor(8) as ex:
            for n,res,L in ex.map(one,fs):
                if res: out[n]=res
                if not quiet: [print(x) for x in L]
    return out
if __name__=='__main__': main(sys.argv[1],sys.argv[3:] if '-v' in sys.argv else (),only=sys.argv[3:] if '-v' in sys.argv and 'all' not in sys.argv else ())
