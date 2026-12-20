#pragma once
// ================= 网页控制台前端页面（内嵌在固件 PROGMEM 中） =================
// 企业简洁风（Corporate Clean）：浅灰蓝画布、白色卡片、单一企业蓝主色，
// 手机 / 电脑浏览器均可使用；界面不使用图标（文字按钮）。
// 所有控件修改后自动调用 /api/settings 保存到设备闪存。

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>赛博鱼缸控制台</title>
<style>
:root{
  --blue:#1e40af; --blue-dark:#1e3a8a; --action:#3b82f6; --slate:#64748b;
  --green:#10b981; --violet:#c559f0;
  --bg:#f8fafc; --card:#ffffff; --text:#0f172a; --text2:#334155;
  --border:#e5e7eb; --border2:#d1d5db;
  --sh1:0 1px 2px rgba(15,23,42,.06); --sh2:0 4px 12px rgba(15,23,42,.08);
  --r-card:12px; --r-btn:8px;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--text);
  font-family:'Inter',ui-sans-serif,system-ui,-apple-system,'Segoe UI',Roboto,'Microsoft YaHei','PingFang SC',sans-serif;
  font-size:14px;line-height:1.6;-webkit-font-smoothing:antialiased}
button,input{font-family:inherit}
:focus-visible{outline:2px solid var(--action);outline-offset:2px}
.topbar{background:#fff;border-bottom:1px solid var(--border)}
.topbar .inner{max-width:1120px;margin:0 auto;padding:14px 16px;display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px 16px}
h1{margin:0;font-size:18px;font-weight:600;letter-spacing:-.01em;color:var(--text)}
.author{font-size:12px;font-weight:500;color:var(--slate);margin-left:10px;letter-spacing:0}
.sub{color:var(--slate);font-size:12px;margin-top:2px}
.pills{display:flex;flex-wrap:wrap;gap:8px}
.pill{display:inline-flex;align-items:center;gap:6px;font-size:12px;font-weight:500;line-height:1.4;
  padding:4px 10px;border-radius:999px;background:#eff6ff;color:var(--blue);
  white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:100%}
.pill::before{content:"";width:6px;height:6px;border-radius:50%;background:currentColor;flex:none}
.pill.ok{background:#ecfdf5;color:#047857}
.pill.warn{background:#fff;border:1px solid #fcd34d;color:#b45309}
.pill.bad{background:#fef2f2;color:#b91c1c}
main{max-width:1120px;margin:0 auto;padding:24px 16px 48px;display:grid;grid-template-columns:1fr;gap:24px}
@media(min-width:820px){main{grid-template-columns:1fr 1fr}main .wide{grid-column:1/-1}}
.card{background:var(--card);border:1px solid var(--border);border-radius:var(--r-card);padding:24px;
  box-shadow:var(--sh1);transition:box-shadow .15s ease-out,transform .15s ease-out}
.card:hover{box-shadow:var(--sh2);transform:translateY(-2px)}
h2{font-size:20px;font-weight:600;line-height:1.4;margin:0 0 16px;letter-spacing:-.01em;color:var(--text)}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:12px 0}
.row label:not(.switch){color:var(--text2);font-size:14px;font-weight:500;flex:1;min-width:96px}
.val{min-width:46px;text-align:right;color:var(--blue);font-weight:600;font-variant-numeric:tabular-nums}
input[type=range]{-webkit-appearance:none;appearance:none;flex:1.2;min-width:0;height:6px;border-radius:999px;outline:none;
  background:linear-gradient(90deg,var(--blue) 0%,var(--blue) var(--p,50%),#e2e8f0 var(--p,50%),#e2e8f0 100%)}
input[type=range]:focus-visible{outline:2px solid var(--action);outline-offset:6px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:18px;height:18px;border-radius:50%;
  background:#fff;border:2px solid var(--blue);box-shadow:var(--sh1);cursor:pointer;
  transition:transform .15s ease-out,box-shadow .15s ease-out}
input[type=range]::-webkit-slider-thumb:hover{transform:scale(1.08);box-shadow:var(--sh2)}
input[type=range]::-moz-range-thumb{width:18px;height:18px;border-radius:50%;background:#fff;
  border:2px solid var(--blue);box-shadow:var(--sh1);cursor:pointer}
.seg{display:flex;flex-wrap:wrap;gap:8px}
.seg button{flex:1;min-width:58px;padding:8px 12px;border-radius:var(--r-btn);border:1px solid var(--border2);
  background:#fff;color:var(--text2);font-size:14px;font-weight:500;line-height:1.4;cursor:pointer;box-shadow:var(--sh1);
  transition:background .15s ease-out,border-color .15s ease-out,color .15s ease-out,transform .15s ease-out,box-shadow .15s ease-out}
.seg button:hover{border-color:#94a3b8;transform:translateY(-2px);box-shadow:var(--sh2)}
.seg button:active{transform:scale(.98)}
.seg button.on{background:var(--blue);border-color:var(--blue);color:#fff}
.seg button.on:hover{background:var(--blue-dark);border-color:var(--blue-dark)}
.btn{padding:8px 16px;border-radius:var(--r-btn);border:1px solid var(--border2);background:#fff;color:var(--text2);
  font-size:14px;font-weight:500;line-height:1.4;cursor:pointer;box-shadow:var(--sh1);
  transition:background .15s ease-out,border-color .15s ease-out,color .15s ease-out,transform .15s ease-out,box-shadow .15s ease-out}
.btn:hover{background:var(--bg);border-color:#94a3b8;transform:translateY(-2px);box-shadow:var(--sh2)}
.btn:active{transform:scale(.98)}
.btn.primary{background:var(--blue);border-color:var(--blue);color:#fff}
.btn.primary:hover{background:var(--blue-dark);border-color:var(--blue-dark)}
.btn.pink{border-color:#e9d5ff;color:#9333ea}
.btn.pink:hover{background:#faf5ff;border-color:var(--violet);color:#a21caf}
.btn.danger{border-color:#fecaca;color:#b91c1c}
.btn.danger:hover{background:#fef2f2;border-color:#f87171}
.btns{display:flex;flex-wrap:wrap;gap:8px}
.switch{position:relative;display:inline-block;width:46px;height:25px;flex:none}
.switch input{opacity:0;width:0;height:0;position:absolute}
.switch span{position:absolute;inset:0;border-radius:999px;background:#cbd5e1;transition:background .15s ease-out;cursor:pointer}
.switch span::after{content:"";position:absolute;width:19px;height:19px;border-radius:50%;left:3px;top:3px;
  background:#fff;box-shadow:0 1px 2px rgba(15,23,42,.2);transition:left .15s ease-out}
.switch input:checked + span{background:var(--blue)}
.switch input:checked + span::after{left:24px}
.switch input:focus-visible + span{outline:2px solid var(--action);outline-offset:2px}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.stat{background:var(--bg);border:1px solid var(--border);border-radius:var(--r-btn);padding:12px}
.stat .k{font-size:12px;font-weight:500;letter-spacing:.04em;color:var(--slate)}
.stat .v{font-size:20px;font-weight:600;line-height:1.25;color:var(--text);font-variant-numeric:tabular-nums;margin-top:2px}
.bar{height:6px;border-radius:999px;background:#e2e8f0;overflow:hidden;margin-top:8px}
.bar i{display:block;height:100%;width:0;background:var(--green);transition:width .2s ease-out}
.bar i.low{background:#ef4444}
.fish{display:flex;align-items:center;gap:10px;padding:8px 10px;border-radius:var(--r-btn);background:var(--bg);
  border:1px solid var(--border);font-size:13px;margin-top:8px;flex-wrap:wrap}
.fish b{color:var(--blue);min-width:44px;font-weight:600}
.fish .grow{flex:1;min-width:120px;color:var(--text2)}
.fish .mini{height:4px;border-radius:999px;background:#e2e8f0;margin-top:4px;overflow:hidden}
.fish .mini i{display:block;height:100%;background:var(--action)}
.fish .tag{font-size:12px;font-weight:500;line-height:1.4;padding:4px 10px;border-radius:999px;
  background:#eff6ff;color:var(--blue);flex:none}
.fish .tag.eat{background:#fffbeb;color:#b45309;box-shadow:inset 0 0 0 1px #fcd34d}
.hint{font-size:12px;color:var(--slate);margin-top:12px;line-height:1.65}
.pic-editor{margin-top:12px}
.pic-editor canvas{display:block;width:100%;max-width:360px;height:auto;margin:0 auto;border:1px solid var(--border2);
  border-radius:var(--r-btn);background:#000;touch-action:none;cursor:grab;box-shadow:var(--sh1)}
.pic-editor canvas:active{cursor:grabbing}
input[type=text],input[type=password]{width:100%;padding:8px 12px;border-radius:var(--r-btn);border:1px solid var(--border2);
  background:#fff;color:var(--text);font-size:14px;outline:none;transition:border-color .15s ease-out,box-shadow .15s ease-out}
input[type=text]:hover,input[type=password]:hover{border-color:#94a3b8}
input[type=text]:focus,input[type=password]:focus{border-color:var(--blue);box-shadow:0 0 0 2px #fff,0 0 0 4px var(--action)}
.field{margin-top:12px}
.field label{display:block;font-size:12px;font-weight:500;color:var(--slate);margin-bottom:6px}
#toast{position:fixed;left:50%;bottom:26px;transform:translateX(-50%) translateY(12px);opacity:0;
  background:#fff;border:1px solid var(--border);color:var(--text);padding:8px 16px;border-radius:var(--r-btn);
  font-size:14px;font-weight:500;box-shadow:var(--sh2);pointer-events:none;z-index:99;white-space:nowrap;
  transition:opacity .15s ease-out,transform .15s ease-out}
#toast.show{opacity:1;transform:translateX(-50%) translateY(0)}
footer{text-align:center;color:#94a3b8;font-size:12px;padding:0 16px 32px}
@media(max-width:600px){
  .card{padding:16px}
  h2{font-size:16px;margin-bottom:12px}
  main{gap:16px;padding:16px 12px 36px}
  .topbar .inner{padding:12px 12px}
}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style>
</head>
<body>
<div class="topbar">
  <div class="inner">
    <div class="brand">
      <h1>赛博鱼缸控制台<span class="author">作者：清风胡来</span></h1>
      <div class="sub">ESP32-C3 · 1.54 寸 240x240 · 通电自动恢复全部设置</div>
    </div>
    <div class="pills">
      <span class="pill" id="pillConn">连接中...</span>
      <span class="pill" id="pillSensor">震动传感器检测中</span>
      <span class="pill" id="pillNet">网络状态获取中</span>
    </div>
  </div>
</div>
<main>

  <section class="card wide">
    <h2>场景</h2>
    <div class="seg" id="segScene">
      <button data-v="0">鱼缸</button>
      <button data-v="1">烟花</button>
      <button data-v="2">图片</button>
    </div>
    <div class="row">
      <label>自动轮播（20 秒切换场景）</label>
      <label class="switch"><input type="checkbox" id="autoCarousel"><span></span></label>
    </div>
    <div class="hint">功能键：单击切换场景（鱼缸 → 烟花 → 图片）；双击重新开启配网热点 120 秒；长按 5 秒恢复出厂设置。</div>
  </section>

  <section class="card wide">
    <h2>图片显示</h2>
    <div class="hint" id="picState">正在检查图片...</div>
    <div class="field"><label>选择图片（任意尺寸，可拖动 / 缩放调整屏幕显示范围）</label><input type="file" id="picFile" accept="image/*"></div>
    <div id="picEditor" class="pic-editor" style="display:none">
      <canvas id="picCanvas" width="300" height="300"></canvas>
      <div class="row"><label>图片缩放</label><input type="range" id="picZoom" min="50" max="300" step="1" value="100"><span class="val" id="v_picZoom">100%</span></div>
      <div class="btns"><button class="btn" onclick="resetPicView()">重置位置与缩放</button></div>
      <div class="hint">拖动图片可移动位置，滚轮或滑块可放大缩小；蓝色框内为屏幕 240x240 的实际显示范围，框外暗色区域不会被显示。</div>
    </div>
    <div class="btns" style="margin-top:10px">
      <button class="btn primary" onclick="uploadPic()">上传并显示</button>
      <button class="btn danger" onclick="deletePic()">删除图片</button>
    </div>
    <div class="hint">图片按上方范围框裁剪并转换为 240x240 RGB565 后上传到设备闪存，静态展示；单击功能键或上方「场景」按钮可在 鱼缸 / 烟花 / 图片 之间切换。</div>
  </section>

  <section class="card">
    <h2>喂食与生长</h2>
    <div class="row"><label>每次震动投食量</label><input type="range" data-key="feedAmount" min="1" max="8" step="1"><span class="val" id="v_feedAmount">3</span></div>
    <div class="row"><label>震动灵敏度</label><input type="range" data-key="tapSensitivity" min="1" max="10" step="1"><span class="val" id="v_tapSensitivity">5</span></div>
    <div class="row"><label>生长速度</label><input type="range" data-key="growthSpeed" min="1" max="10" step="1"><span class="val" id="v_growthSpeed">5</span></div>
    <div class="row"><label>体型上限</label><input type="range" data-key="maxSize" min="1" max="10" step="1"><span class="val" id="v_maxSize">6</span></div>
    <div class="hint">轻敲一下棱镜顶部或晃动鱼缸即可投食，角度不限；觉得没反应就调高灵敏度，觉得撒太多就调低投食量。</div>
  </section>

  <section class="card">
    <h2>水质与鱼群</h2>
    <div class="row">
      <label>水质监测（约 4 天变浑）</label>
      <label class="switch"><input type="checkbox" id="waterMonitor"><span></span></label>
    </div>
    <div class="row">
      <label>自动淘汰（默认关闭）</label>
      <label class="switch"><input type="checkbox" id="autoCull"><span></span></label>
    </div>
    <div class="hint">关闭自动淘汰时鱼不会减少；开启后水质很差时才会淘汰体长最小的鱼。点下方「换水」可让水质恢复清澈。</div>
  </section>

  <section class="card">
    <h2>捕食</h2>
    <div class="row"><label>捕食概率（抢食积极程度）</label><input type="range" data-key="predationProb" min="0" max="100" step="5"><span class="val" id="v_predationProb">65%</span></div>
    <div class="row"><label>鱼的数量（初始 3~6 条）</label><input type="range" data-key="fishCount" min="3" max="6" step="1"><span class="val" id="v_fishCount">4</span></div>
    <div class="hint">ESP32-C3 无扩展内存，鱼群硬性上限 12 条（含鱼卵占位），调整鱼的数量会立即增减鱼群。</div>
  </section>

  <section class="card">
    <h2>繁殖</h2>
    <div class="row">
      <label>自动繁殖</label>
      <label class="switch"><input type="checkbox" id="autoBreed"><span></span></label>
    </div>
    <div class="row"><label>孵化时间</label><input type="range" data-key="hatchTime" min="20" max="300" step="5"><span class="val" id="v_hatchTime">60s</span></div>
    <div class="row"><label>鱼卵状态</label><span class="val" id="eggState" style="min-width:auto">-</span></div>
    <div class="btns"><button class="btn pink" onclick="act('breedNow')">立即产卵</button></div>
  </section>

  <section class="card">
    <h2>显示</h2>
    <div class="row"><label>背光亮度</label><input type="range" data-key="brightness" min="10" max="100" step="1"><span class="val" id="v_brightness">80%</span></div>
    <div class="row"><label>游动速度</label><input type="range" data-key="swimSpeed" min="1" max="10" step="1"><span class="val" id="v_swimSpeed">5</span></div>
    <div class="row"><label>画面方向</label></div>
    <div class="seg" id="segRot">
      <button data-v="0">0°</button><button data-v="90">90°</button><button data-v="180">180°</button><button data-v="270">270°</button>
    </div>
    <div class="row" style="margin-top:12px"><label>位置微调 X</label><input type="range" data-key="offsetX" min="-30" max="30" step="1"><span class="val" id="v_offsetX">0</span></div>
    <div class="row"><label>位置微调 Y</label><input type="range" data-key="offsetY" min="-30" max="30" step="1"><span class="val" id="v_offsetY">0</span></div>
    <div class="row" style="margin-top:12px"><label>水面左右轴（对应现实中的左右方向）</label></div>
    <div class="seg" id="segTiltAxis">
      <button data-v="0">X 轴</button><button data-v="1">Y 轴</button>
    </div>
    <div class="row" style="margin-top:12px">
      <label>水面倾斜方向反转</label>
      <label class="switch"><input type="checkbox" id="tiltInvert"><span></span></label>
    </div>
    <div class="hint">水面左右轴用于校准倾斜方向：选定后只有左右倾斜会带动水面，前后倾斜时水面保持不变；若左右倾斜时水面方向相反，打开「水面倾斜方向反转」即可。点方向立即生效，横放、竖放、倒装都能把画面摆正；BL 接 GPIO5 时可调光并自动记住亮度；BL 接 3.3V 则固定最亮。</div>
  </section>

  <section class="card">
    <h2>烟花特效</h2>
    <div class="seg" id="segFw">
      <button data-v="0">随机</button><button data-v="1">常规</button><button data-v="2">心形</button><button data-v="3">笑脸</button>
    </div>
    <div class="hint">常规烟花会随机混入大烟花（爆炸范围更大、下落持续更久）；随机模式在常规、心形、笑脸之间随机切换。</div>
    <div class="btns" style="margin-top:10px"><button class="btn primary" onclick="act('launchFirework')">立即发射</button></div>
  </section>

  <section class="card">
    <h2>状态</h2>
    <div class="grid2">
      <div class="stat"><div class="k">鱼的数量</div><div class="v" id="stFish">-</div></div>
      <div class="stat"><div class="k">最大体型</div><div class="v" id="stBody">-</div></div>
      <div class="stat"><div class="k">水质</div><div class="v" id="stWater">-</div><div class="bar"><i id="barWater"></i></div></div>
      <div class="stat"><div class="k">已喂食次数</div><div class="v" id="stFed">-</div></div>
    </div>
  </section>

  <section class="card">
    <h2>快捷操作</h2>
    <div class="btns">
      <button class="btn primary" onclick="act('feed')">手动喂食</button>
      <button class="btn" onclick="act('water')">换水</button>
      <button class="btn danger" onclick="resetFish()">重置鱼群</button>
      <button class="btn" onclick="location.reload()">刷新页面</button>
    </div>
    <div class="hint">手动喂食与敲击投食效果一样，按当前「每次震动投食量」撒下鱼食。</div>
  </section>

  <section class="card wide">
    <h2>鱼群盘点</h2>
    <div id="fishList"><div class="hint">暂无鱼群数据</div></div>
  </section>

  <section class="card wide">
    <h2>WiFi 配网</h2>
    <div class="grid2">
      <div class="field"><label>路由器 WiFi 名称</label><input type="text" id="wifiSsid" maxlength="32" placeholder="SSID"></div>
      <div class="field"><label>WiFi 密码</label><input type="password" id="wifiPass" maxlength="64" placeholder="密码（开放网络留空）"></div>
    </div>
    <div class="btns" style="margin-top:10px"><button class="btn primary" onclick="saveWifi()">保存并连接</button></div>
    <div class="hint" id="wifiHint">配网方法：双击功能键开启热点 CyberAquarium-XXXX（120 秒），手机连接该热点后浏览器访问 192.168.4.1。保存路由器 WiFi 后，手机和电脑可在同一局域网内通过控制台显示的设备 IP 访问。</div>
  </section>

</main>
<footer>设置自动保存到设备闪存，断电重启不丢失</footer>
<div id="toast"></div>
<script>
var st=null, dragging=null, q={}, qTimer=null, lastOk=0, dirty={};
function $(id){return document.getElementById(id);}
// 更新滑块轨道的蓝色已填充比例
function fillRange(el){
  var min=parseFloat(el.min)||0, max=parseFloat(el.max)||100, v=parseFloat(el.value)||0;
  var p=max>min?((v-min)/(max-min)*100):0;
  el.style.setProperty('--p',p+'%');
}
// 本地乐观更新：用户刚改过的项在 900ms 内不被轮询返回的旧值覆盖，避免按钮闪烁
function markDirty(key,val){
  dirty[key]={v:val,t:Date.now()+900};
  if(st) st.settings[key]=val;
}
function toast(msg){var t=$('toast');t.textContent=msg;t.className='show';clearTimeout(t._tm);t._tm=setTimeout(function(){t.className='';},1800);}
function api(path,body){
  var opt=body===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)};
  return fetch(path,opt).then(function(r){return r.json();});
}
function pill(id,text,cls){var el=$(id);el.textContent=text;el.className='pill'+(cls?' '+cls:'');}
function fmt(key,v){
  if(key==='predationProb'||key==='brightness') return v+'%';
  if(key==='hatchTime') return v+'s';
  return ''+v;
}
function queueSet(key,val){
  q[key]=val;
  markDirty(key,val);
  // 拖动滑块时合并连续修改，停顿 160ms 后再统一提交，减少闪存写入次数
  if(qTimer) clearTimeout(qTimer);
  qTimer=setTimeout(function(){
    var p=q;q={};qTimer=null;
    api('/api/settings',p).catch(function(){});
  },160);
}
function bindSliders(){
  var els=document.querySelectorAll('input[type=range][data-key]');
  for(var i=0;i<els.length;i++){
    (function(el){
      var key=el.getAttribute('data-key');
      function show(){ $('v_'+key).textContent=fmt(key,el.value); fillRange(el); }
      fillRange(el);
      el.addEventListener('pointerdown',function(){dragging=key;});
      el.addEventListener('input',function(){show();queueSet(key,parseInt(el.value,10));});
      el.addEventListener('change',function(){show();queueSet(key,parseInt(el.value,10));if(dragging===key)dragging=null;});
      el.addEventListener('pointerup',function(){if(dragging===key)dragging=null;});
      el.addEventListener('pointercancel',function(){if(dragging===key)dragging=null;});
    })(els[i]);
  }
}
function bindSwitches(){
  var ids=['autoCarousel','waterMonitor','autoCull','autoBreed','tiltInvert'];
  for(var i=0;i<ids.length;i++){
    (function(id){
      $(id).addEventListener('change',function(){
        queueSet(id,$(id).checked);
      });
    })(ids[i]);
  }
}
function bindSeg(id,key){
  var btns=$(id).querySelectorAll('button');
  for(var i=0;i<btns.length;i++){
    btns[i].addEventListener('click',function(){
      var v=parseInt(this.getAttribute('data-v'),10);
      markDirty(key,v);
      queueSet(key,v);
      markSeg(id,v);
    });
  }
}
function markSeg(id,v){
  var btns=$(id).querySelectorAll('button');
  for(var i=0;i<btns.length;i++){
    var on=parseInt(btns[i].getAttribute('data-v'),10)===v;
    btns[i].className=on?'on':'';
  }
}
function act(name,extra){
  var body={action:name};
  if(extra) for(var k in extra) body[k]=extra[k];
  api('/api/action',body).then(function(r){
    if(r&&r.msg) toast(r.msg);
    refresh();
  }).catch(function(){toast('操作失败，请检查连接');});
}
function resetFish(){
  if(confirm('确定要重置鱼群吗？当前鱼群、鱼食和鱼卵都会被清空。')) act('resetFish');
}
// 图片显示范围框编辑：预览画布 300x300，居中 240x240 蓝框即屏幕实际显示范围
var PIC_BOX=240, PIC_PAD=30, PIC_CAN=300;
var picImg=null, picBase=1, picScale=1, picX=0, picY=0, picDrag=null;
// 限制缩放范围与图片中心位置，避免图片被拖出屏幕框
function clampPicView(){
  if(!picImg) return;
  if(picScale<0.5) picScale=0.5;
  if(picScale>3) picScale=3;
  var s=picBase*picScale, w=picImg.width*s, h=picImg.height*s;
  if(picX>w/2) picX=w/2; if(picX<-w/2) picX=-w/2;
  if(picY>h/2) picY=h/2; if(picY<-h/2) picY=-h/2;
}
// 绘制预览：框内为屏幕显示内容，框外暗化显示超出部分
function drawPicPreview(){
  var c=$('picCanvas');
  if(!c||!picImg) return;
  var ctx=c.getContext('2d');
  ctx.fillStyle='#000'; ctx.fillRect(0,0,PIC_CAN,PIC_CAN);
  var s=picBase*picScale, w=picImg.width*s, h=picImg.height*s;
  var cx=PIC_PAD+PIC_BOX/2+picX, cy=PIC_PAD+PIC_BOX/2+picY;
  ctx.drawImage(picImg,cx-w/2,cy-h/2,w,h);
  // 框外半透明遮罩
  ctx.fillStyle='rgba(15,23,42,.72)';
  ctx.fillRect(0,0,PIC_CAN,PIC_PAD);
  ctx.fillRect(0,PIC_PAD+PIC_BOX,PIC_CAN,PIC_PAD);
  ctx.fillRect(0,PIC_PAD,PIC_PAD,PIC_BOX);
  ctx.fillRect(PIC_PAD+PIC_BOX,PIC_PAD,PIC_PAD,PIC_BOX);
  // 屏幕显示范围框
  ctx.strokeStyle='#3b82f6'; ctx.lineWidth=2;
  ctx.strokeRect(PIC_PAD+1,PIC_PAD+1,PIC_BOX-2,PIC_BOX-2);
  // 左上角标注
  ctx.fillStyle='rgba(255,255,255,.88)';
  ctx.font='12px sans-serif'; ctx.textAlign='left'; ctx.textBaseline='middle';
  ctx.fillText('屏幕显示范围 240×240',6,PIC_PAD/2);
}
// 设置缩放比例并同步滑块与预览
function setPicZoom(z){
  if(!picImg) return;
  picScale=z;
  clampPicView();
  var el=$('picZoom');
  el.value=Math.round(picScale*100);
  $('v_picZoom').textContent=Math.round(picScale*100)+'%';
  fillRange(el);
  drawPicPreview();
}
// 重置缩放与位置
function resetPicView(){
  if(!picImg) return;
  picScale=1; picX=0; picY=0;
  var el=$('picZoom');
  el.value=100; $('v_picZoom').textContent='100%';
  fillRange(el);
  drawPicPreview();
}
// 选择文件后解码图片并显示范围框编辑器（不自动上传）
function loadPicFile(){
  var input=$('picFile');
  if(!input.files||input.files.length===0) return;
  var file=input.files[0];
  var img=new Image();
  var url=URL.createObjectURL(file);
  img.onload=function(){
    picImg=img;
    picBase=Math.max(PIC_BOX/img.width,PIC_BOX/img.height);
    picScale=1; picX=0; picY=0;
    URL.revokeObjectURL(url);
    var el=$('picZoom');
    el.value=100; $('v_picZoom').textContent='100%';
    fillRange(el);
    $('picEditor').style.display='block';
    drawPicPreview();
  };
  img.onerror=function(){ URL.revokeObjectURL(url); toast('图片解析失败'); };
  img.src=url;
}
// 绑定图片范围框的拖动、滚轮缩放、滑块缩放与文件选择事件
function bindPicEditor(){
  var c=$('picCanvas');
  c.addEventListener('pointerdown',function(e){
    if(!picImg) return;
    picDrag={x:e.clientX,y:e.clientY,ox:picX,oy:picY};
    try{c.setPointerCapture(e.pointerId);}catch(err){}
    e.preventDefault();
  });
  c.addEventListener('pointermove',function(e){
    if(!picDrag||!picImg) return;
    var rect=c.getBoundingClientRect();
    var k=PIC_CAN/(rect.width||PIC_CAN);
    picX=picDrag.ox+(e.clientX-picDrag.x)*k;
    picY=picDrag.oy+(e.clientY-picDrag.y)*k;
    clampPicView();
    drawPicPreview();
  });
  function endDrag(){ picDrag=null; }
  c.addEventListener('pointerup',endDrag);
  c.addEventListener('pointercancel',endDrag);
  c.addEventListener('wheel',function(e){
    if(!picImg) return;
    e.preventDefault();
    setPicZoom(picScale*(e.deltaY<0?1.08:1/1.08));
  },{passive:false});
  $('picZoom').addEventListener('input',function(){
    setPicZoom(parseInt(this.value,10)/100);
  });
  $('picFile').addEventListener('change',loadPicFile);
}
// 图片上传：按当前范围框的缩放与偏移渲染为 240x240，转 RGB565 大端字节序后流式上传
var picBusy=false;
function uploadPic(){
  if(picBusy) return;
  if(!picImg){ toast('请先选择图片'); return; }
  picBusy=true;
  try{
    var c=document.createElement('canvas'); c.width=240; c.height=240;
    var ctx=c.getContext('2d');
    ctx.fillStyle='#000'; ctx.fillRect(0,0,240,240);
    var s=picBase*picScale, w=picImg.width*s, h=picImg.height*s;
    ctx.drawImage(picImg,120+picX-w/2,120+picY-h/2,w,h);
    var d=ctx.getImageData(0,0,240,240).data;
    var out=new Uint8Array(240*240*2),o=0;
    for(var i=0;i<d.length;i+=4){
      var v=((d[i]&0xF8)<<8)|((d[i+1]&0xFC)<<3)|(d[i+2]>>3);
      out[o++]=v>>8; out[o++]=v&0xFF;
    }
    var fd=new FormData();
    fd.append('file',new Blob([out],{type:'application/octet-stream'}),'pic.raw');
    toast('正在上传...');
    fetch('/api/image',{method:'POST',body:fd}).then(function(r){return r.json();}).then(function(r){
      picBusy=false;
      if(r&&r.ok){ toast('图片已上传并显示'); markDirty('scene',2); refresh(); }
      else { toast('上传失败：'+(r&&r.msg?r.msg:'数据无效')); }
    }).catch(function(){ picBusy=false; toast('上传失败，请检查连接'); });
  }catch(e){ picBusy=false; toast('图片处理失败'); }
}
// 删除设备上已保存的图片
function deletePic(){
  if(!confirm('确定要删除已上传的图片吗？')) return;
  act('deleteImage');
}
function saveWifi(){
  var ssid=$('wifiSsid').value.trim();
  var pass=$('wifiPass').value;
  if(!ssid){toast('请填写 WiFi 名称');return;}
  api('/api/wifi',{ssid:ssid,pass:pass}).then(function(r){
    toast(r&&r.ok?'已保存，正在连接 WiFi...':'保存失败');
  }).catch(function(){toast('保存失败');});
}
function updateStateUI(){
  if(!st) return;
  var s=st.settings, stt=st.status;
  // 滑块与数值
  var els=document.querySelectorAll('input[type=range][data-key]');
  for(var i=0;i<els.length;i++){
    var el=els[i], key=el.getAttribute('data-key');
    if(dragging===key||document.activeElement===el) continue;
    el.value=s[key];
    $('v_'+key).textContent=fmt(key,s[key]);
    fillRange(el);
  }
  // 开关
  var sw=['autoCarousel','waterMonitor','autoCull','autoBreed','tiltInvert'];
  for(var j=0;j<sw.length;j++){ $(sw[j]).checked=!!s[sw[j]]; }
  markSeg('segScene',s.scene);
  markSeg('segRot',s.rotation);
  markSeg('segFw',s.fireworkStyle);
  markSeg('segTiltAxis',s.tiltAxis);
  // 状态卡片
  $('stFish').textContent=stt.fishCount+' / '+stt.maxFish;
  $('stBody').textContent=stt.maxBodyPx+' px';
  $('stWater').textContent=stt.waterQuality+'%';
  var bw=$('barWater'); bw.style.width=stt.waterQuality+'%';
  bw.className=stt.waterQuality<30?'low':'';
  $('stFed').textContent=stt.fedCount+' 次';
  $('eggState').textContent=stt.eggCount>0?('鱼卵 '+stt.eggCount+' 枚 · 最近 '+stt.eggRemainSec+'s'):'暂无鱼卵';
  $('picState').textContent=stt.hasImage?'已保存图片（240x240 RGB565，静态展示）':'尚未上传图片';
  // 顶部状态胶囊
  pill('pillConn','设备在线','ok');
  pill('pillSensor',stt.sensorOk?'震动传感器在线':'未检测到震动传感器',stt.sensorOk?'ok':'bad');
  if(stt.apActive){
    pill('pillNet','配网热点 '+stt.apSsid+' · 剩余 '+stt.apRemainSec+'s',stt.apRemainSec<=20?'warn':'ok');
  }else if(stt.staConnected){
    pill('pillNet','已连 WiFi：'+stt.staSsid+' · '+stt.staIp,'ok');
  }else{
    pill('pillNet','未联网 · 双击功能键开启热点','warn');
  }
  // 鱼群盘点
  var list=$('fishList');
  var fish=st.fish||[];
  if(fish.length===0){
    list.innerHTML='<div class="hint">暂无鱼</div>';
  }else{
    var html='';
    var stageName=['幼鱼','成长','成年'];
    for(var k=0;k<fish.length;k++){
      var f=fish[k];
      html+='<div class="fish"><b>#'+f.id+'</b><span class="tag">'+stageName[f.stage]+'</span>'+
        '<div class="grow">体长 '+f.len+' px · 饱食度 '+f.fullness+'%'+
        '<div class="mini"><i style="width:'+f.fullness+'%"></i></div></div>'+
        '<span class="tag'+(f.state===1?' eat':'')+'">'+(f.state===1?'抢食中':'游动')+'</span></div>';
    }
    list.innerHTML=html;
  }
}
function refresh(){
  api('/api/state').then(function(s){
    st=s; lastOk=Date.now();
    var now=Date.now();
    for(var k in dirty){
      if(now<dirty[k].t) st.settings[k]=dirty[k].v; else delete dirty[k];
    }
    updateStateUI();
  }).catch(function(){
    pill('pillConn','连接断开','bad');
  });
}
bindSliders(); bindSwitches(); bindPicEditor();
bindSeg('segScene','scene'); bindSeg('segRot','rotation'); bindSeg('segFw','fireworkStyle');
bindSeg('segTiltAxis','tiltAxis');
refresh();
setInterval(function(){
  if(!document.hidden) refresh();
},1000);
setInterval(function(){
  if(Date.now()-lastOk>4000) pill('pillConn','连接断开','bad');
},2000);
</script>
</body>
</html>
)HTML";
