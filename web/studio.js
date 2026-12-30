// The editor and firmware share the same row-major 25 × 14 RGB565 format.
// A zero pixel is transparent. JSON transfers data only, never executable code.
const fishW=25, fishH=14, fishSize=fishW*fishH;
const fishKey='reef-fish-v2';
function to565(hex) {
  const v=Number.parseInt(hex.slice(1),16);
  return ((v>>>8)&0xf800)|((v>>>5)&0x7e0)|((v>>>3)&31)||1;
}
function toHex(p){
  return '#'+[Math.round((p>>11)*255/31),Math.round(((p>>5)&63)*255/63),Math.round((p&31)*255/31)]
    .map(v=>v.toString(16).padStart(2,'0')).join('');
}
function checkedArt(row) {
  if(!Array.isArray(row)||row.length!==fishSize||
     !row.every(p=>Number.isInteger(p)&&p>=0&&p<=65535)||!row.some(Boolean))
    throw Error('请选用有效的 25 × 14 小鱼文件。');
  return row;
}
function encodeFish(pixels) {
  return JSON.stringify({format:'youyu-fish-v1',width:fishW,height:fishH,pixels:checkedArt(pixels)});
}
function decodeFish(data){
  const obj=JSON.parse(data);
  if(!obj||obj.format!=='youyu-fish-v1'||obj.width!==fishW||obj.height!==fishH)
    throw Error('无法识别这个版本。');
  return checkedArt(obj.pixels);
}
function boardFile(rows,school=67){
  if(!Array.isArray(rows)||![3,5].includes(rows.length)) throw Error('Expected 3 or 5 slots');
  rows=[...rows,...Array(5-rows.length).fill(null)];
  const lines=rows.map(row=>{
    if(row===null)return '  {}';
    checkedArt(row);
    const grid=[];
    for(let y=0;y<fishH;y++)grid.push('    '+row.slice(y*fishW,y*fishW+fishW)
      .map(p=>'0x'+p.toString(16).padStart(4,'0')).join(','));
    return '  {\n'+grid.join(',\n')+'\n  }';
  });
  return '#pragma once\n#include <stdint.h>\n// RGB565. Zero is transparent.\n'+
    '#define TANK_INITIAL_SCHOOL '+school+'\nstatic const uint16_t tankArt[5][350] = {\n'+lines.join(',\n')+'\n};\n';
}
function floodFill(row,start,value){
  const old=row[start];
  if(old===value)return;
  const stack=[start];
  while(stack.length){
    const n=stack.pop();
    if(row[n]!==old) continue;
    row[n]=value;
    if(n%fishW>0)stack.push(n-1);
    if(n%fishW<fishW-1)stack.push(n+1);
    if(n>=fishW)stack.push(n-fishW);
    if(n<fishSize-fishW)stack.push(n+fishW);
  }
}
function strokeLine(row,from,to,value){
  const x=from%fishW,y=Math.floor(from/fishW);
  const dx=to%fishW-x,dy=Math.floor(to/fishW)-y;
  const n=Math.max(1,Math.abs(dx),Math.abs(dy));
  for(let i=0;i<=n;i++)row[Math.round(y+dy*i/n)*fishW+Math.round(x+dx*i/n)]=value;
}
function sameFish(a,b){return a.every((p,i)=>p===b[i])}
let trialFrame=()=>{};
function initStudio(){
  const dialog=$('studio'), board=$('artBoard'), pen=board.getContext('2d');
  const trial=$('trial').getContext('2d'), frame=trial.createImageData(96,56);
  const slots=[...dialog.querySelectorAll('.slots button')];
  const tools=[...dialog.querySelectorAll('[data-tool]')];
  const scratch=new Uint16Array(api.memory.buffer,api.fishDraft(),fishSize);
  function originals(){return slots.map((_,i)=>{api.fishTemplate(i);return Array.from(scratch)})}
  let original=originals();
  const choices=[
    ['朱红','#ff5034'],['橙黄','#ff9b28'],['柠檬','#ffe572'],['鲜绿','#91e65a'],
    ['薄荷','#2ed6ac'],['天青','#47def7'],['海蓝','#3184ff'],['葡萄','#9657ec'],
    ['桃粉','#fe70ae'],['浅粉','#ffc2c4'],['米白','#fff5c8'],['白色','#ffffff'],['墨蓝','#112637']
  ];
  let applied=slots.map(()=>null),drafts=[],index=0,mode='pencil',color=to565('#ffe572');
  let history=[],pointer=null,lastCell=null,before=null,strokeMode='',cursor=0,session=0;
  let storageError=false;
  const current=()=>drafts[index];
  const serialize=()=>drafts.map((row,i)=>sameFish(row,original[i])?null:row.slice());
  function install(rows){
    rows.forEach((row,i)=>{
      if(row)scratch.set(row);else scratch.fill(0);
      api.applyFish(i);
    });
    applied=rows;
  }
  try{
    const raw=localStorage.getItem(fishKey)??localStorage.getItem('reef-fish-v1');
    if(raw!==null){
      const saved=JSON.parse(raw);
      if(!Array.isArray(saved)||![3,5].includes(saved.length))throw Error('Invalid save');
      while(saved.length<5)saved.push(null);
      install(saved.map(r=>r===null?null:checkedArt(r)));
    }
  }catch{storageError=true}
  const tip=(msg,error=false)=>{$('tip').textContent=msg;$('tip').classList.toggle('error',error)};
  const hint=()=>tip(index>=(api.school()&7)?'这条鱼暂时隐藏。改画入缸后会自动增加显示数量。':'五条鱼都可单独改画。点「放入鱼缸」一起保存。');
  function pickTool(name){
    mode=name;
    tools.forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.tool===mode)));
    board.style.cursor=name==='pick'?'copy':'crosshair';
  }
  function pickColor(p){
    color=p;
    const selected=choices.findIndex(([,hex])=>to565(hex)===p);
    dialog.querySelectorAll('.paint').forEach((b,i)=>b.setAttribute('aria-pressed',String(i===selected)));
    $('moreColor').classList.toggle('chosen',selected<0);
    $('moreColor').style.background=selected<0?toHex(p):'';
    $('picker').value=toHex(p);
    if(mode==='pick'||mode==='erase')pickTool('pencil');
  }
  function thumbnail(row,canvas,zoom=1) {
    const ctx=canvas.getContext('2d');
    ctx.clearRect(0,0,canvas.width,canvas.height);
    row.forEach((p,n)=>{
      if(p){ctx.fillStyle=toHex(p);ctx.fillRect(n%fishW*zoom,Math.floor(n/fishW)*zoom,zoom,zoom)}
    });
  }
  trialFrame=now=>{
    readFrame(api.tryFish(paused?0:now),frame);
    trial.putImageData(frame,0,0);
  };
  function paint(){
    const row=current();
    scratch.set(row);
    const s=board.width/fishW;
    // Make each grid boundary at least one CSS pixel on narrow touch screens.
    const gap=Math.min(3,Math.max(1,Math.round(board.width/board.clientWidth)));
    pen.fillStyle='#405863';pen.fillRect(0,0,board.width,board.height);
    for(let y=0;y<fishH;++y)for(let x=0;x<fishW;++x){
      const p=row[y*fishW+x];
      pen.fillStyle=p?toHex(p):((x+y)%2?'#19353f':'#18303b');
      pen.fillRect(x*s+gap,y*s+gap,s-gap,s-gap);
    }
    pen.save();pen.strokeStyle='#8febe1b3';pen.lineWidth=2;pen.setLineDash([7,7]);
    pen.beginPath();pen.moveTo(6*s,0);pen.lineTo(6*s,board.height);pen.stroke();pen.restore();
    if(board.matches(':focus-visible')){
      pen.lineWidth=3;pen.strokeStyle='white';
      pen.strokeRect(cursor%fishW*s+2,Math.floor(cursor/fishW)*s+2,s-4,s-4);
    }
    thumbnail(row,slots[index].querySelector('canvas'));
    $('undo').disabled=!history[index].undo.length;
    $('redo').disabled=!history[index].redo.length;
    trialFrame(performance.now());
  }
  function selectFish(i){
    index=i;
    slots.forEach((button,j)=>{
      button.setAttribute('aria-pressed',String(j===index));
      thumbnail(drafts[j],button.querySelector('canvas'));
    });
    paint();
  }
  function commit(prev){
    if(!sameFish(prev,current())){
      const h=history[index]; h.undo.push(prev);if(h.undo.length>80)h.undo.shift();h.redo=[];
      if(!current().some(Boolean))tip('从空白开始画。鱼头朝右，虚线左边是尾巴。');
      else hint();
    }
    paint();
  }
  function replace(row){
    const prev=current();drafts[index]=row.slice();commit(prev);
  }
  function moveHistory(redo){
    if(pointer!==null)return;
    const h=history[index],from=redo?h.redo:h.undo,to=redo?h.undo:h.redo;
    if(!from.length)return;
    to.push(current());drafts[index]=from.pop();paint();hint();
  }
  function cell(e){
    const r=board.getBoundingClientRect();
    const x=Math.floor((e.clientX-r.left)*fishW/r.width);
    const y=Math.floor((e.clientY-r.top)*fishH/r.height);
    return x<0||x>=fishW||y<0||y>=fishH?null:y*fishW+x;
  }
  function dab(n,m){
    if(n===null){lastCell=null;return}
    cursor=n;
    if(m==='pick'){
      if(current()[n])pickColor(current()[n]);else tip('这里是透明格，试试有颜色的格子。');
    }else if(m==='fill')floodFill(current(),n,color);
    else strokeLine(current(),lastCell??n,n,m==='erase'?0:color);
    lastCell=n;paint();
  }
  board.oncontextmenu=e=>e.preventDefault();
  board.onpointerdown=e=>{
    if(pointer!==null || (e.button!==0 && e.button!==2))return;
    e.preventDefault();pointer=e.pointerId;board.setPointerCapture(pointer);
    before=current().slice();lastCell=null;
    strokeMode=e.button===2?'erase':mode;dab(cell(e),strokeMode);
  };
  board.onpointermove=e=>{
    if(pointer===e.pointerId && ['pencil','erase'].includes(strokeMode)) {
      const n=cell(e);if(n!==lastCell)dab(n,strokeMode);
    }
  };
  function endStroke(e){
    if(pointer!==e.pointerId)return;
    if(e.type==='pointerup' && ['pencil','erase'].includes(strokeMode))dab(cell(e),strokeMode);
    pointer=null;lastCell=null;commit(before);
  }
  board.onpointerup=board.onpointercancel=board.onlostpointercapture=endStroke;
  board.onfocus=board.onblur=()=>{if(dialog.open)paint()};
  window.addEventListener('resize',()=>{if(dialog.open)paint()});
  board.onkeydown=e=>{
    const dx=Number(e.key==='ArrowRight')-Number(e.key==='ArrowLeft');
    const dy=Number(e.key==='ArrowDown')-Number(e.key==='ArrowUp');
    if(dx||dy){
      e.preventDefault();
      const x=Math.min(fishW-1,Math.max(0,cursor%fishW+dx));
      const y=Math.min(fishH-1,Math.max(0,Math.floor(cursor/fishW)+dy));
      cursor=x+fishW*y;paint();
    }else if([' ','Enter','Delete'].includes(e.key)){
      e.preventDefault();const prev=current().slice();lastCell=null;
      dab(cursor,e.key==='Delete'?'erase':mode);lastCell=null;commit(prev);
    }
  };
  dialog.onkeydown=e=>{
    if((e.ctrlKey||e.metaKey)&&['z','y'].includes(e.key.toLowerCase())){
      e.preventDefault();moveHistory(e.shiftKey||e.key.toLowerCase()==='y');
    }
  };
  choices.forEach(([name,hex])=>{
    const b=document.createElement('button');
    b.className='paint';b.title=name;b.setAttribute('aria-label',name);b.style.backgroundColor=hex;
    b.onclick=()=>pickColor(to565(hex));$('palette').insertBefore(b,$('moreColor'));
  });
  tools.forEach(b=>b.onclick=()=>pickTool(b.dataset.tool));
  slots.forEach((b,i)=>b.onclick=()=>{if(pointer===null){selectFish(i);hint()}});
  $('picker').oninput=e=>pickColor(to565(e.target.value));
  $('undo').onclick=()=>moveHistory(false);$('redo').onclick=()=>moveHistory(true);
  $('clearFish').onclick=()=>replace(Array(fishSize).fill(0));
  $('defaultFish').onclick=()=>replace(original[index]);
  $('discard').onclick=()=>dialog.close();
  dialog.onclose=()=>{session++;pointer=null;lastCell=null;last=performance.now();draw()};
  $('openStudio').disabled=false;
  $('openStudio').onclick=()=>{
    release();if(editing)chart(false);
    original=originals();
    drafts=applied.map((row,i)=>(row||original[i]).slice());
    history=slots.map(()=>({undo:[],redo:[]}));
    dialog.showModal();dialog.scrollTop=0;
    pickTool('pencil');pickColor(color);selectFish(index);
    if(storageError)tip('未能读取本地作品，请先导出文件备份。',true);else hint();
  };
  function ready(all=false){
    const empty=all?drafts.findIndex(r=>!r.some(Boolean)):current().some(Boolean)?-1:index;
    if(empty<0)return true;
    selectFish(empty);tip('这张画布还是空的。画几笔或点「恢复原鱼」。',true);return false;
  }
  // A newly drawn fish should be visible. A plain export keeps the selected layout.
  function layoutFor(rows){
    const settings=api.school();
    let count=settings&7,changed=false;
    rows.forEach((row,i)=>{
      if(row&&(!applied[i]||!sameFish(row,applied[i]))){
        changed=true;
        count=Math.max(count,i+1);
      }
    });
    return changed?((settings&~519)|count):settings;
  }
  $('releaseFish').onclick=()=>{
    if(!ready(true))return;
    const rows=serialize();
    api.setSchool(layoutFor(rows));
    install(rows);
    try{ localStorage.setItem(fishKey,JSON.stringify(rows));storageError=false }
    catch{ storageError=true }
    api.selectScene(0);pause(false);dialog.close();
    notice(storageError?'本次有效，请导出备份':'小鱼已入缸');
  };
  function download(name,blob){
    const a=document.createElement('a');a.download=name;a.href=URL.createObjectURL(blob);
    document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),30000);
  }
  $('saveFish').onclick=()=>{
    if(!ready())return;
    download('游屿-小鱼'+(index+1)+'.json',new Blob([encodeFish(current())],{type:'application/json'}));
    tip('导出当前小鱼的 JSON 文件后，可在另一台电脑上导入。');
  };
  $('savePng').onclick=()=>{
    if(!ready())return;
    const out=document.createElement('canvas'),n=index;
    out.width=fishW*20;out.height=fishH*20;thumbnail(current(),out,20);
    out.toBlob(blob=>{if(blob)download('游屿-小鱼'+(n+1)+'.png',blob)},'image/png');
    tip('PNG 是透明底图片。想保留可编辑的格子，请用「导出小鱼」。');
  };
  $('saveBoard').onclick=()=>{
    if(!ready(true))return;
    const rows=serialize();
    download('fish_art.h',new Blob([boardFile(rows,layoutFor(rows))],{type:'text/plain'}));
    tip('fish_art.h 包含五条鱼和初始布置，需随固件重新编译。网页不会写入开发板。');
  };
  $('importFish').onclick=()=>$('fishFile').click();
  $('fishFile').onchange=async e=>{
    const f=e.target.files[0],ticket=session,n=index;e.target.value='';
    if(!f)return;
    try{
      if(f.size>16384)throw Error('File too large');
      const row=decodeFish(await f.text());
      if(session!==ticket||index!==n||!dialog.open)return;
      replace(row);tip('已载入这条小鱼，点「放入鱼缸」保存。');
    }catch{tip('请使用「导出小鱼」生成的 JSON 文件。原图已保留。',true)}
  };
}
