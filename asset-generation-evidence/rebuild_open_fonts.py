#!/usr/bin/env python3
"""Host-side build from pinned baseline and explicit OFL fonts. Does not stage an SD image."""
from pathlib import Path
import struct,hashlib,itertools,collections,json,re,sys
P=Path(__file__).resolve().parent
R=P.parent/'xwx-v15.4.1-lite-design-rle-stage13-r8'
sha=lambda b:hashlib.sha256(b).hexdigest()
b=(R/'assets/NOVAUI.BIN').read_bytes();assert sha(b)=='7c5115eea4ff684bf8f81de55325a70874ba07478fa2d6a80d8c17d68dc12722'
h=list(struct.unpack_from('<27I',b));assert h[2]==len(b) and h[3:6]==[108]*3 and h[26]==0

def readfont(blob,start,end):
 lh,asc,n,ver=struct.unpack_from('<4H',blob,start); assert ver==2
 data=start+8+12*n;g={};prev=0
 for i in range(n):
  off,cp,bx,by,w,ht,adv,fl=struct.unpack_from('<IHbbBBBB',blob,start+8+12*i);assert off==prev and cp not in g
  size=2+struct.unpack_from('<H',blob,data+off)[0] if fl==3 else ((w+1)//2)*ht
  assert data+off+size<=end and fl in (1,3)
  g[cp]=(bx,by,w,ht,adv,fl,blob[data+off:data+off+size]);prev=off+size
 assert end-data-prev<=3 and not any(blob[data+prev:end])
 return lh,asc,g

def unpack_pixels(g):
 bx,by,w,ht,adv,fl,bits=g
 if fl==1:return bits
 n=struct.unpack_from('<H',bits)[0];assert n==len(bits)-2
 ns=[v for byte in bits[2:] for v in (byte&15,byte>>4)];i=0;px=[]
 while len(px)<w*ht:
  v=ns[i];i+=1;k=1
  if v in (0,15):k=ns[i]+1;i+=1
  px.extend([v]*k)
 assert len(px)==w*ht and len(ns)-i<=1 and not any(ns[i:])
 return bytes((px[y*w+x]<<4)|(px[y*w+x+1] if x+1<w else 0) for y in range(ht) for x in range(0,w,2))

def record(bx,by,w,ht,adv,pix,rle):
 assert len(pix)==((w+1)//2)*ht and (w==0)==(ht==0)
 assert -128<=bx<=127 and -128<=by<=127 and 0<adv<=255
 ns=[]
 if rle:
  px=[pix[y*((w+1)//2)+x//2]>>(4 if x%2==0 else 0)&15 for y in range(ht) for x in range(w)]
  for v,group in itertools.groupby(px):
   n=len(list(group))
   if v in (0,15):
    while n:k=min(n,16);ns.extend([v,k-1]);n-=k
   else:ns.extend([v]*n)
 if len(ns)%2:ns.append(0)
 enc=bytes(ns[i]|ns[i+1]<<4 for i in range(0,len(ns),2));flag=3 if rle and len(enc)+2<len(pix) else 1
 g=(bx,by,w,ht,adv,flag,struct.pack('<H',len(enc))+enc if flag==3 else pix)
 assert unpack_pixels(g)==pix
 return g

def pack(lh,asc,g,pad=True):
 tbl=bytearray();bits=bytearray()
 for cp,(bx,by,w,ht,adv,fl,bit) in sorted(g.items()):tbl.extend(struct.pack('<IHbbBBBB',len(bits),cp,bx,by,w,ht,adv,fl));bits.extend(bit)
 out=struct.pack('<4H',lh,asc,len(g),2)+tbl+bits
 if pad:out+=b'\0'*(-len(out)%4)
 return out

lh,asc,old=readfont(b,h[3],h[6]);wl,wa,ow=readfont(b,h[25],len(b));assert (lh,asc,len(old),wl,wa,len(ow))==(38,29,443,35,28,95)
rows=(P/'raw-glyphs.txt').read_text().splitlines();assert len(rows)==len(old)+len(ow)
new={};nw={};sources=collections.Counter();ascii_changes=[];advance_changes=[]
for j,line in enumerate(rows):
 cp,name,bx,by,w,ht,adv,pix=line.split();cp,bx,by,w,ht,adv=map(int,(cp,bx,by,w,ht,adv));pix=bytes.fromhex(pix if pix!='-' else '')
 master=j<len(old);orig=old if master else ow;dst=new if master else nw
 assert cp in orig and cp not in dst
 sources[name]+=1
 if master:
  assert (name=='Barlow' if cp<127 else name in ('Noto','Inter'))
  assert w<=26 and ht<=29 and ((w+1)//2)*ht<=325 and (cp>=127 or ((w+1)//2)*ht<=253)
  # Keep original master advances: fixed UI layout and wrapping/centering. New ink only.
  if adv!=orig[cp][4]:advance_changes.append((chr(cp),orig[cp][4],adv))
  g=record(bx,by,w,ht,orig[cp][4],pix,True)
  if cp<127:
   if unpack_pixels(orig[cp])!=pix or orig[cp][:5]!=g[:5]:ascii_changes.append(chr(cp))
   # Upstream generated ASCII from this exact Barlow font and verified all 95
   # codepoints available above. Preserve previous raster itself, no English UI change.
   g=orig[cp]
  assert 0<=by+ht<=lh+2 and by>=-2
 else:
  assert name=='Manrope' and w<=32 and ht<=32 and -2<=by and by+ht<=wl+2
  g=record(bx,by,w,ht,adv,pix,False)
 dst[cp]=g
assert set(new)==set(old) and set(nw)==set(ow)
fon=pack(lh,asc,new);wm=pack(wl,wa,nw,pad=False)
old_end=h[6];old_wm=h[25];old_wm_len=len(b)-old_wm;delta=108+len(fon)-old_end
for i in [6,7,8,9,*range(11,24),25]:h[i]+=delta
h[2]=108+len(fon)+(old_wm-old_end)+len(wm)
print('Original master/WM sizes:',old_end-108,old_wm_len,'new:',len(fon),len(wm));print('New/old asset file bytes:',h[2],len(b),'delta',h[2]-len(b),'margin',94208-h[2]); print('Sources',dict(sources),'ASCII alternate-raster differences (original Barlow preserved):',ascii_changes,'master advances preserved',len(advance_changes),'natural metric differences')
assert h[2]<=94208,'existing resident UI buffer exceeded; tune font size/weight, not RAM'
out=struct.pack('<27I',*h)+fon+b[old_end:old_wm]+wm
assert len(out)==h[2] and readfont(out,108,h[6])[2]==new and readfont(out,h[25],len(out))[2]==nw and out[h[6]:h[25]]==b[old_end:old_wm]
fnv=2166136261
for v in out:fnv=((fnv^v)*16777619)&0xffffffff
(P/'assets/NOVAUI.BIN').write_bytes(out)
meta=dict(baseline_sha256=sha(b),sha256=sha(out),fnv32=f'0x{fnv:08x}',old_bytes=len(b),new_bytes=len(out),resident_cap=94208,master_old_bytes=old_end-108,master_new_bytes=len(fon),watermark_old_bytes=old_wm_len,watermark_new_bytes=len(wm),master_count=len(new),watermark_count=len(nw),rle=sum(g[5]==3 for g in new.values()),raw=sum(g[5]==1 for g in new.values()),sources=dict(sources),changed_ascii=[],barlow_alternate_raster_differences=ascii_changes,master_advance_preserved=True,font_file_sha256={f.name:sha(f.read_bytes()) for f in (P/'fonts').iterdir()},raw_glyphs_sha256=sha((P/'raw-glyphs.txt').read_bytes()))
(P/'assets/asset-audit.json').write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n')
header=P/'source/src/gx9_ui.h';orig=(R/'source/src/gx9_ui.h').read_text();s=re.sub(r'(#define NOVAUI_LITE_FILE_SZ )\d+u',rf'\g<1>{len(out)}u',orig);s=re.sub(r'(#define NOVAUI_LITE_FNV32 )0x[0-9a-f]+u',rf'\g<1>0x{fnv:08x}u',s);header.write_text(s)
print('PASS all glyphs, 4-bit alpha, lossless RLE decode, 443 master/95 raw watermark, offsets and icon bytes, FNV32',hex(fnv))
