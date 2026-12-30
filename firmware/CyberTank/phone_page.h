static const char mobile[] PROGMEM=R"TANKPAGE(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#f2f8fa"><title>游屿 · 工位遥控</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
[hidden]{display:none!important}
:root{--ink:#10334a;--deep:#07445d;--teal:#006f76;--foam:#91f0d6;--line:#dce9ec;--floor:env(safe-area-inset-bottom,0px)}
body{font:16px/1.5 "PingFang SC","Microsoft YaHei UI",system-ui,sans-serif;background:#f2f8fa;margin:0;color:var(--ink)}
body,nav,footer{max-width:510px;margin-inline:auto}
body{padding:env(safe-area-inset-top,0px) 16px calc(140px + var(--floor))}
header,.line,.row,.buttons,nav,footer,button,.brand,.hint{display:flex;align-items:center}
header,.line,.row{justify-content:space-between;gap:10px}
header{height:68px}
.brand{gap:9px;font-size:23px;font-weight:800;letter-spacing:2px}
.brand svg{width:36px;height:32px}
svg{width:21px;height:21px;fill:none;stroke:currentColor;stroke-linecap:round;stroke-linejoin:round;stroke-width:1.8;flex-shrink:0}
h1,h2,p{margin:0}h1{font-size:23px;line-height:1.4;margin:6px 0 16px}h2{font-size:17px;margin:20px 0 9px}
p,.note{color:#516d7e;font-size:14px}p{line-height:1.7}
input,select,button{font:inherit;color:inherit;min-width:0;touch-action:manipulation}
button,select{cursor:pointer}button{border:0;background:none;min-height:44px;justify-content:center;gap:6px;padding:0;font-weight:600;transition:transform .14s}
button:active{transform:scale(.96)}button:disabled{opacity:.46;cursor:default}
:focus-visible{outline:3px solid #fc9d51;outline-offset:2px}
#status{font-size:13px;color:var(--teal);font-weight:600;display:flex;gap:6px;align-items:center}
#status:before{content:"";background:#009d81;width:8px;height:8px;border-radius:50%;box-shadow:0 0 0 4px #009d8118;margin-right:3px}
body.away #status{color:#a04527}body.away #status:before{background:currentColor;box-shadow:none}
#lost{background:#ffefdc;color:#7f3c20;font-size:14px;border-radius:12px;padding:12px 14px;margin-bottom:14px}
#retry{min-width:68px;color:#843714;text-decoration:underline}
#pad,.pond{position:relative;overflow:hidden;isolation:isolate;color:white;background:var(--deep);border-radius:24px}
#pad{height:clamp(198px,56vw,256px);touch-action:none;user-select:none;-webkit-user-select:none;cursor:crosshair;-webkit-touch-callout:none}
#water{width:100%;height:100%;display:block;image-rendering:pixelated;position:absolute;inset:0;z-index:-1}
#pad *{pointer-events:none}#pad .line{padding:15px 18px 28px;background:linear-gradient(#052d49ac,transparent)}
#sky{font-size:19px;font-weight:650;letter-spacing:1px}
#tide{font-size:13px;display:flex;gap:5px;align-items:center;font-weight:500}
#tide i{width:12px;height:12px;border:1.5px solid #cff6ff;border-radius:50%;background:#07445d40}
#tide i.got{background:radial-gradient(circle at 35% 30%,white 10%,#9bf3e1 70%);box-shadow:0 0 8px #83faca}
.hint{position:absolute;bottom:0;left:0;right:0;justify-content:center;gap:6px;font-size:13px;background:linear-gradient(transparent,#052c45c9);padding:27px 0 13px;color:#ecfffa}
.hint svg{width:17px;height:17px}
#orb{position:absolute;width:21px;height:21px;border:2px solid white;background:#9efce6aa;border-radius:50%;box-shadow:0 0 25px #7fffea;transform:translate(-50%,-50%)}
#pad:has(#orb:not([hidden])) .hint{opacity:0}
#pad.fed:after{content:"";position:absolute;left:49%;top:12%;width:6px;height:6px;background:#ffd386;box-shadow:-18px 12px #ff985e,9px 20px #ffc379,22px 4px #ff985e,-9px -4px #ffaf61;border-radius:3px;animation:feed 1s ease-out forwards}
@keyframes feed{to{transform:translateY(94px);opacity:0}}
.buttons{gap:10px;margin:12px 0}
.buttons button,.primary,.ghost{min-height:50px;border-radius:15px;padding:0 12px;flex:1}
.primary{background:var(--teal);color:white;font-weight:650}
.ghost{background:#dfeff0;color:#085861}.buttons .primary{flex:1.35}
.sheet{background:white;border-radius:18px;padding:0 16px}
.row{min-height:55px;position:relative;gap:12px}
.row+.row{border-top:1px solid var(--line)}
.row>span:first-child,.row>label{font-size:15px;flex-shrink:0}
.row select{appearance:none;-webkit-appearance:none;border:none;background:transparent;padding:0 24px 0 4px;text-align:right;text-align-last:right;height:47px;flex:1;color:var(--teal);font-size:16px}
.pick:after{content:"";position:absolute;right:4px;width:7px;height:7px;border-right:2px solid #7296a3;border-bottom:2px solid #7296a3;transform:rotate(45deg) translateY(-2px);pointer-events:none}
#counter button{width:42px;color:var(--teal);font-size:22px}
#counter{gap:0;background:#f2f8fa;border-radius:14px}
#fish{padding:0;text-align-last:center;min-width:51px;height:42px;font-weight:650;color:var(--ink)}
.switch{appearance:none;-webkit-appearance:none;width:48px;height:28px;border-radius:18px;background:#c1cfd5;position:relative;cursor:pointer;margin:0}
.switch:checked{background:var(--teal)}.switch:after{content:"";position:absolute;left:3px;top:3px;width:22px;height:22px;background:#fff;border-radius:50%;transition:transform .15s}
.switch:checked:after{transform:translateX(20px)}
nav,footer,#msg{position:fixed;left:0;right:0;z-index:3}
nav{bottom:0;background:white;border-top:1px solid var(--line);padding:5px 8px calc(5px + var(--floor))}
nav button{flex:1;color:#5a7482;flex-direction:column;gap:3px;font-size:12px;height:56px}
nav button svg{width:24px;height:24px}nav button[aria-current]{color:var(--teal)}
nav button[aria-current] svg{fill:#b1f0df;stroke-width:2}
footer{bottom:calc(66px + var(--floor));padding:0 12px 6px;background:linear-gradient(transparent,#f2f8fa 42%)}
footer button{width:100%;font-size:14px;justify-content:space-between;background:#d3f4e9;border-radius:14px;padding:0 16px;color:#145249}
footer b,#clock{font-variant-numeric:tabular-nums}
#msg{pointer-events:none;text-align:center;bottom:calc(127px + var(--floor));margin:auto;width:fit-content;max-width:90%;padding:10px 18px;border-radius:18px;background:#10334af5;color:white;font-size:14px}
#msg:empty{display:none}
#modes{display:grid;grid-template-columns:1fr 1fr;gap:10px}
#modes button{min-height:64px;border-radius:15px;justify-content:flex-start;background:white;padding:0 13px;gap:10px;font-size:15px}
#modes svg{width:25px;height:25px;color:var(--teal)}
#modes button[aria-pressed=true]{background:var(--deep);color:white}
#modes [aria-pressed=true] svg{color:var(--foam)}
input[type=text]{width:100%;padding:12px;border:1px solid var(--line);border-radius:12px;margin-top:14px;background:#f2f8fa}
.wide{width:100%;margin:12px 0}.pond{text-align:center;padding:21px 12px;background:linear-gradient(158deg,#105053,#063344)}
#clock{font:600 clamp(55px,15vw,74px)/1.15 ui-rounded,"Segoe UI",sans-serif;letter-spacing:1px}
#garden{width:100%;height:116px;display:block;margin:6px auto;image-rendering:pixelated}
.pond p{color:#bcf6e4}.danger{color:#953f2a;width:100%}
#prefs .sheet{margin-bottom:9px}.txt{color:var(--teal);font-size:15px}
@media(max-width:355px){body{padding-inline:11px}.sheet{padding:0 12px}#modes button{gap:6px;padding:0 9px;font-size:14px}.buttons button{font-size:15px;padding:0 7px}}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}#pad.fed:after{display:none}}
</style></head>
<body class="away">
<header><div class="brand"><svg viewBox="0 0 40 32" aria-hidden="true"><path fill="#007578" stroke="none" d="M1 6q8 1 11 5C21 0 32 3 39 14Q28 31 12 20Q9 24 1 26Q7 16 1 6"/><path d="M10 18q6 0 10-5t13-2" stroke="#91f0d6" stroke-width="3"/><circle cx="29" cy="16" r="2" fill="white" stroke="none"/></svg>游屿</div><div id="status" role="status">连接中</div></header>
<aside id="lost" class="line" hidden><span>连接中断，请确认手机仍连着 Youyu-Desk。热点已关闭时，在鱼缸启动后长按 BOOT 2 秒重新扫码。</span><button id="retry">重试</button></aside>
<main hidden>
<section id="bay">
<div id="pad" aria-label="拖动光点引鱼">
<canvas id="water" width="200" height="112" aria-hidden="true"></canvas>
<div class="line"><span id="sky">潮汐海湾</span><span id="tide"></span></div>
<div class="hint"><svg viewBox="0 0 24 24"><path d="M8 12V5a2 2 0 0 1 4 0v7-3q2-2 4 0l4 2v6l-3 5H9l-6-9q1-3 5 0Z"/></svg>按住拖动，带鱼群游动</div><i id="orb" hidden></i>
</div>
<div class="buttons"><button class="primary" id="feed"><svg viewBox="0 0 24 24"><path d="m5 14 8-8 5 5-8 8H5Zm9-10 1-1 6 6-1 1M3 19h.1M6 22h.1M2 15h.1"/></svg>一键投喂</button><button class="ghost" id="tour">演示 36 秒</button></div>
<h2>鱼缸布置</h2>
<div class="sheet">
<div class="row"><label for="fish">鱼的数量</label><div id="counter" class="line"><button id="minus" aria-label="减少一条鱼">−</button><select id="fish"><option>1 条</option><option>2 条</option><option>3 条</option><option>4 条</option><option>5 条</option></select><button id="plus" aria-label="增加一条鱼">＋</button></div></div>
<label class="row pick"><span>鱼群画风</span><select id="style"><option>经典小丑</option><option>花锦鲤</option><option>流纱斗鱼</option><option>团子河豚</option><option>霓虹灯鱼</option><option>混养</option></select></label>
<label class="row pick"><span>海底居民</span><select id="bottom"><option>空海床</option><option>小螃蟹</option><option>海星</option><option>小章鱼</option><option>管海绵</option><option>四种同住</option></select></label>
<label class="row pick"><span>海洋环境</span><select id="sea"><option>原景</option><option>晴礁</option><option>晚霞</option><option>月海</option><option>随时间</option></select></label>
<label class="row"><span>显示自绘鱼</span><input type="checkbox" class="switch" id="art"></label>
</div>
<p style="margin:11px 4px">吃到三批饲料，水母就会来做客。</p>
</section>
<section id="scenes" hidden><h1>切换场景</h1><div id="modes"></div>
<button class="primary wide" id="act">互动</button>
<div id="shred" hidden><h2>烦恼粉碎机</h2><div class="sheet">
<input type="text" id="word" maxlength="6" autocomplete="off" aria-label="想送走的烦恼" placeholder="写下最多六个字，留空送走乌云">
<label class="row pick"><span>送走方式</span><select id="effect"><option>烟花爆破</option><option>小鱼吃掉</option><option>黑洞吞噬</option><option>随风消散</option><option>气泡带走</option></select></label></div>
<button class="primary wide" id="send">送走烦恼</button><p>文字会转成像素图显示在鱼缸上，发送后清空。</p></div>
<div id="climate" hidden><h2>方寸天气</h2><div class="sheet"><label class="row pick"><span>选择风景</span><select id="wind"><option>细雨</option><option>飞雪</option><option>樱花</option><option>萤火</option><option>落叶</option><option>海滩</option><option>星空</option></select></label></div><button class="primary wide" id="show">切换风景</button></div>
<p id="about"></p>
</section>
<section id="focus" hidden><h1>植物番茄钟</h1>
<div class="pond"><p id="phase">准备专注</p><div id="clock">25:00</div><canvas id="garden" width="200" height="68" aria-hidden="true"></canvas><p id="flowers">今天开了 0 朵花</p></div>
<div class="buttons"><button class="primary" id="start">专注 25 分钟</button><button id="trial" class="ghost">30 秒试种</button><button class="primary" id="hold" hidden>暂停</button><button id="see" class="ghost" hidden>屏幕看花</button></div>
<p>专注 25 分钟后休息 5 分钟。换场景仍继续计时，试种不计入开花数。</p><button class="danger" id="reset" hidden>重置计时</button>
</section>
<section id="prefs" hidden><h1>设置</h1>
<h2>时间</h2><div class="sheet"><div class="row"><span id="synced">等待手机校时</span><button class="txt" id="sync">同步时间</button></div></div><p>打开遥控页和恢复连接时，自动同步手机本地时间。</p>
<h2>刷新速度</h2><div class="sheet"><label class="row"><span>空闲时保持约 12 帧</span><input type="checkbox" id="eco" class="switch"></label></div><p id="energy"></p>
<h2>连接鱼缸</h2><div class="sheet"><div class="row"><span>无线网络</span><b>Youyu-Desk</b></div><div class="row"><span>遥控网址</span><span>192.168.4.1</span></div></div>
<p>30 分钟无操作，热点自动关闭。鱼缸开机后长按 BOOT 2 秒可重新配对。扫码页短按隐藏，长按 2 秒关闭热点。</p>
</section></main>
<output id="msg" role="status"></output>
<footer hidden><button id="mini"><span></span><b></b></button></footer>
<nav aria-label="遥控功能" hidden></nav>
<script>
const el=id=>document.getElementById(id);
const names=['鱼缸','时钟','烟花','盆栽','摸鱼','粉碎机','番茄钟','天气'];
const icons=[
'M6 12Q14 1 22 12Q14 23 6 12L2 8V16ZM16 11h.4',
'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 2',
'M12 9V2m3 8 5-5m-3 8h5M9 10 4 5m3 8H2m10 0v8m-4-5-3 3m11-3 3 3',
'M12 14V9Q4 10 4 3q8 0 8 6M12 12q0-7 9-7 0 7-9 7M5 15h14l-2 6H7Z',
'M2 8q3-3 6 0t6 0 6 0M3 14q3-3 6 0t6 0 6 0M5 20q3-3 6 0t6 0',
'M7 14a5 5 0 1 1 1-10q8-2 9 4a4 4 0 1 1 0 7M8 18l-2 3m7-5-2 3m6-1-2 3',
'M21 13a9 9 0 1 1-18 0 9 9 0 0 1 18 0M9 1h6M12 1v3m0 9 4-4',
'M8 13a5 5 0 1 1 6-5M5 3l-2-2m7 1V1M3 8H1m7 13a4 4 0 1 1 1-8q4-7 9 1a3.5 3.5 0 0 1 0 7Z',
'M3 4h7v6H3zm11 0h7v6h-7zM3 14h7v6H3zm11 0h7v6h-7z',
'M4 7h5m5 0h6M4 17h8m5 0h3M14 7a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0m3 10a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0'];
const tabs=['bay','scenes','focus','prefs'];
let page=-1,data=null,online=false,pending=false,queued=null,failures=0,nextPoll=0;
let timerAt=0,toastTimer,windDirty=false,padId=null,guideCmd='',lastGuide=0;
function toast(t){clearTimeout(toastTimer);el('msg').textContent=t;toastTimer=setTimeout(()=>el('msg').textContent='',2300)}
function tab(i){
 if(page===i)return;
 if(page===0)finish();
 page=i;
 tabs.forEach((id,k)=>{
  el(id).hidden=k!==i;
  const b=document.querySelector('nav').children[k];
  if(k===i)b.setAttribute('aria-current','page');else b.removeAttribute('aria-current');
 });
 el('msg').textContent='';
 timer();
 window.scrollTo(0,0);
}
function add(parent,name,icon,fn){
 const b=document.createElement('button');
 b.innerHTML='<svg aria-hidden="true" viewBox="0 0 24 24"><path d="'+icons[icon]+'"/></svg>'+name;
 b.onclick=fn;parent.appendChild(b);
}
const sceneHelp=['','切换显示日期和秒数。','点一下，给自己放一束烟花。','给小树浇水，看它慢慢长大。','水草午睡、追尾、吹爱心，三幕轮播。','','',''];
names.forEach((name,i)=>add(el('modes'),name,i,()=>send('scene '+(i+1),false,()=>{
 if(i===0)tab(0);if(i===6)tab(2);
})));
['鱼缸','场景','专注','设置'].forEach((s,i)=>add(document.querySelector('nav'),s,[0,8,6,9][i],()=>{
 if(!i && (!data||data[0]!==0))send('scene 1',false,()=>tab(0));else tab(i);
}));
const footer=document.querySelector('footer'),mmss=n=>[Math.floor(n/60),n%60].map(n=>String(n).padStart(2,'0')).join(':');
function timer(){
 if(!data)return;
 const [,phase,sec,flowers,,quick]=data,running=phase===1||phase===3;
 const left=Math.max(0,sec-(running&&online?Math.floor((performance.now()-timerAt)/1000):0));
 const title=(quick?'试种 · ':'')+['准备专注','专注中','已暂停','休息中','休息暂停','已完成'][phase];
 el('phase').textContent=title;el('clock').textContent=mmss(left);
 el('flowers').textContent='今天开了 '+flowers+' 朵花';
 const active=phase>0&&phase<5;
 footer.hidden=!active||page===2||!online;
 el('mini').firstElementChild.textContent=title;el('mini').lastElementChild.textContent=mmss(left);
 el('hold').textContent=running?'暂停':'继续';
 for(const id of ['hold','see','reset'])el(id).hidden=!active;
 for(const id of ['start','trial'])el(id).hidden=active;
 if(page===2)plant(phase>=3?1:1-left/(quick?25:1500));
}
function render(d){
 const previous=data, [scene,,,,weather,,fish,style,bottom,art,sea,pearls,jelly,tour,light,eco,idle,clock]=d;
 if(!previous||previous[1]!==d[1]||previous[2]!==d[2]||!online)timerAt=performance.now();
 data=d;
 if(page<0){
  tab(scene===0?0:scene===6?2:1);
  document.querySelector('main').hidden=false;document.querySelector('nav').hidden=false;
 }
 if(page===0 && scene!==0)tab(1);
 el('sky').textContent=['原景','晴礁','晚霞','月海'][light];
 el('tide').innerHTML=tour>=0?'演示中':jelly?'水母来访':'珍珠 '+[0,1,2].map(i=>'<i class="'+(i<pearls?'got':'')+'"></i>').join('');
 el('tide').setAttribute('aria-label',jelly?'水母来访':'珍珠 '+pearls+' 颗');
 el('tour').textContent=tour>=0?'退出演示':'演示 36 秒';
 for(const [id,index] of [['fish',fish-1],['style',style],['bottom',bottom],['sea',sea]])
   if(!queued)el(id).selectedIndex=index;
 el('minus').disabled=fish<=1;el('plus').disabled=fish>=5;
 if(!queued){el('art').checked=!!art;el('eco').checked=!!eco}
 el('energy').textContent=eco?(idle?'空闲中，动画目标约 12 帧/秒。':'1 分钟无操作后，动画仍以约 12 帧/秒为目标。'):'空闲时保持正常刷新速度。';
 el('synced').textContent=clock?'时间已同步':'等待手机校时';
 if(!windDirty)el('wind').selectedIndex=weather;
 [...el('modes').children].forEach((b,i)=>b.setAttribute('aria-pressed',String(i===scene)));
 el('shred').hidden=scene!==5;el('climate').hidden=scene!==7;
 el('act').hidden=scene===5||scene===7;
 el('act').textContent=['进入鱼缸','切换时钟详情','放烟花','浇水','下一幕','','查看专注',''][scene];
 el('about').textContent=sceneHelp[scene];
 timer();ocean();
}
function connection(ok){
 online=ok;document.body.classList.toggle('away',!ok);
 el('lost').hidden=ok;el('status').textContent=ok?'已连接':'正在重连';
 if(!ok){guideCmd='';queued=null;finish();windDirty=false;footer.hidden=true}
 document.querySelector('main').inert=!ok;
 document.querySelector('nav').inert=!ok;
 if(!ok)window.scrollTo(0,0);
}
const timeCmd=()=>{const d=new Date();return 'time '+new Date(+d-d.getTimezoneOffset()*60000).toISOString().slice(0,19).replace('T',' ')};
async function send(cmd='',auto=false,done=null){
 if(cmd && !online){toast('请先连上鱼缸');return}
 if(pending){
  if(cmd && !cmd.startsWith('lure ')){
    if(!queued)queued=[cmd,auto,done,data[0]];else toast('正在同步，请稍后再试');
  }
  return;
 }
 pending=true;
 const ac=new AbortController(),alarm=setTimeout(()=>ac.abort(),4500);
 const first=!online;
 try{
  const headers={'X-Tank':'local','Content-Type':'text/plain'};
  if(auto)headers['X-Tank-Auto']='1';
  const r=await fetch('/tank',{method:'POST',headers,body:cmd,signal:ac.signal,cache:'no-store'});
  if(r.status===409){toast('设备暂时无法执行，请检查当前场景或计时状态');queued=null;nextPoll=0;return}
  if(!r.ok)throw Error();
  const d=await r.json();
  if(!Array.isArray(d)||d.length<18||!d.every(Number.isFinite))throw Error();
  failures=0;nextPoll=Date.now()+((d[1]===1||d[1]===3||d[13]>=0||d[12])?2200:4000);
  connection(true);render(d);
  if(first)queued=[timeCmd(),true,null];
  if(done)done();
  if(cmd.startsWith('time ')&&!auto)toast('已同步手机时间');
 }catch(e){
  connection(false);nextPoll=Date.now()+Math.min(12000,1000*2**Math.min(failures++,4));
  if(cmd&&!auto)toast('没收到确认，重连后请核对状态');
 }finally{
  clearTimeout(alarm);pending=false;
  const job=queued;queued=null;
  if(job && online){
   if(job[0]==='act' && job[3]!==data[0])toast('场景已切换，请重新操作');
   else send(...job);
  }
 }
}
el('retry').onclick=()=>send();
el('sync').onclick=()=>send(timeCmd());
el('mini').onclick=()=>tab(2);
el('hold').onclick=()=>send([2,4].includes(data[1])?'focus resume':'focus pause');
el('reset').onclick=()=>{if(confirm('结束这轮计时并重置吗？'))send('focus reset')};
el('act').onclick=()=>{const i=data[0];if(!i||i===6)tab(i?2:0);else send('act')};
el('feed').onclick=()=>send('act',false,()=>{
 const pad=el('pad');pad.classList.remove('fed');void pad.offsetWidth;pad.classList.add('fed');toast('已投喂');
});
el('wind').onchange=()=>windDirty=true;
el('show').onclick=()=>send('weather '+(el('wind').selectedIndex+1),false,()=>{windDirty=false;toast('已切换风景')});
for(const [id,cmd] of [['start','focus start'],['trial','focus demo'],['see','scene 7']])el(id).onclick=()=>send(cmd);
for(const id of ['fish','style','bottom','sea'])el(id).onchange=()=>send(id+' '+(el(id).selectedIndex+(id==='fish'?1:0)));
for(const id of ['art','eco'])el(id).onchange=()=>send(id+(el(id).checked?' on':' off'));
for(const [id,delta] of [['minus',-1],['plus',1]])el(id).onclick=()=>send('fish '+(data[6]+delta));
el('tour').onclick=()=>send(data[13]>=0?'tour off':'tour on');
el('send').onclick=()=>{
 const p=document.createElement('canvas');p.width=96;p.height=20;
 const pen=p.getContext('2d');pen.font='bold 16px sans-serif';pen.textAlign='center';pen.textBaseline='middle';
 const word=el('word').value;
 pen.fillText(word.trim().slice(0,6),48,10,95);
 const pixels=pen.getImageData(0,0,96,20).data,mask=new Uint8Array(240);
 for(let i=0;i<1920;i++)if(pixels[i*4+3]>80)mask[i>>3]|=1<<(i&7);
 p.width=0;
 send('ink '+el('effect').selectedIndex+' '+Array.from(mask,n=>n.toString(16).padStart(2,'0')).join(''),false,()=>{
   if(el('word').value===word)el('word').value='';toast('已送走烦恼');
 });
};
function point(e){
 if(e.pointerId!==padId)return;
 const r=el('pad').getBoundingClientRect(),clamp=n=>Math.max(0,Math.min(1,n));
 const u=clamp((e.clientX-r.left)/r.width),v=clamp((e.clientY-r.top)/r.height);
 const digit=n=>String(Math.round(n*239)).padStart(3,'0');
 guideCmd='lure '+digit(u)+' '+digit(v);
 el('orb').style.left=u*100+'%';el('orb').style.top=v*100+'%';
}
el('pad').onpointerdown=e=>{
 if(padId!==null||!online||e.button!==0)return;
 padId=e.pointerId;el('pad').setPointerCapture(padId);
 el('orb').hidden=false;point(e);pump();
};
el('pad').onpointermove=point;
function finish(e){
 if(padId===null || (e && e.pointerId!=null && e.pointerId!==padId))return;
 padId=null;el('orb').hidden=true;guideCmd=online?'lure off':'';pump();
}
el('pad').onpointerup=el('pad').onpointercancel=el('pad').onlostpointercapture=finish;
window.addEventListener('blur',finish);
function pump(){
 if(pending||document.hidden)return;
 if(guideCmd && online){
  if(padId!==null && performance.now()-lastGuide<96)return;
  const cmd=guideCmd;if(padId===null)guideCmd='';
  lastGuide=performance.now();send(cmd);
 }else if(Date.now()>=nextPoll)send();
}
document.addEventListener('visibilitychange',()=>{
 if(document.hidden){finish();guideCmd=''}else {nextPoll=0;pump()}
});
window.addEventListener('online',()=>{nextPoll=0;pump()});
// Low-resolution water, sand, fan coral and fish are drawn locally, offline.
function ocean(){
 const c=el('water').getContext('2d');
 const [,,,,,,count,theme,,,,,,,light]=data||[0,0,0,0,0,0,3,0,1,0,4,0,0,-1,1];
 const [top,mid,deep]=[['#124659','#052b47','#03192b'],['#1fbdbf','#087596','#063557'],['#ee956d','#855178','#292b54'],['#305388','#183861','#081c39']][light];
 const g=c.createLinearGradient(0,0,0,112);
 g.addColorStop(0,top);g.addColorStop(.57,mid);g.addColorStop(1,deep);
 const box=(x,y,w,h,a)=>{c.fillStyle=a;c.fillRect(Math.round(x),Math.round(y),w,h)};
 box(0,0,200,112,g);
 for(let i=0;i<110;i++)box((i*47)%206,i*i*3%29,2+i%11,1,'#d0ffff25');
 for(let y=0;y<90;y++){
  for(const [x,w] of [[53,23],[81,7],[94,4],[140,12],[157,24]])box(x-y*.67,y,w+Math.floor(y/8),1,'rgba(199,255,245,'+(.105-y*.0011)+')');
 }
 for(let i=0;i<48;i++){
  const x=(i*67)%195,y=(i*i*23)%73+9;
  box(x,y,1,1,'#cffdf8a1');
  if(i%9===1){box(x-1,y-2,3,1,'#c0fbf799');box(x-1,y+2,3,1,'#c0fbf766');box(x-2,y-1,1,3,'#c0fbf799');box(x+2,y-1,1,3,'#c0fbf766')}
 }
 for(let x=0;x<200;x+=3){
  let y=92-20*(Math.abs(100-x)/100)**3+Math.sin(x*.143)*3;
  box(x,y,3,40,'#09395799');box(x,y+10+Math.sin(x*.2)*4,3,42,deep);
 }
 for(let i=0;i<24;i++){
  const x=i%2?i*1.85:200-i*1.7,h=10+(i*17)%37;
  for(let j=0;j<h;j+=2)box(x+Math.sin(j*.13+i)*3,100-j,3,3,['#179897','#086675','#32b799'][i%3]);
 }
 function fan(x,y,h,s){
  for(let i=0;i<h;i+=2){
   const u=x+s*Math.round(i/9);
   box(u,y-i,3,3,'#f58a69');
   if(i%8===0){let d=i%16?1:-1;box(u+(d<0?-6:1),y-i,8,3,'#f58a69');box(u+6*d,y-i-6,3,7,'#ffb380')}
  }
 }
 fan(18,99,26,1);fan(181,103,32,-1);fan(165,110,20,1);
 for(let i=0;i<22;i++)box(i*11%200,99+i*7%11,7+i%7,7,'#072d48');
 const designs=[
 ['     oooo','   ooorrrwo','o rwworrwwro','rorwwrrrwwrkro','orowworrrwrrro','o rwworrwwrr','   rroooor','     oww'],
 ['     r  w','w   wrrwwww',' wrwrwwwrrww','  wwwrwwwwrkw',' wrwwwwrorwww','w   orwwwrr','   ww   o'],
 [' oooo  oo','owwoororoo',' orroorrooro','oorrroroorkwo',' orrroooorrr','owororroro',' oooo  oo'],
 ['      rooo','    ooooroo','   ororowwwo',' o oooowkkwo','oorororwkkwro',' o oowwwwwww','    wwwwwww','     o   o'],
 ['       o','oo   ooow',' owwooooroo','  wwwwwwwwkw',' orrrrrroorr','oo    orro']];
 const colors=[['#ff8436','#ffd574'],['#f55442','#ffb668'],['#d95bba','#68ddff'],['#edaa22','#ffe371'],['#ff6178','#24e4e9']];
 const pos=[[87,52,3,1],[143,32,2,-1],[125,68,2,-1],[38,32,2,1],[54,74,2,1]];
 for(let i=0;i<count;i++){
  const [x,y,s,direction]=pos[i],shape=theme===5?(i+1)%5:theme;
  const [r,o]=colors[shape],palette={r,o,w:'#fff9e8',k:'#102944'};
  designs[shape].forEach((row,v)=>[...row].forEach((p,u)=>{
   if(palette[p])box(x+(u-6)*direction*s,y+(v-4)*s,s,s,palette[p]);
  }));
 }
}
function plant(p){
 const c=el('garden').getContext('2d');
 c.clearRect(0,0,200,68);
 function fill(x,y,w,h,color){c.fillStyle=color;c.fillRect(x,y,w,h)}
 for(let i=0;i<36;i++)fill(i*53%196,i*i*13%51,1,1,'#61b3a9');
 fill(60,59,80,2,'#206764');fill(76,56,48,3,'#529a7e');
 const h=14+Math.round(25*p);
 fill(99,56-h,3,h,'#88de89');
 for(let i=0;i<=Math.round(p*3)+1;i++){
  const d=i%2?1:-1;
  for(let x=0;x<15;x++){
   const y=51-(h-5)*i/(Math.round(p*3)+1)-x*.6;
   const w=Math.min(x,14-x,4);
   fill(100+x*d*2,Math.round(y)-w,2,2*w+1,i%2?'#65deaa':'#c5ed75');
  }
 }
 if(p>=1){for(const [x,y] of [[-7,0],[7,0],[0,-6],[0,6]])fill(96+x,13+y,9,8,'#ff9d8a');fill(97,14,7,6,'#ffe198')}
}
ocean();send();setInterval(pump,55);setInterval(timer,450);
</script></body></html>)TANKPAGE";
