// Only timer counters are saved. No text, glyphs, or shred history.
let focusStamp=0,flowerDay='',oldPhase=0;
function localDay(at){const d=new Date(at);return [d.getFullYear(),d.getMonth()+1,d.getDate()].join('-')}
function saveFocus(){
 try{localStorage.setItem('reef-garden-1',JSON.stringify([api.phase(),api.demoMode(),api.remaining(),api.flowers(),focusStamp,flowerDay]))}catch{}
}
function tickFocus(){
 const now=Date.now(),day=localDay(now),phase=api.phase(),remaining=api.remaining();
 const elapsed=Math.max(0,now-focusStamp);
 const crossed=flowerDay!==day;
 if(crossed){api.setFlowers(0);flowerDay=day}
 api.advanceFocus(Math.min(0xffffffff,elapsed));
 if(crossed && phase===1 && elapsed>=remaining && localDay(focusStamp+remaining)!==day)api.setFlowers(0);
 focusStamp=now;
 if(crossed || oldPhase!==api.phase()){
   oldPhase=api.phase();saveFocus()
 }
}
function textIfChanged(id,text){if($(id).textContent!==text)$(id).textContent=text}
function updateDesk(scene){
 const step=api.phase(),busy=step>0 && step<5,trial=api.demoMode();
 const seconds=Math.ceil(api.remaining()/1000);
 const mmss=[Math.floor(seconds/60),seconds%60].map(v=>String(v).padStart(2,'0')).join(':');
 const label=['待开始','专注','已暂停','休息','休息暂停','已完成'][step];
 if(scene===4)textIfChanged('desc',['第一幕 · 水草里打个盹。嘘，看看它被发现后会做什么。','第二幕 · 追着尾巴转圈圈。慢一点，别把自己绕晕了。','第三幕 · 偷偷给你吹一串爱心泡泡。'][api.storyIndex()]||'小鱼正在换场。');
 const badge=$('gardenBadge');
 badge.hidden=scene===6 || !busy;
 if(!badge.hidden)textIfChanged('gardenBadge',label+' '+mmss);
 if(scene===6){
   textIfChanged('clockRead',(trial?'试种 · ':'')+label+' '+mmss);
   textIfChanged('act',['开始专注','暂停专注','继续专注','暂停休息','继续休息','再种一朵'][step]);
   $('demo').disabled=busy;
   textIfChanged('status','今日开花 '+api.flowers()+' 朵');
   textIfChanged('desc',trial && busy?'试种用 25 秒开花，再休息 5 秒，不计入今日花朵。':
     step===5?(trial?'试种完成。准备好后，可以开始正式的 25 分钟。':'又多了一朵花。想继续时，再种一朵吧。'):desc[6]);
 }else textIfChanged('status',paused?'画面暂停':'本机离线预览');
 const playing=scene===5 && api.shredding();
 $('act').disabled=!!playing;
 if(scene===5)textIfChanged('act',playing?'正在散去…':'送走烦恼');
}
// Rasterizing locally keeps fonts off the microcontroller. A 96x20 mask is 240 bytes.
function makeMask(text){
 const paper=document.createElement('canvas');paper.width=96;paper.height=20;
 const pen=paper.getContext('2d',{willReadFrequently:true});
 pen.font='bold 16px "Microsoft YaHei", "PingFang SC", sans-serif';
 pen.textAlign='center';pen.textBaseline='middle';
 pen.fillText(text,48,10,95);
 const pixels=pen.getImageData(0,0,96,20).data,mask=new Uint8Array(240);
 for(let i=0;i<1920;i++)if(pixels[i*4+3]>80)mask[i>>3]|=1<<(i&7);
 paper.width=0;return mask;
}
function sendAway(){
 if(api.shredding())return;
 const field=$('worry');
 const glyphs=makeMask(field.value.trim().slice(0,6));
 new Uint8Array(api.memory.buffer,api.paper(),240).set(glyphs);
 field.value='';api.shred($('effect').selectedIndex);draw();
}
function initDesk(){
 focusStamp=Date.now();flowerDay=localDay(focusStamp);
 try{
  const state=JSON.parse(localStorage.getItem('reef-garden-1'));
  if(Array.isArray(state) && state.length===6 && state.slice(0,5).every(Number.isSafeInteger) &&
     state[4]>0 && state[4]<=focusStamp+60000){
   api.resumeFocus(state[0],state[1],state[2]);api.setFlowers(state[3]);
   focusStamp=state[4];flowerDay=state[5];
  }
 }catch{}
 tickFocus();
 $('quiet').onchange=()=>{api.setQuiet(+!$('quiet').checked);draw()};
 $('weather').onchange=()=>{api.chooseWeather($('weather').selectedIndex);pause(false)};
 $('worry').onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing){e.preventDefault();interact()}};
 $('demo').onclick=()=>{tickFocus();api.resetFocus(1);interact();saveFocus()};
 $('clearTimer').onclick=()=>{tickFocus();api.resetFocus(0);saveFocus();pause(false)};
 $('gardenBadge').onclick=()=>{api.selectScene(6);pause(false)};
 window.addEventListener('pagehide',()=>{tickFocus();saveFocus();$('worry').value=''});
 document.addEventListener('visibilitychange',()=>{tickFocus();if(!document.hidden && !$('studio').open)draw()});
}
