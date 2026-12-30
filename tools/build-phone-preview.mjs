// Package the actual phone layout with the existing tank WASM for a local rehearsal.
import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
process.chdir(fileURLToPath(new URL('../', import.meta.url)));
const wasm=readFileSync('web/preview.html','utf8').match(/atob\('(AGFzbQ[A-Za-z0-9+/=]+)'\)/)[1];
const mobile=readFileSync('firmware/CyberTank/phone_page.h','utf8').split('R"TANKPAGE(')[1].split(')TANKPAGE"')[0];
function preview(){
  const api=new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob('WASM_DATA'),ch=>ch.charCodeAt(0)))).exports;
  const canvas=document.querySelector('canvas'),ctx=canvas.getContext('2d'),img=ctx.createImageData(240,240);
  let eco=true,synced=false,last=performance.now(),actionAt=last;
  const idle=()=>eco && performance.now()-actionAt>=60000;
  function frame(){
    const now=performance.now(),addr=api.frame(Math.floor(now-last));
    last+=Math.floor(now-last);
    const pixels=new Uint16Array(api.memory.buffer,addr,57600);
    for(let i=0,j=0;i<pixels.length;i++){
      const c=pixels[i];
      img.data[j++]=(c>>11)*255/31;img.data[j++]=((c>>5)&63)*255/63;img.data[j++]=(c&31)*255/31;img.data[j++]=255;
    }
    ctx.putImageData(img,0,0);
    setTimeout(frame,idle()?80:50);
  }
  frame();
  // No network access. This adapter is never compiled into firmware.
  window.simulate=async function(_,request){
    const cmd=request.body,[name,value,more]=cmd.split(' '),n=Number(value);
    if(cmd && !request.headers['X-Tank-Auto'])actionAt=performance.now();
    const peer=api.school(),on=value==='on';
    const deny=()=>new Response('',{status:409});
    switch(name){
      case '':break;
      case 'scene':api.selectScene(n-1);break;
      case 'act':api.action(120);break;
      case 'fish':api.setSchool((peer&~7)|n);break;
      case 'style':api.setSchool((peer&~56)|(n<<3)|512);break;
      case 'art':api.setSchool((peer&~512)|(on?0:512));break;
      case 'bottom':api.setSchool(api.withResident(n));break;
      case 'weather':api.selectScene(7);api.chooseWeather(n-1);break;
      case 'ink':
        if(api.shredding())return deny();
        api.selectScene(5);
        new Uint8Array(api.memory.buffer,api.paper(),240).set(more.match(/../g).map(h=>parseInt(h,16)));
        api.shred(n);break;
      case 'eco':eco=on;break;
      case 'sea':api.selectSea(n);break;
      case 'tour':api.tourStart(+on);break;
      case 'lure':if(value==='off')api.letGo();else api.lure(n,Number(more));break;
      case 'focus':
        if(value==='start'||value==='demo'){
          if(api.phase()>0&&api.phase()<5)return deny();
          api.selectScene(6);api.resetFocus(+(value==='demo'));api.action(120);
        }else if(value==='reset')api.resetFocus(0);
        else {
          const phase=api.phase();
          if((value==='pause'&&[1,3].includes(phase))||(value==='resume'&&[2,4].includes(phase)))
            api.resumeFocus(phase+(value==='pause'?1:-1),api.demoMode(),api.remaining());
          else return deny();
        }
        break;
      case 'time':synced=api.syncTime(...(value+'-'+more).split(/[-:]/).map(Number));break;
      default:return deny();
    }
    const s=api.school();
    return new Response(JSON.stringify([api.currentScene(),api.phase(),Math.ceil(api.remaining()/1000),api.flowers(),
      (api.settings()>>11)&7,api.demoMode(),s&7,(s>>3)&7,api.resident(),+( !(s&512)),api.seaMode(),
      api.pearlCount(),api.jellyActive(),api.tourTime(),api.sunlight(),+eco,+idle(),+synced]));
  };
}
const skin=mobile.replace("await fetch('/tank'","await parent.simulate('/tank'").replace("ok?'已连接'","ok?'离线预览'").replace('等待手机校时','等待本地校时');
const shell='<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>游屿 · 遥控预览</title><style>'+
  '*{box-sizing:border-box}body{margin:0;display:flex;justify-content:center;gap:6vw;align-items:center;background:#e4f2f5;color:#12344a;font:16px/1.6 "Microsoft YaHei",sans-serif;height:100dvh}aside{width:330px}h1{font-size:24px;margin:0 0 20px}canvas{display:block;width:100%;aspect-ratio:4/3;padding-inline:12.5%;background:black;image-rendering:pixelated;border-radius:10px}iframe{width:min(100%,420px);height:min(920px,96dvh);border:0;border-radius:24px;box-shadow:0 16px 60px #12465920}p{margin:16px 0 0;font-size:15px}'+
  '@media(max-width:820px){body{display:block;height:auto}aside{width:100%;padding:18px}h1{font-size:18px;margin:0 0 8px}canvas{max-width:260px;margin:auto}p{font-size:14px}iframe{width:100%;height:820px;border-radius:0}}'+
  '</style><aside><h1>游屿 · 离线试用</h1><canvas width="240" height="240"></canvas><p>试试投喂、拖动引鱼，再换个场景。这里模拟鱼缸画面，不连接或修改开发板。</p></aside>'+
  '<script>('+preview.toString().replace('WASM_DATA',wasm)+')()</script>'+
  '<iframe title="手机遥控预览" srcdoc="'+skin.replaceAll('&','&amp;').replaceAll('"','&quot;')+'"></iframe></html>';
writeFileSync('phone.html',shell);
