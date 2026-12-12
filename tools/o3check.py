#!/usr/bin/env python3
"""Is an object the same bytes at -O3 with its inline keywords deleted?

    nix-shell shell.nix --run 'python3 tools/o3check.py game/landload game/maths ...'

Run from the repository root, after a `make verify` (the tree's own objects
are the third thing compared).  A name is a source path under src/ without
`.c` (game/maths for src/game/maths.c).  For each name it takes the Makefile's
commands for build/src/<name>.c.o from `make -n`, runs them into a temporary
directory twice -- on src/<name>.c as it is, and on the same text with every
`inline` / `__inline` at the head of a definition deleted and cc1's -O flag
replaced by -O3 -- and compares .text, .rodata, .data, .bss, the relocations
and the symbols of the two objects.  Nothing in the tree is written.
"""
import subprocess,re,sys,os,tempfile
W=os.getcwd()
OUT=tempfile.mkdtemp(prefix='o3check.')
PY=os.environ.get('PYTHON',sys.executable)
files=sys.argv[1:]
def sh(cmd,cwd=W):
    r=subprocess.run(cmd,shell=True,cwd=cwd,capture_output=True,text=True)
    return r
def build(name,src_text,o3):
    d=os.path.join(OUT,name+('_o3' if o3 else '_ref')); os.makedirs(d,exist_ok=True)
    srcdir=os.path.join(d,'src'); os.makedirs(srcdir,exist_ok=True); os.makedirs(os.path.join(d,os.path.dirname(name)),exist_ok=True)
    cfile=os.path.join(srcdir,name+'.c'); os.makedirs(os.path.dirname(cfile),exist_ok=True); open(cfile,'w').write(src_text)
    r=sh(f"make PYTHON={PY} -n -W src/{name}.c build/src/{name}.c.o")
    cmds=[l for l in r.stdout.split('\n') if l.strip() and not l.strip().startswith('#') and not l.startswith('mkdir')]
    for c in cmds:
        c=c.replace(f'build/src/{name}',f'{d}/{name}').replace(f'src/{name}.c',cfile).replace('-Isrc/',f'-I{W}/src/')
        if o3 and 'cc1-sn0001' in c:
            c=re.sub(r'-O\d','-O3',c)
        rr=sh(c)
        if rr.returncode!=0:
            print('   FAILED:',c[:150]); print(rr.stderr[-600:]); return None
    return f'{d}/{name}.c.o'
def secs(o):
    out={}
    for sec in ('.text','.rodata','.data','.bss'):
        b=f'{o}.{sec[1:]}.bin'
        sh(f'mips-unknown-linux-gnu-objcopy -O binary --only-section={sec} {o} {b}')
        out[sec]=open(b,'rb').read() if os.path.exists(b) else b''
    out['relocs']=sh(f'mips-unknown-linux-gnu-objdump -r {o}').stdout.split('\n',2)[-1]
    out['syms']='\n'.join(sorted(l.split(None,1)[1] if ' ' in l else l for l in sh(f'mips-unknown-linux-gnu-nm {o}').stdout.split('\n') if l.strip()))
    return out
for name in files:
    src=open(f'{W}/src/{name}.c').read()
    kw=re.findall(r'^(?:static\s+)?(?:__inline|inline)\s+[^;{]*\{',src,re.M)
    var=re.sub(r'^(static\s+)?(?:__inline|inline)\s+',lambda m:(m.group(1) or ''),src,flags=re.M)
    nk=len(kw)
    ref=build(name,src,False); o3=build(name,var,True)
    if not ref or not o3: print(name,'BUILD FAILED'); continue
    a=secs(ref); b=secs(o3)
    tree=secs(f'{W}/build/src/{name}.c.o')
    same_tree=all(a[k]==tree[k] for k in ('.text','.rodata','.data'))
    diffs=[k for k in a if a[k]!=b[k]]
    print(f'{name}: {nk} inline keyword(s) deleted; ref==tree build: {same_tree}; -O3 vs -O2: '+('IDENTICAL' if not diffs else 'DIFFERS in '+','.join(diffs)), '(text %d bytes)'%len(a['.text']))
    if '.text' in diffs:
        n=sum(1 for i in range(0,min(len(a['.text']),len(b['.text'])),4) if a['.text'][i:i+4]!=b['.text'][i:i+4])
        print(f'    text words differing: {n}, sizes {len(a[".text"])} vs {len(b[".text"])}')
