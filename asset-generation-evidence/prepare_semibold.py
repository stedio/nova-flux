#!/usr/bin/env python3
"""Regenerate the 13 missing glyphs using the frozen OFL font only.
All old master glyph records (except regenerated offsets) and the tail must be identical.
Requires Pillow with FreeType variable font support; host-side only.
"""
import hashlib,json,re,struct,sys,unicodedata
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,features
P=Path(__file__).resolve().parent
assert __debug__
SHA=lambda b:hashlib.sha256(b).hexdigest()
OLD='61eb04d7bc31c1e6a1538073a4d9f44d5e6e83945a3081bedeb15823573d339c'
FONT_SHA='a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da'
fpaths=list((P/'historical-reference').rglob('NotoSansSC*.ttf'))
assert len(fpaths)==1 and SHA(fpaths[0].read_bytes())==FONT_SHA
assert features.check('freetype2')
font=ImageFont.truetype(str(fpaths[0]),98) # 4 x 24.5 px, box filter to pixel coverage
axes=font.get_variation_axes()
assert len(axes)==1 and axes[0]['name'].lower()==b'weight' and axes[0]['minimum']<=600<=axes[0]['maximum'],axes
font.set_variation_by_axes([600])
assert font.getname()[0]=='Noto Sans SC',font.getname()
chars=sorted(set('优偿合固多帧手抖最背补防限'))
assert len(chars)==13
def render(c):
    W=H=96; left=32; baseline=60; asc=29
    im=Image.new('L',(W*4,H*4))
    ImageDraw.Draw(im).text((left*4,baseline*4),c,font=font,fill=255,anchor='ls')
    im=im.resize((W,H),Image.Resampling.BOX)
    bbox=im.point(lambda v:255 if v>=9 else 0).getbbox()
    assert bbox is not None
    x0,y0,x1,y1=bbox
    w,h=x1-x0,y1-y0
    bx,by=x0-left,y0-(baseline-asc)
    adv=25 # approved full-width master cell, preserve existing menu layout
    assert 8<=w<=26 and 8<=h<=29 and -2<=bx<=5 and 0<=by and by+h<=38
    pixels=[(v*15+127)//255 for v in im.crop(bbox).tobytes()]
    return dict(char=c,cp=ord(c),w=w,h=h,bx=bx,by=by,adv=adv,pixels=pixels,ink=sum(pixels))
glyphs=[render(c) for c in chars]
assert len({tuple(g['pixels']) for g in glyphs})==13
old=(P/'NOVAUI.BASE.BIN').read_bytes()
assert SHA(old)==OLD and len(old)==92138
U32=lambda b,o:struct.unpack_from('<I',b,o)[0]
base,end=U32(old,12),U32(old,24)
assert base==108 and U32(old,16)==U32(old,20)==base
def scan(b,base,end):
    n=struct.unpack_from('<H',b,base+4)[0]
    start=base+8+12*n;records={};prev=0;last=-1
    for i in range(n):
        hd=b[base+8+i*12:base+20+i*12]
        off,cp,bx,by,w,h,adv,fl=struct.unpack('<IHbbBBBB',hd)
        size=struct.unpack_from('<H',b,start+off)[0]+2 if fl==3 else ((w+1)//2)*h
        assert off==prev and cp>last and start+off+size<=end and w<=26 and h<=29 and fl in (1,3)
        records[cp]=(hd[4:],b[start+off:start+off+size])
        prev+=size;last=cp
    assert 0<=end-start-prev<=3 and not any(b[start+prev:end])
    return records
old_rec=scan(old,base,end)
assert len(old_rec)==443 and not set(old_rec)&{g['cp'] for g in glyphs}
def raw(pixels,w,h):
    return bytes((pixels[y*w+x]<<4)|(pixels[y*w+x+1] if x+1<w else 0) for y in range(h) for x in range(0,w,2))
def encode(g):
    px=g['pixels'];r=raw(px,g['w'],g['h']);n=[];i=0
    while i<len(px):
        v=px[i];i+=1;k=1
        if v in (0,15):
            while k<16 and i<len(px) and px[i]==v:i+=1;k+=1
            n.extend((v,k-1))
        else:n.append(v)
    e=bytes(n[i]|((n[i+1] if i+1<len(n) else 0)<<4) for i in range(0,len(n),2))
    if len(e)+2>=len(r):return 1,r
    return 3,struct.pack('<H',len(e))+e
def decode(md,dat):
    cp,bx,by,w,h,adv,fl=struct.unpack('<HbbBBBB',md)
    if fl==1:
        return [v for y in range(h) for x in range(w) for v in [((dat[y*((w+1)//2)+x//2]>>(4 if x%2==0 else 0))&15)]]
    assert fl==3 and len(dat)==2+struct.unpack_from('<H',dat)[0]
    n=[v for b in dat[2:] for v in (b&15,b>>4)]
    i=0;px=[]
    while len(px)<w*h:
        v=n[i];i+=1;k=1
        if v in (0,15):k=n[i]+1;i+=1
        px.extend([v]*k)
    assert len(px)==w*h
    return px
records=dict(old_rec)
for g in glyphs:
    fl,dat=encode(g)
    md=struct.pack('<HbbBBBB',g['cp'],g['bx'],g['by'],g['w'],g['h'],g['adv'],fl)
    assert decode(md,dat)==g['pixels']
    records[g['cp']]=(md,dat)
assert len(records)==456
fh=bytearray(old[base:base+8]);struct.pack_into('<H',fh,4,len(records))
table=bytearray();data=bytearray()
for cp,(md,dat) in sorted(records.items()):
    table.extend(struct.pack('<I',len(data))+md);data.extend(dat)
atlas=fh+table+data
atlas+=bytes((-(base+len(atlas)))%4)
delta=base+len(atlas)-end
head=bytearray(old[:base])
struct.pack_into('<I',head,8,len(old)+delta)
for pos in (24,28,32,36,*range(44,96,4),100):
    v=U32(head,pos);assert end<=v<len(old)
    struct.pack_into('<I',head,pos,v+delta)
out=bytes(head+atlas+old[end:])
assert len(out)<=114688 and len(out)==len(old)+delta
assert scan(out,base,end+delta)==records and out[end+delta:]==old[end:]
# Compare nearby old glyphs to the same face's new raster; changes in rasterizer
# can shift antialias coverage, so preserve old records rather than re-rasterizing them.
samples=[]
for ch in '动数快画质相机速成先关闭':
    if ord(ch) not in old_rec:continue
    md,dat=old_rec[ord(ch)];cp,bx,by,w,h,adv,fl=struct.unpack('<HbbBBBB',md)
    g=render(ch);ink=sum(decode(md,dat))
    samples.append(dict(char=ch,old_ink=ink,new_ink=g['ink'],ratio=round(g['ink']/max(1,ink),3),old_metrics=[bx,by,w,h,adv],new_metrics=[g[k] for k in ('bx','by','w','h','adv')]))
assert len(samples)>=8
# Avoid falsely claiming pixel-perfect CoreText equivalence.
fnv=2166136261
for b in out:fnv=((fnv^b)*16777619)&0xffffffff
report=dict(base_sha256=OLD,asset_sha256=SHA(out),original_bytes=len(old),bytes=len(out),capacity=114688,remaining=114688-len(out),fnv32=f'0x{fnv:08x}',master_glyphs=456,new_glyphs=13,original_glyphs_unchanged=443,tail_bytes_unchanged=len(old)-end,delta=delta,font_sha256=FONT_SHA,font_family='Noto Sans SC',weight=600,px=24.5,rasterizer='Pillow FreeType 4x BOX; original CoreText raster preserved',freetype=features.version('freetype2'),samples=samples)
# Pin every source file relative to the already verified prior review.
prior=json.loads((P/'ui-source-prior-sha256.json').read_text())
actual={str(f.relative_to(P/'source')) for sub in ('src','sdk','tools') for f in (P/'source'/sub).rglob('*') if f.is_file()}|{'build.sh'}
assert actual==set(prior)
header=P/'source/src/gx9_ui.h'
src=header.read_text()
# Normalize only these two values when checking exact prior header; no arbitrary source changes allowed.
def substitute(s,macro,value):
    q,n=re.subn(r'(?m)^#define '+macro+r'\s+\S+', '#define '+macro+' '+value,s)
    assert n==1,macro
    return q
normalized=substitute(substitute(src,'NOVAUI_LITE_FILE_SZ','94738u'),'NOVAUI_LITE_FNV32','0x0ac9435bu')
# Prior source preserves LF, no BOM. Header SHA must match.
assert SHA(normalized.encode())==prior['src/gx9_ui.h']
for file,h in prior.items():
    if file!='src/gx9_ui.h':assert SHA((P/'source'/file).read_bytes())==h,file
src=substitute(substitute(normalized,'NOVAUI_LITE_FILE_SZ',f'{len(out)}u'),'NOVAUI_LITE_FNV32',f'0x{fnv:08x}u')
current=dict(prior);current['src/gx9_ui.h']=SHA(src.encode())
# Text width/coverage audit using actual atlas metrics and the previous machine-checked limits.
m={chr(cp):md[6] for cp,(md,dat) in records.items()}
ui=(P/'source/src/gx9_ui.c').read_text()
a=ui.index('static CAP_BRANCHES void render_page_ext(');z=ui.index('static void render_page_tools(',a)
cap=ui[a:z]
strings=lambda t: re.findall(r'"([^"\n]*)"',t)
missing=sorted(set(''.join(strings(cap)))-set(m));assert not missing,missing
def arr(k):return strings(re.search(r'const char \*const '+k+r'(?:\[[^\]]*\])*\s*=\{([\s\S]*?)\};',cap)[1])
def width(s,scaled=False):return sum((m[c]*21+12)//25 if scaled else m[c] for c in s)
labels=[]
for lang in ('cn','en'):
    for k,s in enumerate(arr(lang)):
        w=width(s,k==6 and lang=='en');lim=234 if k in (9,11) else 250
        assert w<=lim,(lang,k,s,w,lim)
        labels.append(dict(lang=lang,k=k,text=s,w=w,limit=lim))
def wrap(s):
    p=0;lines=[]
    while p<len(s) and len(lines)<3:
        while p<len(s) and s[p]==' ':p+=1
        text='';last=-1;bt=''
        while p<len(s):
            c=s[p]
            if width(text+c,True)>278:
                if last>=0:p=last;text=bt
                break
            if c==' ' and text:last=p+1;bt=text
            text+=c;p+=1
        lines.append(text)
    return dict(text=s,lines=lines,complete=p==len(s))
helps=[wrap(s) for k in ('desc_cn','desc_en','mode_help_cn','mode_help_en') for s in arr(k) if s]
helps += [wrap(s) for s in ('优先画质，自动选择帧数。','Adaptive frame count. Prioritize sharpness.')]
clipped=[h for h in helps if not h['complete']];assert not clipped,clipped
# Write only after every provenance, binary and layout gate has passed.
header.write_bytes(src.encode())
(P/'NOVAUI.BIN').write_bytes(out)
for name,value in [('supplemental-glyphs.json',glyphs),('atlas-report.json',report),('ui-source-sha256.json',current),('ui-text-report.json',dict(baseGlyphs=443,extraGlyphs=13,totalGlyphs=456,missing=missing,labels=labels,clippedDescriptions=clipped,helps=helps))]:
    (P/name).write_text(json.dumps(value,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
# Standalone glyph contact sheet including original comparison cells, not a proof of physical LCD.
im=Image.new('L',(len(glyphs)*38,76),0)
for i,g in enumerate(glyphs):
    q=Image.frombytes('L',(g['w'],g['h']),bytes(v*17 for v in g['pixels']))
    im.paste(q,(i*38+5+g['bx'],g['by']))
for i,s in enumerate(samples[:len(glyphs)]):
    md,dat=old_rec[ord(s['char'])];cp,bx,by,w,h,adv,fl=struct.unpack('<HbbBBBB',md)
    q=Image.frombytes('L',(w,h),bytes(v*17 for v in decode(md,dat)))
    im.paste(q,(i*38+5+bx,38+by))
im.resize((im.width*3,im.height*3),Image.Resampling.NEAREST).save(P/'glyph-preview.png')
print(json.dumps(report,ensure_ascii=False,indent=2))
print('PASS exact original font SHA, SemiBold 600, 13 new glyphs; 443 old glyphs and resource tail byte-identical; text audit passed')