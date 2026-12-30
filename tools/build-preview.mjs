import { readFileSync, writeFileSync, mkdtempSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
process.chdir(fileURLToPath(new URL('../', import.meta.url)));
const dir=mkdtempSync(join(tmpdir(),'tank-wasm-'));
const zig=process.env.ZIG || (process.platform==='win32'
  ? join(process.env.LOCALAPPDATA,'CyberTankToolchain','zig-windows-x86_64-0.13.0','zig.exe') : 'zig');
function run(...args){
  const result=spawnSync(zig,args,{stdio:'inherit'});
  if(result.error) throw result.error;
  if(result.status) throw Error('Wasm build failed');
}
try {
  const out=join(dir,'tank.wasm');
  const obj=join(dir,'tank.o');
  run('cc','-x','c++','-std=c++11','-target','wasm32-freestanding','-O3','-fno-exceptions',
    '-fno-rtti','-fno-builtin','-nostdlib','-c','web/bridge.cpp','-o',obj);
  run('build-exe',obj,'-target','wasm32-freestanding','-fno-entry','-O','ReleaseSmall',
    ...'frame pageFrame currentScene storyIndex setQuiet chooseWeather paper shred shredding phase demoMode remaining flowers advanceFocus resetFocus setFlowers resumeFocus selectScene action knock sampleKey configure setChart setAuto restore settings syncTime fishDraft fishTemplate applyFish tryFish school setSchool resident withResident customSlots swatch seaMode selectSea sunlight pearlCount coralCount jellyActive tourTime tourStart lure guiding letGo fishAt meals'
      .split(' ').map(name=>'--export='+name),'-femit-bin='+out);
  const bytes=readFileSync(out);
  const {instance:{exports:api}}=await WebAssembly.instantiate(bytes);
  if(api.settings()!==0 || !api.frame(50)) throw Error('Invalid core');
  console.log('Wasm verified:', bytes.length, 'bytes');
  const page=readFileSync('web/preview.template','utf8')
    .replace('/* tide.css */',()=>readFileSync('web/tide.css','utf8'))
    .replace('/* tide.js */',()=>readFileSync('web/tide.js','utf8'))
    .replace('<!-- tide -->',()=>readFileSync('web/tide.fragment','utf8'))
    .replace('/* reef.css */',()=>readFileSync('web/reef.css','utf8'))
    .replace('/* reef.js */',()=>readFileSync('web/reef.js','utf8'))
    .replace('/* desk.js */',()=>readFileSync('web/desk.js','utf8'))
    .replace('/* studio.css */',()=>readFileSync('web/studio.css','utf8'))
    .replace('<!-- studio -->',()=>readFileSync('web/studio.fragment','utf8'))
    .replace('/* studio.js */',()=>readFileSync('web/studio.js','utf8'))
    .replace('__REEF_WASM__',bytes.toString('base64'));
  if(!page.includes(bytes.toString('base64')) || !page.includes('id="studio"') ||
     !page.includes('function initStudio(')) throw Error('Incomplete preview build');
  new Function(page.match(/<script>([\s\S]*?)<\/script>/)[1]);
  for(const dest of ['index.html','web/preview.html']) writeFileSync(dest,page);
} finally {
  rmSync(dir,{force:true,recursive:true});
}
