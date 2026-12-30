// The old scene key is shared with v0.4. School and personal drawings live
// separately, so hiding a fish or browsing a preset never erases a drawing.
const schoolKey='reef-layout-v1';
const fishThemes=['小丑鱼','锦鲤','斗鱼','河豚','灯鱼','混养'];
const residents=['留空','螃蟹','海星','章鱼','管海绵','同住'];
let lastSchool=-1,lastArt=-1;
function initSchool(){
 try{
  const saved=Number(localStorage.getItem(schoolKey));
  if(Number.isInteger(saved)&&saved>0&&saved<2048)api.setSchool(saved);
 }catch{}
 function change(value){
   if(!api.setSchool(value))return;
   if(paused)pause(false);else draw();
 }
 function option(parent,title,label,run,row=-1,index=-1){
   const b=document.createElement('button');
   b.type='button';b.title=title;b.setAttribute('aria-label',title);
   if(row>=0){
     const pic=document.createElement('canvas'),scale=row===1&&index===5?2:1;
     pic.width=56*scale;pic.height=36*scale;pic.setAttribute('aria-hidden','true');
     const pen=pic.getContext('2d'),tile=pen.createImageData(pic.width,pic.height);
     readFrame(api.swatch(row,index),tile);
     const px=tile.data;
     for(let k=0;k<px.length;k+=4)if(!(px[k]||px[k+1]||px[k+2]))px[k+3]=0;
     pen.putImageData(tile,0,0);
     b.append(pic);
   }
   b.append(document.createTextNode(label));b.onclick=run;$(parent).append(b)
 }
 for(let n=1;n<=5;n++)option('fishCount',n+' 条鱼',n+'',()=>change((api.school()&~7)|n));
 fishThemes.forEach((label,i)=>option('fishStyle',label,label,()=>{
   const custom=api.customSlots();
   change((api.school()&~56)|(i<<3)|(custom?512:0));
   if(custom)notice('手绘已保留，可随时显示')
 },0,i));
 residents.forEach((label,i)=>option('fishBed',i===5?'四种同住':label,label,()=>change(api.withResident(i)),1,i));
 function bedLink(){
   if(location.hash!=='#seabed')return false;
   api.selectScene(0);
   api.setSchool(api.withResident(5));
   try{history.replaceState(null,'',location.href.split('#')[0])}catch{}
   return true;
 }
 bedLink();
 window.addEventListener('hashchange',()=>{if(bedLink())pause(false)});
 $('showArt').onchange=()=>change((api.school()&~512)|($('showArt').checked?0:512));
}
function updateSchool(scene){
 const show=scene===0||scene===4,settings=api.school(),custom=api.customSlots();
 $('school').hidden=!show;
 if(lastSchool===settings && lastArt===custom)return;
 lastSchool=settings;lastArt=custom;
 try{localStorage.setItem(schoolKey,String(settings))}catch{}
 const count=settings&7;
 for(const [name,index] of [['fishCount',count-1],['fishStyle',(settings>>3)&7],['fishBed',api.resident()]]){
   Array.from($(name).children).forEach((b,n)=>b.setAttribute('aria-pressed',String(n===index)))
 }
 $('showArtWrap').hidden=!custom;
 $('showArt').checked=!(settings&512);
 const visible=custom&((1<<count)-1);
 $('artSummary').textContent=!visible?'手绘鱼在后面的位置':(settings&512)?'勾选即可恢复手绘':'已画的鱼优先使用手绘图案';
}
