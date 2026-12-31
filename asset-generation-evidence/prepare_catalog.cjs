const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const P=__dirname,R=path.dirname(P),src=path.join(P,'source','src'),sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const baseline=fs.readFileSync(path.join(R,'nova-flux-r12-dnd-ui-pack-semibold-review','source','src','gx9_ldr.c'),'utf8');
const old=[...baseline.split('g_curated_films[] = {')[1].split('};')[0].matchAll(/\{\s*(\d+)u,\s*(\d+)u,\s*"([^"]+)"\s*\}/g)].map(m=>({record:+m[1],cat:+m[2],name:m[3]}));
assert.equal(old.length,56);
const requested=[
['Classic Chrome','Classic Neg','Eterna','Velvia','Provia','ProNeg Hi','ProNeg Std','Fuji Pro 400H'],
['Kodak Portra 400','Kodak Portra 160','Kodak Portra 800','Kodak Gold 200','Kodak Ektar 100','Fuji Superia 200','Fuji Superia 400','Superia 800','Agfa Vista 200','Agfa Ultra 100','Lomo Redscale','Fuji 160C'],
['CineStill 800T','CineStill 50D','Vision3 250D','Vision3 500T','Kodak 2393','Teal & Orange'],
['Fuji Velvia 50','Fuji Provia 100F','Fuji Astia 100F','Kodachrome 64','Kodak E100GX','Kodak E100VS','Fuji Sensia 100','Fuji Provia 400X'],
['Acros 100','Kodak Tri-X 400','Ilford HP5 Plus','Kodak T-Max 400','Ilford Delta 100','Fuji Neopan 1600','Kodak T-Max 3200','Kodak HIE Infrared'],
['Fuji FP-100C','Fuji FP-3000B','Polaroid 669','Polaroid 690','Polaroid PX-680','Polaroid PX-70'],
['Day for Night','V-Log to 709']];
const extra={'Fuji 160C':[28,'自然肤色，鲜明色彩','Natural skin tones, vivid color'],'Fuji Sensia 100':[119,'自然色彩，柔和影调','Natural color, soft tone'],'Fuji Provia 400X':[118,'鲜明色彩，精细影调','Vivid color, fine tone'],'Kodak T-Max 3200':[57,'低光黑白，丰富影调','Low-light monochrome, rich tone'],'Kodak HIE Infrared':[299,'黑白影调，强反差','Infrared monochrome, strong contrast']};
const desc=new Map(fs.readFileSync(path.join(R,'r12-dnd-ui-film-descriptions-review','film-description-2glyph-comparison.tsv'),'utf8').replace(/^\uFEFF/,'').trim().split(/\r?\n/).slice(1).map(l=>{let [n,_,cn,en]=l.split('\t');return[n,[cn,en]]}));
const selected=requested.flatMap((names,cat)=>names.map(name=>{const x=old.find(x=>x.name===name);assert(x?x.cat===cat:extra[name]);return {name,cat,record:x?x.record:extra[name][0],desc:x?desc.get(name):extra[name].slice(1),oldSlot:old.findIndex(x=>x.name===name)};}));
const revised=fs.readFileSync(path.join(P,'descriptions-refined.tsv'),'utf8').replace(/^\uFEFF/,'').trim().split(/\r?\n/).map(x=>x.split('\t'));
assert.deepEqual(revised.map(x=>x[0]),selected.map(x=>x.name));
assert.equal(new Set(revised.map(x=>x[1])).size,50);
assert.equal(new Set(revised.map(x=>x[2])).size,50);
for(let i=0;i<50;i++)selected[i].desc=revised[i].slice(1);
assert.equal(selected.length,50);assert.equal(new Set(selected.map(x=>x.record)).size,50);
const map=old.map(x=>selected.findIndex(y=>y.name===x.name));assert.equal(map.filter(x=>x>=0).length,45);
const orig=fs.readFileSync(path.join(R,'Controlled-Test-NOVA-FLUX-R12-DND-v0.12-RC1-GCC14.2','SD-ROOT','NOVALUTS.BIN'));assert(orig.toString('ascii',0,4)==='NLUT'&&orig.readUInt16LE(4)===326&&orig.readUInt16LE(6)===2212);
const header=Buffer.from(orig.subarray(0,8));header.write('N50L');header.writeUInt16LE(50,4);
const records=selected.map(x=>orig.subarray(8+x.record*2212,8+(x.record+1)*2212));
const compact=Buffer.concat([header,...records]);assert.equal(compact.length,110608);
for(let i=0;i<50;i++)assert(compact.subarray(8+i*2212,8+(i+1)*2212).equals(records[i]));
fs.writeFileSync(path.join(P,'NOVALUTS.BIN'),compact);
fs.writeFileSync(path.join(P,'catalog.json'),JSON.stringify({oldPackSha256:sha(orig),newPackSha256:sha(compact),bytes:compact.length,records:selected.map((x,i)=>({...x,newSlot:i,sourceName:records[i].toString('ascii',0,20).split('\0')[0].trim(),recordSha256:sha(records[i])})),oldToNew:map},null,2));
fs.writeFileSync(path.join(P,'film-descriptions.tsv'),'\ufeffFilm\tChinese\tEnglish\n'+selected.map(x=>[x.name,...x.desc].join('\t')).join('\n'));
let atlas=fs.readFileSync(path.join(P,'NOVAUI.RC1.BIN')),base=atlas.readUInt32LE(12),n=atlas.readUInt16LE(base+4),chars=new Set(Array.from({length:n},(_,i)=>String.fromCodePoint(atlas.readUInt16LE(base+8+i*12+4))));
let missing=[...new Set(selected.flatMap(x=>[...x.desc[0],...x.desc[1]]).filter(c=>!chars.has(c)))].sort(); console.log('Missing',missing);assert.deepEqual(missing,['丰','然'].sort());
let l=baseline;
function replace(a,b){assert.equal(l.split(a).length,2,a);l=l.replace(a,b)}
replace('#define NLUT_PACK_MAGIC 0x54554c4eu /* "NLUT" */','#define NLUT_PACK_MAGIC 0x4c30354eu /* "N50L": RC2 compact catalog, incompatible with legacy index layout */\n#define RC2_FILM_COUNT 50u');
replace('#define CFG_VER         10u','#define CFG_RC2_VER     11u\n#define CFG_VER         10u');
const lookup='static const unsigned char rc2_legacy_map[56] = {\n    '+map.map(i=>i<0?'255':i).join(',')+'\n};\nstatic inline unsigned rc2_legacy_slot(unsigned slot, unsigned cube_count) {\n    if (slot < 56u) return rc2_legacy_map[slot];\n    if (slot < 80u && slot-56u < cube_count) return 50u+slot-56u;\n    return 255u;\n}\n';
fs.writeFileSync(path.join(src,'gx9_rc2_catalog.h'),'#pragma once\n/* RC1 56-slot to RC2 50-slot mapping. 255 means removed or invalid. */\n'+lookup);
replace('static int gx9_save_cfg_path(const char *path)','#include "gx9_rc2_catalog.h"\nstatic int rc2_catalog_active(void) { return g_ldr.pack_fmt == 2u && g_pack_lut_count == RC2_FILM_COUNT; }\n\nstatic int gx9_save_cfg_path(const char *path)');
replace('io->version     = CFG_VER;','io->version     = rc2_catalog_active() ? CFG_RC2_VER : CFG_VER;');
replace('(io->version == CFG_VER || io->version == 9u) &&','(rc2_catalog_active() ? (io->version == CFG_RC2_VER || io->version == CFG_VER) : (io->version == CFG_VER || io->version == 9u)) &&');
replace('        /* Per-LUT Color Grading wheels (FX_WHEEL..FX_CNR-1); Texture globals migrate cleanly if legacy CFG */','        const int remap = rc2_catalog_active() && io->version == CFG_VER;\n        /* Per-LUT Color Grading wheels (FX_WHEEL..FX_CNR-1); Texture globals migrate cleanly if legacy CFG */');


replace(`        for (u32 k = 0u; k < MAX_LUTS; k++) {
            for (int i = 0; i < FX_COUNT; i++) film_fx[k].value[i] = 0;
            if (ext) {
                for (int i = FX_WHEEL; i < FX_CNR; i++) {
                    film_fx[k].value[i] = (i8)clamp_i((int)fx_io.slots[k].value[i], -9, 9);
                }
            }
        }`,`        for (u32 k = 0u; k < MAX_LUTS; k++)
            for (int i = 0; i < FX_COUNT; i++) film_fx[k].value[i] = 0;
        if (ext) for (u32 k = 0u; k < MAX_LUTS; k++) {
            u32 dst = remap ? rc2_legacy_slot(k, g_ldr.cube_count) : k;
            if (dst >= MAX_LUTS) continue;
            for (int i = FX_WHEEL; i < FX_CNR; i++)
                film_fx[dst].value[i] = (i8)clamp_i((int)fx_io.slots[k].value[i], -9, 9);
        }`);
replace('            if (io->favs[i] < g_ldr.lut_count) g_favs[g_ldr.fav_count++] = io->favs[i];','            u32 dst = remap ? rc2_legacy_slot(io->favs[i],g_ldr.cube_count) : io->favs[i];\n            if (dst < g_ldr.lut_count) g_favs[g_ldr.fav_count++] = (u16)dst;');
replace('        fw_memcpy(g_recipes, io->recipes, sizeof(g_recipes));',`        if (remap) {
            for (u32 k=0u;k<MAX_LUTS;k++) gx9_recipe_reset(&g_recipes[k]);
            for (u32 k=0u;k<MAX_LUTS;k++) {
                u32 dst=rc2_legacy_slot(k,g_ldr.cube_count);
                if (dst<MAX_LUTS) g_recipes[dst]=io->recipes[k];
            }
        } else fw_memcpy(g_recipes, io->recipes, sizeof(g_recipes));`);
replace('        u32 slot = io->active_slot;\n        u32 cat  = io->active_cat;\n        u32 en   = io->lut_enabled ? 1u : 0u;',`        u32 slot = remap ? rc2_legacy_slot(io->active_slot,g_ldr.cube_count) : io->active_slot;
        u32 cat  = io->active_cat;
        u32 en   = io->lut_enabled ? 1u : 0u;
        /* Removed active film: safe default without silently changing photo color. */
        if (remap && slot >= g_ldr.lut_count) { slot=0u;cat=0u;en=0u; }
        else if (remap && cat!=CAT_FAV_ID && cat!=CAT_MYLUT_ID && slot<g_ldr.lut_count)
            cat=g_lut_meta[slot].cat_id;`);
const start=l.indexOf('/* Curated 56 Iconic Classic Films');const end=l.indexOf('};',l.indexOf('g_curated_films[] = {'))+2;
assert(start>0&&end>start);
l=l.slice(0,start)+'/* Frozen RC2 50-film catalog. Compact N50L records in identical order. */\nstatic const curated_film_t g_curated_films[] = {\n'+selected.map((x,i)=>'    { '+i+'u, '+x.cat+'u, '+JSON.stringify(x.name)+' },').join('\n')+'\n};'+l.slice(end);
replace('stride != NLUT_REC_SIZE || count == 0u','stride != NLUT_REC_SIZE || count != RC2_FILM_COUNT');
fs.writeFileSync(path.join(src,'gx9_ldr.c'),l);
let ui=fs.readFileSync(path.join(R,'r12-dnd-ui-rc2-preview','gx9_ui.c'),'utf8');
const key='    if(st->is_custom_cube)return L(st,"自定义 LUT，实时调色","Custom LUT, live grading");';assert.equal(ui.split(key).length,2);
const strings=selected.map(x=>'        {'+[x.name,...x.desc].map(y=>JSON.stringify(y)).join(',')+'},').join('\n');
ui=ui.replace(key,key+'\n    /* Exact RC2 names; read-only descriptions, generic fallback for external packs. */\n    static const struct { const char *name,*cn,*en; } descs[] = {\n'+strings+'\n    };\n    for(unsigned i=0;i<sizeof(descs)/sizeof(descs[0]);i++){\n        const char *a=f,*b=descs[i].name;\n        while(*a && *a==*b){a++;b++;}\n        if(!*a && !*b)return L(st,descs[i].cn,descs[i].en);\n    }');
fs.writeFileSync(path.join(src,'gx9_ui.c'),ui);
let h=fs.readFileSync(path.join(src,'gx9_ui.h'),'utf8').replace(/(#define NOVAUI_LITE_FILE_SZ\s+)\S+/,'$194806u').replace(/(#define NOVAUI_LITE_FNV32\s+)\S+/,'$10xf6af9329u');
// Avoid replacement-string capture ambiguities (use callback).
h=fs.readFileSync(path.join(src,'gx9_ui.h'),'utf8').replace(/(#define NOVAUI_LITE_FILE_SZ\s+)\S+/,(_,a)=>a+'94806u').replace(/(#define NOVAUI_LITE_FNV32\s+)\S+/,(_,a)=>a+'0xf6af9329u');
fs.writeFileSync(path.join(src,'gx9_ui.h'),h);
const expected=JSON.parse(fs.readFileSync(path.join(P,'rc1-source-sha256.json'),'utf8'));
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(x=>x.isDirectory()?walk(path.join(d,x.name)):[path.join(d,x.name)]);
const s=path.join(P,'source');const files=['build.sh',...['src','sdk','tools'].flatMap(x=>walk(path.join(s,x)).map(f=>path.relative(s,f).replace(/\\/g,'/')))];
const manifest=Object.fromEntries(files.sort().map(f=>[f,sha(fs.readFileSync(path.join(s,f)))]));
let changes=Object.keys(manifest).filter(f=>manifest[f]!==expected[f]);let absent=Object.keys(expected).filter(f=>!manifest[f]);
assert.deepEqual(changes.sort(),['src/gx9_ldr.c','src/gx9_rc2_catalog.h','src/gx9_ui.c'].sort());assert.deepEqual(absent,[]);
fs.writeFileSync(path.join(P,'rc2-pre-font-sha256.json'),JSON.stringify(manifest,null,2));
console.log('PASS 50 byte-identical records, 45 retained + 5 new, 11 removed; pack',compact.length,'bytes, SHA256',sha(compact),'changed',changes);


