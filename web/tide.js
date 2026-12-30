const skyNames=['原景','晴礁','晚霞','月海','随时间'];
let selectedFish=-1,pressPoint=null,wasTour=false,skyCache=-1;
function waterPoint(e){
 const r=canvas.getBoundingClientRect();
 let x=239*Math.max(0,Math.min(1,(e.clientX-r.left)/r.width));
 let y=239*Math.max(0,Math.min(1,(e.clientY-r.top)/r.height));
 if(config&4)x=239-x;if(config&8)y=239-y;
 const rot=config&3;
 return [Math.round([x,y,239-x,239-y][rot]),Math.round([y,239-x,239-y,x][rot])];
}
function stopPoint(){
 if(!pressPoint)return;
 clearTimeout(pressPoint.delay);clearInterval(pressPoint.timer);pressPoint=null;api.letGo();
}
function guidePoint(){
 const p=pressPoint;
 if(!p||p.scene!==0||api.currentScene()!==0||editing||$('studio').open)return stopPoint();
 if(!p.drag){
   p.drag=true;selectedFish=-1;
   if(paused)pause(false);
   p.timer=setInterval(()=>{if(pressPoint===p)api.lure(...p.pos)},240);
 }
 api.lure(...p.pos);draw();
}
function initTide(){
 try{
   const saved=localStorage.getItem('youyu-light');
   if(/^[0-4]$/.test(saved))api.selectSea(Number(saved));
 }catch{}
 Array.from($('skies').children).forEach((button,id)=>{
   button.onclick=()=>{
     api.selectSea(id);try{localStorage.setItem('youyu-light',String(id))}catch{}
     pause(false);
   };
 });
 $('tour').onclick=()=>{selectedFish=-1;api.tourStart(+(api.tourTime()<0));pause(false)};
 $('hideFish').onclick=()=>{selectedFish=-1;draw()};
 canvas.oncontextmenu=e=>{if(api.currentScene()===0)e.preventDefault()};
 canvas.onpointerdown=e=>{
   if(e.button!==0 || !e.isPrimary || editing || pressPoint)return;
   canvas.setPointerCapture(e.pointerId);
   const pos=waterPoint(e),scene=api.currentScene();
   pressPoint={id:e.pointerId,scene,pos,origin:pos,drag:false,fish:api.fishAt(...pos)};
   if(scene===0)pressPoint.delay=setTimeout(guidePoint,230);
 };
 canvas.onpointermove=e=>{
   const p=pressPoint;
   if(!p||e.pointerId!==p.id||p.scene!==0)return;
   p.pos=waterPoint(e);
   if(p.drag||Math.hypot(p.pos[0]-p.origin[0],p.pos[1]-p.origin[1])>4)guidePoint();
 };
 canvas.onpointerup=e=>{
   const p=pressPoint;if(!p||p.id!==e.pointerId)return;
   stopPoint();
   if(p.scene!==api.currentScene()||p.drag||editing)return;
   if(!p.scene)selectedFish=p.fish;
   interact(p.origin[0]);
 };
 canvas.onpointercancel=canvas.onlostpointercapture=e=>{if(e.pointerId===pressPoint?.id)stopPoint()};
 window.addEventListener('blur',stopPoint);
 document.addEventListener('visibilitychange',()=>{if(document.hidden)stopPoint()});
 function showLink(){
   if(location.hash!=='#tide')return false;
   api.selectScene(0);api.tourStart(1);try{history.replaceState(null,'',location.href.split('#')[0])}catch{}
   return true;
 }
 showLink();
 window.addEventListener('hashchange',()=>{if(showLink())pause(false)});
}
function updateTide(scene){
 const active=scene===0&&!editing;
 $('tideBox').hidden=!active;
 if(!active){selectedFish=-1;stopPoint();return;}
 const show=api.tourTime(),tour=show>=0,sky=api.sunlight(),pearl=api.pearlCount(),visit=api.jellyActive();
 const id=tour?sky:api.seaMode();
 if(skyCache!==id){
   Array.from($('skies').children).forEach((b,n)=>b.setAttribute('aria-pressed',String(n===id)));
   skyCache=id;
 }
 if(tour!==wasTour){$('tour').setAttribute('aria-pressed',String(tour));wasTour=tour}
 const pressed=api.guiding()&&!tour;
 textIfChanged('desc',tour?'晴礁引鱼 · 晚霞开花 · 月海水母': '轻点喂鱼，点鱼看名片，按住拖动带它们游。');
 textIfChanged('tally',tour?skyNames[sky]+' · '+['','鱼群追光','珊瑚绽放','水母来访'][sky]:visit?'水母来访':'珍珠 '+pearl+'/3');
 textIfChanged('blooms',api.coralCount()&&!tour?(api.demoMode()&&api.coralCount()>api.flowers()?'试种花':'珊瑚花')+' × '+api.coralCount():'');
 textIfChanged('tideHelp',tour?'演示结束自动恢复原海景':pressed?'松开后，鱼群恢复巡游':visit?'三颗珍珠引来了水母':(id===4?skyNames[sky]+' · ':'')+'吃到三批饲料，水母来访');
 $('pearls').hidden=tour;
 Array.from($('pearls').children).forEach((el,n)=>el.classList.toggle('lit',!!visit||n<pearl));
 const title=tour?'结束 · '+Math.ceil((36000-show)/1000)+' 秒':'演示 36 秒';
 if($('tour').lastElementChild.textContent!==title)$('tour').lastElementChild.textContent=title;
 if(selectedFish>=(api.school()&7))selectedFish=-1;
 $('fishInfo').hidden=selectedFish<0;
 if(selectedFish>=0){
   let i=selectedFish,s=api.school(),kind=(s>>3)&7;
   const drawn=!(s&512)&&(api.customSlots()&(1<<i));
   const breed=drawn?'手绘鱼':fishThemes[kind===5?(i+1)%5:kind];
   textIfChanged('fishTitle',['橘子','小满','桃酥','青豆','金栗'][i]+' · '+breed);
   textIfChanged('fishStats','第 '+(i+1)+' 位 · 这次吃到 '+api.meals(i)+' 粒');
 }
}
