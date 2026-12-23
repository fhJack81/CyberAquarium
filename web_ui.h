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
.navbar{background:#fff;border-bottom:1px solid var(--border)}
.navbar .inner{max-width:1120px;margin:0 auto;padding:10px 16px;display:flex;flex-wrap:wrap;gap:8px}
.navbar a{text-decoration:none;font-size:13px;font-weight:500;color:var(--text2);padding:6px 12px;border-radius:999px;
  border:1px solid var(--border);background:#fff;transition:all .15s ease-out}
.navbar a:hover{border-color:#94a3b8;color:var(--blue);transform:translateY(-1px)}
main{max-width:1120px;margin:0 auto;padding:20px 16px 48px}
.group{margin-top:24px}
.group:first-child{margin-top:4px}
.group-head{display:flex;align-items:baseline;gap:10px;flex-wrap:wrap;margin:0 2px 12px;padding-bottom:8px;border-bottom:1px solid var(--border)}
.group-head .no{font-size:12px;font-weight:600;color:var(--blue);letter-spacing:.08em}
.group-head h3{margin:0;font-size:16px;font-weight:600;color:var(--text);letter-spacing:-.01em}
.group-head .desc{font-size:12px;color:var(--slate)}
.group .grid{display:grid;grid-template-columns:1fr;gap:16px}
@media(min-width:820px){.group .grid{grid-template-columns:1fr 1fr}.group .grid .wide{grid-column:1/-1}}
.card{background:var(--card);border:1px solid var(--border);border-radius:var(--r-card);padding:20px 22px;
  box-shadow:var(--sh1);transition:box-shadow .15s ease-out,transform .15s ease-out}
.card:hover{box-shadow:var(--sh2);transform:translateY(-2px)}
h2{font-size:16px;font-weight:600;line-height:1.4;margin:0 0 12px;letter-spacing:-.01em;color:var(--text)}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:10px 0}
.row label:not(.switch){color:var(--text2);font-size:13px;font-weight:500;flex:1;min-width:96px}
.val{min-width:46px;text-align:right;color:var(--blue);font-weight:600;font-variant-numeric:tabular-nums;font-size:13px}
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
  background:#fff;color:var(--text2);font-size:13px;font-weight:500;line-height:1.4;cursor:pointer;box-shadow:var(--sh1);
  transition:background .15s ease-out,border-color .15s ease-out,color .15s ease-out,transform .15s ease-out,box-shadow .15s ease-out}
.seg button:hover{border-color:#94a3b8;transform:translateY(-2px);box-shadow:var(--sh2)}
.seg button:active{transform:scale(.98)}
.seg button.on{background:var(--blue);border-color:var(--blue);color:#fff}
.seg button.on:hover{background:var(--blue-dark);border-color:var(--blue-dark)}
.btn{padding:8px 14px;border-radius:var(--r-btn);border:1px solid var(--border2);background:#fff;color:var(--text2);
  font-size:13px;font-weight:500;line-height:1.4;cursor:pointer;box-shadow:var(--sh1);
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
.fish .tag.sp{background:#f1f5f9;color:var(--text2)}
.hint{font-size:12px;color:var(--slate);margin-top:12px;line-height:1.65}
.sp-list{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.sp-item{display:flex;align-items:flex-start;gap:8px;padding:8px 10px;border:1px solid var(--border2);border-radius:var(--r-btn);
  background:#fff;cursor:pointer;transition:border-color .15s ease-out,background .15s ease-out}
.sp-item:hover{border-color:#94a3b8;background:var(--bg)}
.sp-item input{width:16px;height:16px;margin:2px 0 0;flex:none;accent-color:var(--blue);cursor:pointer}
.sp-item b{display:block;font-size:13px;font-weight:600;color:var(--text);line-height:1.45}
.sp-item span{display:block;font-size:12px;color:var(--slate);line-height:1.45}
.sp-icon{display:block;width:64px;height:32px;flex:none;margin-top:2px;border-radius:6px;background:#071b2c;image-rendering:pixelated}
.sub-block{border-top:1px dashed var(--border);margin-top:14px;padding-top:12px}
.sub-title{font-size:13px;font-weight:600;color:var(--blue);margin:0 0 8px}
.sp-sub{display:flex;flex-wrap:wrap;align-items:center;gap:8px;margin:14px 0 8px;font-size:13px;color:var(--text2)}
.sp-sub b{font-weight:600;color:var(--text)}
.sp-sub .sp-tip{font-size:12px;color:var(--slate)}
.sp-toggle{display:inline-flex;align-items:center;gap:6px;font-size:13px;font-weight:500;color:var(--text2);cursor:pointer}
.sp-toggle input{width:16px;height:16px;accent-color:var(--blue);cursor:pointer;margin:0}
.sp-list.sp-three{grid-template-columns:repeat(3,1fr)}
.sp-list.sp-three .sp-item{flex-direction:column;align-items:center;text-align:center;gap:6px;padding:8px 6px}
.sp-list.sp-three .sp-icon{margin-top:0}
.sp-item.sp-static{cursor:default}
.sp-item.sp-static:hover{border-color:var(--border2);background:#fff}
@media(max-width:600px){.sp-list{grid-template-columns:1fr}.sp-list.sp-three{grid-template-columns:repeat(3,1fr)}.sp-list.sp-three .sp-icon{width:52px;height:26px}}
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
<div class="navbar">
  <div class="inner">
    <a href="#g1">01 总览</a>
    <a href="#g2">02 场景与显示</a>
    <a href="#g3">03 鱼缸生态</a>
    <a href="#g4">04 烟花特效</a>
    <a href="#g5">05 图片显示</a>
    <a href="#g6">06 系统与网络</a>
  </div>
</div>
<main>

  <!-- 01 总览 -->
  <div class="group" id="g1">
    <div class="group-head"><span class="no">01</span><h3>总览</h3><span class="desc">设备运行状态与常用快捷操作</span></div>
    <div class="grid">
      <section class="card">
        <h2>运行状态</h2>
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
        <div class="hint">手动喂食按当前「每次震动投食量」撒鱼食。</div>
      </section>
    </div>
  </div>

  <!-- 02 场景与显示 -->
  <div class="group" id="g2">
    <div class="group-head"><span class="no">02</span><h3>场景与显示</h3><span class="desc">显示内容切换与屏幕参数</span></div>
    <div class="grid">
      <section class="card">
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
        <div class="hint">单击切换场景；双击开配网热点 120 秒；长按 5 秒恢复出厂。</div>
      </section>
      <section class="card wide">
        <h2>显示设置</h2>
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
        <div class="hint">水面左右轴：仅左右倾斜影响水面，方向相反时开启反转。方向设置即时生效；BL 接 GPIO5 可调光，接 3.3V 则常亮。</div>
      </section>
    </div>
  </div>

  <!-- 03 鱼缸生态 -->
  <div class="group" id="g3">
    <div class="group-head"><span class="no">03</span><h3>鱼缸生态</h3><span class="desc">喂食生长、水质、鱼群与繁殖</span></div>
    <div class="grid">
      <section class="card">
        <h2>喂食与生长</h2>
        <div class="row"><label>每次震动投食量</label><input type="range" data-key="feedAmount" min="1" max="8" step="1"><span class="val" id="v_feedAmount">3</span></div>
        <div class="row"><label>震动灵敏度</label><input type="range" data-key="tapSensitivity" min="1" max="10" step="1"><span class="val" id="v_tapSensitivity">5</span></div>
        <div class="row"><label>生长速度</label><input type="range" data-key="growthSpeed" min="1" max="10" step="1"><span class="val" id="v_growthSpeed">5</span></div>
        <div class="row"><label>体型上限</label><input type="range" data-key="maxSize" min="1" max="10" step="1"><span class="val" id="v_maxSize">6</span></div>
        <div class="hint">轻敲棱镜顶部或晃动鱼缸即可投食；没反应调高灵敏度，撒太多调低投食量。</div>
      </section>

      <section class="card">
        <h2>水质管理</h2>
        <div class="row">
          <label>水质监测（约 4 天变浑）</label>
          <label class="switch"><input type="checkbox" id="waterMonitor"><span></span></label>
        </div>
        <div class="row">
          <label>自动淘汰（默认关闭）</label>
          <label class="switch"><input type="checkbox" id="autoCull"><span></span></label>
        </div>
        <div class="hint">开启自动淘汰后，水质很差时淘汰最小的鱼；点「换水」恢复水质。</div>
      </section>

      <section class="card wide">
        <h2>鱼群与鱼种</h2>
        <div class="row"><label>捕食概率（抢食积极程度）</label><input type="range" data-key="predationProb" min="0" max="100" step="5"><span class="val" id="v_predationProb">65%</span></div>
        <div class="row"><label>鱼群总数上限（6~12 条）</label><input type="range" data-key="fishLimit" min="6" max="12" step="1"><span class="val" id="v_fishLimit">8</span></div>
        <div class="row"><label>鱼的数量（3 条 ~ 上限）</label><input type="range" data-key="fishCount" min="3" max="12" step="1"><span class="val" id="v_fishCount">8</span></div>
        <div class="hint">总数上限 6~12 条（默认 8，含鱼卵），调小会立即移除超出的鱼；调整数量会立即增减鱼群。</div>
        <div class="sub-block">
          <div class="sub-title">普通鱼种</div>
          <div class="sp-list" id="spList">
            <label class="sp-item"><input type="checkbox" data-sp="0"><canvas class="sp-icon" data-icon="0" width="36" height="18"></canvas><div><b>霓虹鱼</b></div></label>
            <label class="sp-item"><input type="checkbox" data-sp="1"><canvas class="sp-icon" data-icon="1" width="36" height="18"></canvas><div><b>天使鱼</b></div></label>
          </div>
        </div>
        <div class="sub-block">
          <div class="sp-sub" style="margin-top:0">
            <b>彩蛋鱼</b>
            <label class="sp-toggle"><input type="checkbox" id="bonusEnable">开启彩蛋鱼</label>
            <span class="sp-tip">每种 1/3 概率 · 全场最多 1 条</span>
          </div>
          <div class="sp-list sp-three" id="bonusList">
            <div class="sp-item sp-static"><canvas class="sp-icon" data-icon="2" width="36" height="18"></canvas><div><b>中华鲟</b></div></div>
            <div class="sp-item sp-static"><canvas class="sp-icon" data-icon="3" width="36" height="18"></canvas><div><b>小丑鱼</b></div></div>
            <div class="sp-item sp-static"><canvas class="sp-icon" data-icon="4" width="36" height="18"></canvas><div><b>河豚</b></div></div>
          </div>
          <div class="hint">普通鱼至少勾选 1 种，只影响之后新增或出生的鱼，幼鱼继承亲鱼种类。开启彩蛋鱼后，普通鱼卵有 20% 概率成为彩蛋鱼卵，孵化时从三种彩蛋鱼中等概率孵出一种；彩蛋鱼与彩蛋卵合计最多占 1 个名额，彩蛋亲鱼的卵需等亲鱼淘汰后孵化。</div>
        </div>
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
        <h2>鱼群盘点</h2>
        <div id="fishList"><div class="hint">暂无鱼群数据</div></div>
      </section>
    </div>
  </div>

  <!-- 04 烟花特效 -->
  <div class="group" id="g4">
    <div class="group-head"><span class="no">04</span><h3>烟花特效</h3><span class="desc">烟花类型、频率与手动发射</span></div>
    <div class="grid">
      <section class="card wide">
        <h2>烟花特效</h2>
        <div class="seg" id="segFw">
          <button data-v="0">随机</button><button data-v="1">常规</button><button data-v="2">心形</button><button data-v="3">笑脸</button>
        </div>
        <div class="row" style="margin-top:12px"><label>烟花频率（1 慢 ~ 4 快）</label><input type="range" data-key="fireworkFreq" min="1" max="4" step="1"><span class="val" id="v_fireworkFreq">2 档</span></div>
        <div class="hint">大烟花范围更大、下坠更久；随机模式在常规/心形/笑脸间切换。频率 1~4 档：默认 2 档约 0.7~1.9 秒/发，1 档约 0.9~2.3 秒，4 档约 0.3~1.1 秒。</div>
        <div class="btns" style="margin-top:10px"><button class="btn primary" onclick="act('launchFirework')">立即发射</button></div>
      </section>
    </div>
  </div>

  <!-- 05 图片显示 -->
  <div class="group" id="g5">
    <div class="group-head"><span class="no">05</span><h3>图片显示</h3><span class="desc">上传图片或 GIF 动图并调整显示范围</span></div>
    <div class="grid">
      <section class="card wide">
        <h2>图片显示</h2>
        <div class="hint" id="picState" style="margin-top:0">正在检查图片...</div>
        <div class="field"><label>选择图片或 GIF 动图（任意尺寸，可拖动 / 缩放调整屏幕显示范围）</label><input type="file" id="picFile" accept="image/*"></div>
        <div id="picEditor" class="pic-editor" style="display:none">
          <canvas id="picCanvas" width="300" height="300"></canvas>
          <div class="row"><label>图片缩放</label><input type="range" id="picZoom" min="50" max="300" step="1" value="100"><span class="val" id="v_picZoom">100%</span></div>
          <div class="btns"><button class="btn" onclick="resetPicView()">重置位置与缩放</button></div>
          <div class="hint">拖动或滚轮/滑块调整位置与缩放，蓝框内为 240×240 显示范围。</div>
        </div>
        <div class="btns" style="margin-top:10px">
          <button class="btn primary" onclick="uploadPic()">上传并显示</button>
          <button class="btn danger" onclick="deletePic()">删除图片</button>
        </div>
        <div class="hint">静态图裁剪为 240×240 显示；GIF 解析全部帧压缩后循环播放（超出容量自动抽帧）。单击功能键或上方场景按钮切换场景。</div>
      </section>
    </div>
  </div>

  <!-- 06 系统与网络 -->
  <div class="group" id="g6">
    <div class="group-head"><span class="no">06</span><h3>系统与网络</h3><span class="desc">WiFi 配网与设备维护</span></div>
    <div class="grid">
      <section class="card wide">
        <h2>WiFi 配网</h2>
        <div class="grid2">
          <div class="field"><label>路由器 WiFi 名称</label><input type="text" id="wifiSsid" maxlength="32" placeholder="SSID"></div>
          <div class="field"><label>WiFi 密码</label><input type="password" id="wifiPass" maxlength="64" placeholder="密码（开放网络留空）"></div>
        </div>
        <div class="btns" style="margin-top:10px"><button class="btn primary" onclick="saveWifi()">保存并连接</button></div>
        <div class="hint" id="wifiHint">双击功能键开启热点 CyberAquarium-XXXX（120 秒），连接后访问 192.168.4.1 配网；之后可在同一局域网通过设备 IP 访问。</div>
      </section>
    </div>
  </div>

</main>
<footer>设置自动保存到设备闪存，断电重启不丢失</footer>
<div id="toast"></div>
<script>
var st=null, dragging=null, q={}, qTimer=null, lastOk=0, dirty={};
function $(id){return document.getElementById(id);}
/* ============ GIF 解析 + 转码模块（纯浏览器端，无外部依赖） ============ */
var picIsGif=false, picGifFrames=[], picFrameDelays=[]; // GIF 解析缓存（帧 RGBA + 延时 ms）
var GIF_MAX_FRAMES=200; // 单次最多解析帧数，防止超大 GIF 占满内存
var GIF_HDR=32, GIF_TABLE_BASE=548; // 与设备端格式常量一致：32 头 + 4 元信息 + 512 调色板

// 解析 GIF 字节流为若干帧：返回 {width,height,frames:[{rgba,w,h,delayMs}]}
function parseGif(buffer){
  var b=new Uint8Array(buffer), p=0, n=b.length;
  function u8(){ if(p>=n) throw 'GIF 数据不完整'; return b[p++]; }
  function u16(){ if(p+2>n) throw 'GIF 数据不完整'; var v=b[p]|(b[p+1]<<8); p+=2; return v; }
  if(n<13) throw 'GIF 数据太短';
  var sig=String.fromCharCode(b[0],b[1],b[2],b[3],b[4],b[5]);
  if(sig!=='GIF87a'&&sig!=='GIF89a') throw '不是有效的 GIF 文件';
  p=6;
  var W=u16(), H=u16();
  if(W<=0||H<=0||W>1024||H>1024) throw 'GIF 尺寸超出支持范围（最大 1024x1024）';
  var packed=u8(); u8(); u8(); // packed / 背景色索引 / 像素宽高比
  var gct=null;
  if(packed&0x80){ var gsz=1<<((packed&7)+1); gct=b.subarray(p,p+gsz*3); p+=gsz*3; }
  var canvas=new Uint8ClampedArray(W*H*4); // 合成画布，初始全透明
  var frames=[];
  var gceDelay=0, gceDisposal=0, gceTrans=-1, gceHasTrans=false;
  // 读取若干子块并拼成完整字节数组
  function readSubBlocks(){
    var chunks=[], total=0;
    while(true){
      if(p>=n) break;
      var sz=b[p++]; if(sz===0) break;
      if(p+sz>n) sz=n-p;
      chunks.push(b.subarray(p,p+sz)); total+=sz; p+=sz;
    }
    var out=new Uint8Array(total), o=0;
    for(var i=0;i<chunks.length;i++){ out.set(chunks[i],o); o+=chunks[i].length; }
    return out;
  }
  // 跳过子块（注释/应用扩展等）
  function skipSubBlocks(){
    while(true){
      if(p>=n) break;
      var sz=b[p++]; if(sz===0) break;
      p+=sz; if(p>n) p=n;
    }
  }
  // LZW 解码：返回长度为 pixelCount 的索引数组
  function lzwDecode(minCodeSize, data, pixelCount){
    var clearCode=1<<minCodeSize, endCode=clearCode+1;
    var codeSize=minCodeSize+1, nextCode=endCode+1;
    var dict=new Array(clearCode);
    for(var i=0;i<clearCode;i++) dict[i]=[i];
    dict[clearCode]=[];
    var bitPos=0, totalBits=data.length*8;
    function readCode(){
      if(bitPos+codeSize>totalBits) return -1;
      var v=0;
      for(var i=0;i<codeSize;i++){
        var bp=bitPos+i;
        v|=((data[bp>>3]>>(bp&7))&1)<<i;
      }
      bitPos+=codeSize;
      return v;
    }
    var out=new Uint8Array(pixelCount), oi=0, prev=null;
    while(oi<pixelCount){
      var code=readCode(); if(code<0) break;
      if(code===clearCode){
        codeSize=minCodeSize+1; nextCode=endCode+1;
        dict.length=endCode+1; prev=null; continue;
      }
      if(code===endCode) break;
      var entry;
      if(code<nextCode && dict[code]) entry=dict[code];
      else if(code===nextCode && prev){ entry=prev.concat(prev[0]); }
      else break;
      for(var k=0;k<entry.length && oi<pixelCount;k++) out[oi++]=entry[k];
      if(prev){
        if(nextCode<4096) dict[nextCode++]=prev.concat(entry[0]);
        if(nextCode===(1<<codeSize) && codeSize<12) codeSize++;
      }
      prev=entry;
    }
    return out;
  }
  while(p<n){
    var block=b[p++];
    if(block===0x21){ // 扩展块
      var label=u8();
      if(label===0xF9){ // 图形控制扩展（延时/透明色/处置方式）
        var sz=u8();
        if(sz>=4 && p+4<=n){
          var pk=b[p], dly=b[p+1]|(b[p+2]<<8), ti=b[p+3];
          gceDisposal=(pk>>2)&7;
          gceHasTrans=(pk&1)!==0;
          gceTrans=ti;
          gceDelay=dly*10;
          if(gceDelay<=0) gceDelay=100; // 0 延时按浏览器习惯视作 100ms
        }
        p+=sz;
        if(p<n && b[p]===0) p++;
      } else {
        skipSubBlocks();
      }
    } else if(block===0x2C){ // 图像描述符
      var ix=u16(), iy=u16(), iw=u16(), ih=u16(), ipk=u8();
      var lct=null;
      if(ipk&0x80){ var lsz=1<<((ipk&7)+1); lct=b.subarray(p,p+lsz*3); p+=lsz*3; }
      var colorTable=lct||gct;
      var minCodeSize=u8();
      var imgData=readSubBlocks();
      var idx=lzwDecode(minCodeSize, imgData, iw*ih);
      var saved=(gceDisposal===3)?new Uint8ClampedArray(canvas):null;
      // 把一行源像素合成到画布
      function putRow(srow, dy){
        var cy=iy+dy; if(cy<0||cy>=H) return;
        var rowOff=srow*iw;
        for(var x=0;x<iw;x++){
          var cxp=ix+x; if(cxp<0||cxp>=W) continue;
          var k=idx[rowOff+x];
          if(gceHasTrans && k===gceTrans) continue;
          var di=(cy*W+cxp)*4;
          if(colorTable && k*3+2<colorTable.length){
            canvas[di]=colorTable[k*3]; canvas[di+1]=colorTable[k*3+1]; canvas[di+2]=colorTable[k*3+2]; canvas[di+3]=255;
          } else {
            canvas[di]=0; canvas[di+1]=0; canvas[di+2]=0; canvas[di+3]=0;
          }
        }
      }
      if(ipk&0x40){ // 隔行扫描
        var ps=[0,4,2,1], pst=[8,8,4,2], sr=0;
        for(var pass=0;pass<4;pass++){
          for(var dy=ps[pass]; dy<ih; dy+=pst[pass]){ putRow(sr++, dy); }
        }
      } else {
        for(var dy=0; dy<ih; dy++) putRow(dy, dy);
      }
      // 记录当前合成画面为一帧
      frames.push({rgba:new Uint8ClampedArray(canvas), w:W, h:H, delayMs:gceDelay||100});
      if(frames.length>=GIF_MAX_FRAMES) break;
      // 按处置方式更新画布，供下一帧合成使用
      if(gceDisposal===2){
        var y0=Math.max(0,iy), y1=Math.min(H,iy+ih), x0=Math.max(0,ix), x1=Math.min(W,ix+iw);
        for(var yy=y0; yy<y1; yy++){
          for(var xx=x0; xx<x1; xx++){
            var di=(yy*W+xx)*4; canvas[di]=0; canvas[di+1]=0; canvas[di+2]=0; canvas[di+3]=0;
          }
        }
      } else if(gceDisposal===3 && saved){
        canvas.set(saved);
      }
      gceDelay=0; gceDisposal=0; gceHasTrans=false; gceTrans=-1;
    } else if(block===0x3B){ // 文件结束
      break;
    } else {
      break; // 未知块，停止解析
    }
  }
  if(frames.length===0) throw 'GIF 中没有可用帧';
  return {width:W, height:H, frames:frames};
}

// 中位切分量化：把抽样颜色（0xRRGGBB）切分成 colorCount 色调色板
function medianCut(samples, colorCount){
  var buckets=[samples];
  while(buckets.length<colorCount){
    var best=-1, bestRange=-1, bestCh=0;
    for(var i=0;i<buckets.length;i++){
      var bk=buckets[i]; if(bk.length<2) continue;
      var mnR=255,mnG=255,mnB=255,mxR=0,mxG=0,mxB=0;
      for(var j=0;j<bk.length;j++){
        var v=bk[j], r=(v>>16)&255, g=(v>>8)&255, b=v&255;
        if(r<mnR)mnR=r; if(r>mxR)mxR=r;
        if(g<mnG)mnG=g; if(g>mxG)mxG=g;
        if(b<mnB)mnB=b; if(b>mxB)mxB=b;
      }
      var rr=mxR-mnR, rg=mxG-mnG, rb=mxB-mnB;
      var range=Math.max(rr,rg,rb);
      if(range>bestRange){ bestRange=range; best=i; bestCh=(rr>=rg&&rr>=rb)?0:((rg>=rb)?1:2); }
    }
    if(best<0 || bestRange<=0) break;
    var bk=buckets[best], ch=bestCh;
    bk.sort(function(a,b){ return ((a>>(16-ch*8))&255)-((b>>(16-ch*8))&255); });
    var mid=bk.length>>1;
    buckets.splice(best,1,bk.slice(0,mid),bk.slice(mid));
  }
  var pal=[];
  for(var i=0;i<buckets.length;i++){
    var bk=buckets[i], sr=0,sg=0,sb=0;
    for(var j=0;j<bk.length;j++){
      var v=bk[j]; sr+=(v>>16)&255; sg+=(v>>8)&255; sb+=v&255;
    }
    var len=bk.length||1;
    pal.push([Math.round(sr/len), Math.round(sg/len), Math.round(sb/len)]);
  }
  while(pal.length<colorCount) pal.push(pal[pal.length-1]||[0,0,0]);
  return pal;
}

// 构建 RGB -> 调色板索引映射函数（用 15 位颜色查找缓存加速）
function buildIndexMapper(pal){
  var cache=new Int16Array(32768); cache.fill(-1);
  var pr=[],pg=[],pb=[];
  for(var i=0;i<pal.length;i++){ pr.push(pal[i][0]); pg.push(pal[i][1]); pb.push(pal[i][2]); }
  return function(r,g,b){
    var key=((r>>3)<<10)|((g>>3)<<5)|(b>>3);
    var idx=cache[key];
    if(idx>=0) return idx;
    var best=0, bestD=1e9;
    for(var k=0;k<pr.length;k++){
      var dr=r-pr[k], dg=g-pg[k], db=b-pb[k];
      var d=dr*dr+dg*dg+db*db;
      if(d<bestD){ bestD=d; best=k; if(d===0) break; }
    }
    cache[key]=best;
    return best;
  };
}

// RLE 压缩索引帧：控制字节 c<128 表示后接 c+1 个字面量像素；c>=128 表示后接 1 个索引并重复 (c-128+2) 次
function rleEncode(idx){
  var out=[], lit=[];
  function flushLit(){
    var off=0;
    while(off<lit.length){
      var n=Math.min(128, lit.length-off);
      out.push(n-1);
      for(var i=0;i<n;i++) out.push(lit[off+i]);
      off+=n;
    }
    lit.length=0;
  }
  var i=0, len=idx.length;
  while(i<len){
    var j=i+1; while(j<len && idx[j]===idx[i]) j++;
    var run=j-i;
    if(run>=3){
      flushLit();
      var v=idx[i];
      while(run>=3){
        var n=Math.min(129, run);
        // 避免切分后剩余 1~2 个像素（重复标记最小只能表示 3 个），
        // 否则会生成 <128 的控制字节被解码端误判为字面量控制导致整帧错位
        if(run-n>0 && run-n<3) n=run-3;
        out.push(128+n-2); out.push(v);
        run-=n;
      }
      // 剩余 1~2 个像素退回字面量缓冲
      for(var k=0;k<run;k++) lit.push(v);
      if(lit.length>=128) flushLit();
      i=j;
    } else {
      for(var k=0;k<run;k++) lit.push(idx[i]);
      if(lit.length>=128) flushLit();
      i=j;
    }
  }
  flushLit();
  return new Uint8Array(out);
}

// 复用的转码画布：把一帧原始 RGBA 按当前缩放/偏移渲染为 240x240 RGBA
var _gifSrcCanvas=null, _gifDstCanvas=null;
function renderGifFrameTo240(frame){
  if(!_gifSrcCanvas){
    _gifSrcCanvas=document.createElement('canvas');
    _gifDstCanvas=document.createElement('canvas'); _gifDstCanvas.width=240; _gifDstCanvas.height=240;
  }
  if(_gifSrcCanvas.width!==frame.w) _gifSrcCanvas.width=frame.w;
  if(_gifSrcCanvas.height!==frame.h) _gifSrcCanvas.height=frame.h;
  var sctx=_gifSrcCanvas.getContext('2d');
  sctx.putImageData(new ImageData(new Uint8ClampedArray(frame.rgba), frame.w, frame.h), 0, 0);
  var dctx=_gifDstCanvas.getContext('2d');
  dctx.fillStyle='#000'; dctx.fillRect(0,0,240,240);
  var s=picBase*picScale, w=frame.w*s, h=frame.h*s;
  dctx.drawImage(_gifSrcCanvas, 120+picX-w/2, 120+picY-h/2, w, h);
  return dctx.getImageData(0,0,240,240).data;
}

// 把 RLE 帧数据补齐到 4 字节边界：保证设备端所有 flash 读取的偏移与长度都 4 字节对齐
// （尾部补 0 不会被设备端消费：解码在输出满 240*240 像素时即结束）
function padRle4(u8){
  var pad=(4-(u8.length&3))&3;
  if(pad===0) return u8;
  var out=new Uint8Array(u8.length+pad);
  out.set(u8,0);
  return out;
}

// 抽帧：保留偶数帧并把延时翻倍，保持总时长不变
function dropHalfFrames(list){
  var out=[];
  for(var i=0;i<list.length;i+=2){
    var it=list[i];
    out.push({rle:it.rle, delay:Math.min(65535, it.delay*2)});
  }
  return out;
}

// 组装动画二进制（与设备端 CAIM002A 格式一致）；超容量时自动均匀抽帧
function buildGifBinary(frameCount, getFrame, delays, palette, capacity){
  var map=buildIndexMapper(palette);
  var list=[];
  for(var i=0;i<frameCount;i++){
    var d=getFrame(i);
    var idx=new Uint8Array(240*240);
    for(var p=0, q=0; p<d.length; p+=4, q++) idx[q]=map(d[p], d[p+1], d[p+2]);
    var rle=padRle4(rleEncode(idx));
    var delay=Math.max(80, Math.min(60000, Math.round(delays[i]||100)));
    list.push({rle:rle, delay:delay});
  }
  function totalOf(arr){ var t=GIF_TABLE_BASE + arr.length*8; for(var i=0;i<arr.length;i++) t+=arr[i].rle.length; return t; }
  var trimmed=false;
  while(list.length>120){ list=dropHalfFrames(list); trimmed=true; }
  while(list.length>1 && totalOf(list)>capacity){ list=dropHalfFrames(list); trimmed=true; }
  if(totalOf(list)>capacity) return null;
  var n=list.length, dataStart=GIF_TABLE_BASE + n*8, total=dataStart;
  for(var i=0;i<n;i++) total+=list[i].rle.length;
  var out=new Uint8Array(total), w=0;
  var magic='CAIM002A';
  for(var i=0;i<8;i++) out[w++]=magic.charCodeAt(i);
  out[w++]=total>>>24; out[w++]=(total>>>16)&255; out[w++]=(total>>>8)&255; out[w++]=total&255;
  w+=20; // 保留区
  // 元信息：uint16 paletteCount + uint16 frameCount（均为大端）
  out[w++]=(palette.length>>>8)&255; out[w++]=palette.length&255;
  out[w++]=(n>>>8)&255; out[w++]=n&255;
  var palFull=palette.slice();
  while(palFull.length<256) palFull.push(palFull[palFull.length-1]||[0,0,0]);
  for(var i=0;i<256;i++){
    var c=palFull[i];
    var v=((c[0]&0xF8)<<8)|((c[1]&0xFC)<<3)|(c[2]>>3);
    out[w++]=(v>>8)&255; out[w++]=v&255;
  }
  var off=dataStart;
  for(var i=0;i<n;i++){
    out[w++]=off>>>24; out[w++]=(off>>>16)&255; out[w++]=(off>>>8)&255; out[w++]=off&255;
    var sz=list[i].rle.length;
    out[w++]=(sz>>>8)&255; out[w++]=sz&255;
    var dl=list[i].delay;
    out[w++]=(dl>>>8)&255; out[w++]=dl&255;
    off+=sz;
  }
  for(var i=0;i<n;i++){ out.set(list[i].rle, w); w+=list[i].rle.length; }
  var dur=0; for(var i=0;i<n;i++) dur+=list[i].delay;
  return {data:out, frames:n, trimmed:trimmed, durationMs:dur};
}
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
  if(key==='fireworkFreq') return v+' 档';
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
/* 读取页面当前鱼种开关：bit0 霓虹鱼 / bit1 天使鱼 / bit2 彩蛋鱼总开关 */
function currentSpeciesMask(){
  var mask=0, all=document.querySelectorAll('#spList input[data-sp]');
  for(var k=0;k<all.length;k++){
    if(all[k].checked) mask|=(1<<parseInt(all[k].getAttribute('data-sp'),10));
  }
  var be=$('bonusEnable');
  if(be&&be.checked) mask|=4;
  return mask;
}
/* 提交鱼种开关到设备 */
function commitSpeciesMask(mask){
  if(st) st.settings.speciesMask=mask;
  markDirty('speciesMask',mask);
  queueSet('speciesMask',mask);
}
/* 鱼种选择：普通鱼多选（至少 1 种）+ 彩蛋鱼总开关 */
function bindSpecies(){
  var els=document.querySelectorAll('#spList input[data-sp]');
  for(var i=0;i<els.length;i++){
    (function(el){
      el.addEventListener('change',function(){
        var normal=0, all=document.querySelectorAll('#spList input[data-sp]');
        for(var k=0;k<all.length;k++){
          if(all[k].checked) normal|=(1<<parseInt(all[k].getAttribute('data-sp'),10));
        }
        if(normal===0){ el.checked=true; toast('至少保留 1 种普通鱼'); return; }
        commitSpeciesMask(currentSpeciesMask());
      });
    })(els[i]);
  }
  var be=$('bonusEnable');
  if(be) be.addEventListener('change',function(){ commitSpeciesMask(currentSpeciesMask()); });
}
/* 绘制鱼类选择区的像素风示意图（36x18 逻辑像素，CSS 放大 2 倍） */
function drawSpeciesIcons(){
  var list=document.querySelectorAll('#spList canvas.sp-icon, #bonusList canvas.sp-icon');
  for(var i=0;i<list.length;i++){
    drawSpeciesIcon(list[i],parseInt(list[i].getAttribute('data-icon'),10));
  }
}
function drawSpeciesIcon(cv,id){
  var c=cv.getContext('2d'), W=36, H=18;
  c.fillStyle='#071b2c'; c.fillRect(0,0,W,H);
  c.fillStyle='#0e2a36'; c.fillRect(0,16,W,2);
  function P(x,y,col){ if(x<0||y<0||x>=W||y>=H) return; c.fillStyle=col; c.fillRect(x,y,1,1); }
  function inTri(px,py,ax,ay,bx,by,cx,cy){
    var d1=(px-bx)*(ay-by)-(ax-bx)*(py-by);
    var d2=(px-cx)*(by-cy)-(bx-cx)*(py-cy);
    var d3=(px-ax)*(cy-ay)-(cx-ax)*(py-ay);
    var neg=(d1<0)||(d2<0)||(d3<0), pos=(d1>0)||(d2>0)||(d3>0);
    return !(neg&&pos);
  }
  function inCap(px,py,ax,ay,bx,by,r0,r1){
    var dx=bx-ax, dy=by-ay, len2=dx*dx+dy*dy, t=0;
    if(len2>0.0001){
      t=((px-ax)*dx+(py-ay)*dy)/len2;
      if(t<0) t=0;
      if(t>1) t=1;
    }
    var ccx=ax+dx*t, ccy=ay+dy*t;
    var dist2=(px-ccx)*(px-ccx)+(py-ccy)*(py-ccy);
    var r=r0+(r1-r0)*t;
    return dist2<=r*r;
  }
  var body,tail,fin,mask,x,y,col,edge;
  if(id===0){
    /* 霓虹鱼：椭圆鱼身 + 分叉三角尾 + 青蓝霓虹描边 */
    body=function(px,py){ var dx=(px-19)/7.0, dy=(py-9)/3.8; return dx*dx+dy*dy<=1; };
    tail=function(px,py){ return inTri(px,py,11.5,9,5.5,5.5,5.5,12.5); };
    fin=function(px,py){ return inTri(px,py,14,6.3,18,3.2,23,6.3); };
    mask=function(px,py){ return body(px,py)||tail(px,py)||fin(px,py); };
    for(y=1;y<H-2;y++) for(x=3;x<W-2;x++){
      if(!mask(x,y)) continue;
      edge=!mask(x-1,y)||!mask(x+1,y)||!mask(x,y-1)||!mask(x,y+1);
      if(edge) col=((x+y)&3)===0?'#b8f4ff':'#4ecfe8';
      else if(body(x,y)){
        var ny=(y-9)/3.8;
        col=ny<-0.25?'#2f8fa8':(ny>0.35?'#1e6478':'#237a92');
        if((x+y*2)%4===0&&Math.abs(ny)<0.7) col='#3fb7cc';
      } else if(tail(x,y)) col=((x+y)%3===0)?'#1f6f86':'#2a8fa8';
      else col='#1c5d72';
      P(x,y,col);
    }
    P(22,8,'#f8fbff'); P(23,8,'#f8fbff'); P(22,9,'#f8fbff'); P(23,9,'#0a0c14');
  } else if(id===1){
    /* 天使鱼：高身长鳍 + 橙色系 */
    body=function(px,py){ var dx=(px-19)/6.0, dy=(py-9)/4.6; return dx*dx+dy*dy<=1; };
    tail=function(px,py){ return inTri(px,py,12,9,6,5,6,13); };
    fin=function(px,py){ return inTri(px,py,13,6.5,19,1.5,26,6.5)||inTri(px,py,13,11.5,19,16.5,26,11.5); };
    mask=function(px,py){ return body(px,py)||tail(px,py)||fin(px,py); };
    for(y=1;y<H-2;y++) for(x=3;x<W-2;x++){
      if(!mask(x,y)) continue;
      edge=!mask(x-1,y)||!mask(x+1,y)||!mask(x,y-1)||!mask(x,y+1);
      if(edge) col=((x+y)&3)===0?'#fff8e6':'#ffe3b0';
      else if(body(x,y)){
        var ay=(y-9)/4.6;
        col=ay<-0.3?'#ff7a1f':(ay>0.42?'#ffb25c':'#ff8c2a');
        if((x%4)===0&&Math.abs(ay)<0.72) col='#ff9d3c';
      } else if(tail(x,y)) col=((x+y)%3===0)?'#e06a1c':'#ff8f33';
      else col='#d95f18';
      P(x,y,col);
    }
    P(22,8,'#f8fbff'); P(23,8,'#f8fbff'); P(22,9,'#f8fbff'); P(23,9,'#0a0c14');
  } else if(id===2){
    /* 中华鲟：背部较粗、向尾部收细的身体 + 短头长嘴 + 前移背鳍 + 细尾 */
    var ix=18, iy=9, ia=8, ib=ia*0.28, il=ia*1.22, irx=0.98*il, ishift=irx-0.78*il;
    body=function(px,py){
      var lx=px-ix, ly=py-iy;
      var ex=(lx+0.05*il)/irx;
      if(ex>-1&&ex<1){
        var shape=Math.sqrt(1-ex*ex), bias=1+0.32*ex;
        var half=(ly<0)?(ib*shape*1.12*bias):(ib*shape*0.90*bias);
        if(Math.abs(ly)<=half) return true;
      }
      var hx=lx-ishift;
      if(hx>=0.50*il&&hx<=1.38*il){
        var t=(hx-0.50*il)/(0.88*il), yc=-0.45*ib*t, hh=ib*(0.80-0.55*t);
        if(Math.abs(ly-yc)<=hh) return true;
      }
      return false;
    };
    tail=function(px,py){
      var tx=(px-ix)+ishift, ty=py-iy;
      return inCap(tx,ty,-0.62*il,-0.06*ia,-1.30*il,-0.62*ia,0.22*ia,0.095*ia)
          || inCap(tx,ty,-0.60*il,0.10*ia,-1.10*il,0.38*ia,0.18*ia,0.08*ia)
          || inCap(tx,ty,-0.55*il,0,-0.92*il,-0.02*ia,0.21*ia,0.145*ia);
    };
    fin=function(px,py){
      var lx=px-ix, ly=py-iy;
      return inTri(lx,ly,-0.72*il,-0.80*ib,-0.60*il,-2.30*ib,-0.28*il,-0.75*ib)
          || inTri(lx,ly,0.35*il,0.55*ib,-0.14*il,2.50*ib,-0.10*il,0.50*ib)
          || inTri(lx,ly,-0.60*il,0.75*ib,-0.45*il,2.00*ib,-0.30*il,0.80*ib);
    };
    mask=function(px,py){ return body(px,py)||tail(px,py)||fin(px,py); };
    var topY=[], botY=[], xx, yy, t2, b2;
    for(xx=0;xx<W;xx++){
      t2=-1; b2=-1;
      for(yy=0;yy<H;yy++) if(body(xx,yy)){ if(t2<0) t2=yy; b2=yy; }
      topY[xx]=t2; botY[xx]=b2;
    }
    for(y=1;y<H-2;y++) for(x=3;x<W-2;x++){
      if(!mask(x,y)) continue;
      edge=!mask(x-1,y)||!mask(x+1,y)||!mask(x,y-1)||!mask(x,y+1);
      if(edge) col=((x+y)&3)===0?'#f2eed4':'#b9bd9c';
      else if(body(x,y)){
        var ty=topY[x], by=botY[x], mid=(ty+by)/2, half=Math.max(1,(by-ty)/2), ey=(y-mid)/half;
        var lxb=x-ix;
        var sc=lxb>=(-0.05*il-irx+0.06*il)&&lxb<=(0.50*il+ishift);
        if(sc&&y===ty+1&&(x&1)===0) col='#efe9cf';
        else if(sc&&y===Math.round(mid)&&(x&1)===0&&y>ty+1&&y<by) col='#d6d6b8';
        else if(sc&&y===by-1&&(x%3)===0&&y>ty+1&&y<Math.round(mid)) col='#9aa383';
        else{
          col=ey<-0.28?'#646845':(ey>0.42?'#8b8f76':'#3f4b3b');
          if((x%4)===1&&Math.abs(ey)<0.72) col='#58624a';
        }
      } else if(tail(x,y)) col=((x+y)%3===0)?'#3a4536':'#2a3529';
      else col=((x+y)&1)===0?'#364231':'#283327';
      P(x,y,col);
    }
    var exEye=ix+Math.round(il*0.55+ishift), eyEye=iy+Math.round(-ib*0.35);
    P(exEye,eyEye,'#f8fbff'); P(exEye+1,eyEye,'#f8fbff'); P(exEye,eyEye+1,'#f8fbff'); P(exEye+1,eyEye+1,'#0a0c14');
  } else if(id===3){
    /* 小丑鱼：圆润身体 + 三条带深色边的白环纹 + 圆扇形尾 */
    body=function(px,py){ var dx=(px-19.5)/7.4, dy=(py-9)/4.4; return dx*dx+dy*dy<=1; };
    tail=function(px,py){ var dx=(px-10.5)/3.2, dy=(py-9)/2.6; return dx*dx+dy*dy<=1; };
    fin=function(px,py){ return inTri(px,py,14,6.5,19,2.8,26,6.5)||inTri(px,py,15,11.5,17,14.5,20,11.8); };
    mask=function(px,py){ return body(px,py)||tail(px,py)||fin(px,py); };
    for(y=1;y<H-2;y++) for(x=3;x<W-2;x++){
      if(!mask(x,y)) continue;
      edge=!mask(x-1,y)||!mask(x+1,y)||!mask(x,y-1)||!mask(x,y+1);
      if(edge) col=((x+y)&3)===0?'#fff8e6':'#ffe3b0';
      else if(body(x,y)){
        var cy=(y-9)/4.4;
        var xb=x+Math.round((y-9)*0.15);
        var white=(xb===16||xb===17||xb===21||xb===22||xb===26);
        var border=(xb===15||xb===18||xb===20||xb===23||xb===25||xb===27);
        if(white) col='#f7f3e6';
        else if(border) col='#2a1a12';
        else{
          col=cy<-0.3?'#ff7a1f':(cy>0.42?'#ffb25c':'#ff8c2a');
          if((x+y*2)%5===0&&Math.abs(cy)<0.6) col='#ff9d3c';
        }
      } else if(tail(x,y)) col=((x+y)%3===0)?'#e06a1c':'#ff8f33';
      else col=((x+y)&1)===0?'#d95f18':'#ff8426';
      P(x,y,col);
    }
    P(24,7,'#f8fbff'); P(25,7,'#f8fbff'); P(24,8,'#f8fbff'); P(25,8,'#0a0c14');
  } else {
    /* 河豚：圆形黄褐身体 + 小刺 + 浅色腹部 + 大眼小嘴 */
    body=function(px,py){ var dx=(px-19.5)/5.8, dy=(py-9)/5.4; return dx*dx+dy*dy<=1; };
    tail=function(px,py){ return inTri(px,py,12,9,9,6.2,9,11.8); };
    fin=function(px,py){ return inTri(px,py,15,5,18,2.2,21,5.5)||inTri(px,py,15,13,18,16,21,12.6); };
    mask=function(px,py){ return body(px,py)||tail(px,py)||fin(px,py); };
    for(y=1;y<H-2;y++) for(x=3;x<W-2;x++){
      if(!mask(x,y)) continue;
      edge=!mask(x-1,y)||!mask(x+1,y)||!mask(x,y-1)||!mask(x,y+1);
      if(edge) col=((x+y)&3)===0?'#fff6d8':'#e8d29a';
      else if(body(x,y)){
        var py2=(y-9)/5.4;
        if(py2<-0.18) col=((x+y*2)%5===0)?'#7d6636':'#c7a55a';
        else if(py2>0.36) col=((x+y)%4===0)?'#dfcda2':'#ecdcb2';
        else col=((x+y*2)%6===0)?'#8a7038':'#b5944e';
      } else if(tail(x,y)) col=((x+y)&1)===0?'#a97a34':'#d3a052';
      else col=((x+y)&1)===0?'#c99546':'#b98a40';
      P(x,y,col);
    }
    var spikes=[[13,3],[22,3],[14,15],[23,15],[12,6],[26,6]];
    for(var s=0;s<spikes.length;s++) P(spikes[s][0],spikes[s][1],'#f8efd6');
    P(22,7,'#f8fbff'); P(23,7,'#f8fbff'); P(22,8,'#f8fbff'); P(23,8,'#0a0c14');
    P(23,11,'#4a3a20'); P(24,11,'#2c2213');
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
// 选择文件后解码图片/GIF 并显示范围框编辑器（不自动上传）
function loadPicFile(){
  var input=$('picFile');
  if(!input.files||input.files.length===0) return;
  var file=input.files[0];
  var name=(file.name||'').toLowerCase();
  var isGif=(name.length>4 && name.slice(-4)==='.gif') || file.type==='image/gif';
  picIsGif=false; picGifFrames=[]; picFrameDelays=[];
  if(isGif){
    toast('正在解析 GIF...');
    var reader=new FileReader();
    reader.onload=function(){
      try{
        var g=parseGif(reader.result);
        picGifFrames=g.frames;
        picFrameDelays=[];
        for(var i=0;i<g.frames.length;i++) picFrameDelays.push(g.frames[i].delayMs);
        var f0=g.frames[0];
        // 用第一帧生成预览图，供现有预览/缩放逻辑复用
        var tmp=document.createElement('canvas'); tmp.width=f0.w; tmp.height=f0.h;
        tmp.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(f0.rgba), f0.w, f0.h), 0, 0);
        var img=new Image();
        img.onload=function(){
          picIsGif=true;
          picImg=img;
          picBase=Math.max(PIC_BOX/img.width,PIC_BOX/img.height);
          picScale=1; picX=0; picY=0;
          var el=$('picZoom');
          el.value=100; $('v_picZoom').textContent='100%';
          fillRange(el);
          $('picEditor').style.display='block';
          drawPicPreview();
          var total=0; for(var i=0;i<picFrameDelays.length;i++) total+=picFrameDelays[i];
          toast('GIF 解析完成：'+picGifFrames.length+' 帧 / '+(total/1000).toFixed(1)+'s');
        };
        img.onerror=function(){ toast('GIF 预览生成失败'); };
        img.src=tmp.toDataURL('image/png');
      }catch(e){
        picIsGif=false; picGifFrames=[]; picFrameDelays=[];
        toast('GIF 解析失败：'+(e&&e.message?e.message:e));
      }
    };
    reader.onerror=function(){ toast('文件读取失败'); };
    reader.readAsArrayBuffer(file);
  } else {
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
// 图片/GIF 上传：静态图转 RGB565，GIF 转全局 256 色索引 + RLE 动画二进制
var picBusy=false;
function uploadPic(){
  if(picBusy) return;
  if(!picImg){ toast('请先选择图片'); return; }
  picBusy=true;
  try{
    if(picIsGif && picGifFrames.length>0){
      var n=picGifFrames.length;
      toast('正在处理 GIF（'+n+' 帧）...');
      // 第一遍：抽样收集所有帧颜色（最多 30000 个样本）
      var samples=[];
      var totalPix=n*240*240;
      var stride=Math.max(1, Math.ceil(totalPix/30000));
      for(var i=0;i<n;i++){
        var rgba=renderGifFrameTo240(picGifFrames[i]);
        for(var p=0;p<rgba.length && samples.length<30000;p+=4*stride){
          samples.push((rgba[p]<<16)|(rgba[p+1]<<8)|rgba[p+2]);
        }
      }
      var palette=medianCut(samples.length?samples:[[0,0,0]],256);
      // 第二遍：逐帧转索引 + RLE 压缩并组装二进制（超容量自动抽帧）
      var capacity=(st&&st.status&&st.status.partitionSize)?st.status.partitionSize:(1024*1024);
      var result=buildGifBinary(n, function(i){ return renderGifFrameTo240(picGifFrames[i]); }, picFrameDelays, palette, capacity);
      if(!result){ picBusy=false; toast('GIF 体积超出存储容量，请换更短的 GIF'); return; }
      var out=result.data;
      toast((result.trimmed?'体积超限已自动抽帧，':'')+result.frames+' 帧 / '+(out.length/1024).toFixed(0)+'KB，上传中...');
      var fd2=new FormData();
      fd2.append('file',new Blob([out],{type:'application/octet-stream'}),'gif.anim');
      fetch('/api/image?size='+out.length,{method:'POST',body:fd2}).then(function(r){return r.json();}).then(function(r){
        picBusy=false;
        if(r&&r.ok){ toast('GIF 已上传：'+r.frames+' 帧循环播放'); markDirty('scene',2); refresh(); }
        else { toast('上传失败：'+(r&&r.msg?r.msg:'数据无效')); }
      }).catch(function(){ picBusy=false; toast('上传失败，请检查连接'); });
    } else {
      var c=document.createElement('canvas'); c.width=240; c.height=240;
      var ctx=c.getContext('2d');
      ctx.fillStyle='#000'; ctx.fillRect(0,0,240,240);
      var s=picBase*picScale, w=picImg.width*s, h=picImg.height*s;
      ctx.drawImage(picImg,120+picX-w/2,120+picY-h/2,w,h);
      var d=ctx.getImageData(0,0,240,240).data;
      var payload=new Uint8Array(240*240*2),o=0;
      for(var i=0;i<d.length;i+=4){
        var v=((d[i]&0xF8)<<8)|((d[i+1]&0xFC)<<3)|(d[i+2]>>3);
        payload[o++]=v>>8; payload[o++]=v&0xFF;
      }
      // 组装新静态图格式：32 字节固定头 + 115200 字节 RGB565
      var out=new Uint8Array(GIF_HDR+payload.length);
      var magic='CAIM001S';
      for(var i=0;i<8;i++) out[i]=magic.charCodeAt(i);
      var total=out.length;
      out[8]=total>>>24; out[9]=(total>>>16)&255; out[10]=(total>>>8)&255; out[11]=total&255;
      out.set(payload,GIF_HDR);
      var fd=new FormData();
      fd.append('file',new Blob([out],{type:'application/octet-stream'}),'pic.raw');
      toast('正在上传...');
      fetch('/api/image?size='+out.length,{method:'POST',body:fd}).then(function(r){return r.json();}).then(function(r){
        picBusy=false;
        if(r&&r.ok){ toast('图片已上传并显示'); markDirty('scene',2); refresh(); }
        else { toast('上传失败：'+(r&&r.msg?r.msg:'数据无效')); }
      }).catch(function(){ picBusy=false; toast('上传失败，请检查连接'); });
    }
  }catch(e){ picBusy=false; toast('图片处理失败：'+(e&&e.message?e.message:e)); }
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
  // 鱼的数量滑块最大值跟随鱼群总数上限
  var fcEl=document.querySelector('input[type=range][data-key="fishCount"]');
  if(fcEl&&s.fishLimit){ fcEl.max=s.fishLimit; fillRange(fcEl); }
  // 开关
  var sw=['autoCarousel','waterMonitor','autoCull','autoBreed','tiltInvert'];
  for(var j=0;j<sw.length;j++){ $(sw[j]).checked=!!s[sw[j]]; }
  // 鱼种选择：普通鱼位掩码 + 彩蛋鱼总开关（bit2）
  var spEls=document.querySelectorAll('#spList input[data-sp]');
  for(var si=0;si<spEls.length;si++){
    var bit=parseInt(spEls[si].getAttribute('data-sp'),10);
    spEls[si].checked=(s.speciesMask&(1<<bit))!==0;
  }
  var beEl=$('bonusEnable');
  if(beEl) beEl.checked=(s.speciesMask&4)!==0;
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
  if(stt.hasImage){
    if(stt.picAnimated){ $('picState').textContent='GIF 动画：'+stt.picFrames+' 帧 · '+(stt.picDurationMs/1000).toFixed(1)+'s · 循环播放'; }
    else{ $('picState').textContent='已保存静态图片（240x240 RGB565）'; }
  } else { $('picState').textContent='尚未上传图片'; }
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
    var speciesName=['霓虹鱼','天使鱼','中华鲟','小丑鱼','河豚'];
    for(var k=0;k<fish.length;k++){
      var f=fish[k];
      html+='<div class="fish"><b>#'+f.id+'</b>'+
        '<span class="tag sp">'+(speciesName[f.species]||'未知')+'</span>'+
        '<span class="tag">'+stageName[f.stage]+'</span>'+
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
bindSliders(); bindSwitches(); bindSpecies(); drawSpeciesIcons(); bindPicEditor();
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
