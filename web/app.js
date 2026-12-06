(function(){
'use strict';
const APP='tresses';
const $=id=>document.getElementById(id);
const clamp01=v=>v<0?0:v>1?1:v;
const NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const nn=n=>NN[((Math.round(n)%12)+12)%12]+(Math.floor(Math.round(n)/12)-1);
const ENGINES=['VA + filter','Phase distortion','6-op FM I','6-op FM II','6-op FM III','Wave terrain','String machine','Chiptune',
  'Virtual analog','Waveshaper','2-op FM','Formant','Harmonic','Wavetable','Chords','Speech',
  'Swarm','Filtered noise','Particles','Inharmonic string','Modal resonator','Kick','Snare','Hi-hat'];
const BANKCOL=['#f0993c','#2fb8c4','#dc3b63'];
const K={freq:0,harmonics:1,timbre:2,morph:3,fmAmt:4,timbreAmt:5,morphAmt:6,engine:7,decay:8,colour:9,gateMode:10,bend:11};

const DEF={freq:0,harmonics:.5,timbre:.5,morph:.5,fmAmt:0,timbreAmt:0,morphAmt:0,engine:8,decay:.5,colour:.5,lpg:true,
  outA:true,outB:true,vol:.8,oct:0,midiIn:''};
let P;
try{P=Object.assign(JSON.parse(JSON.stringify(DEF)),JSON.parse(localStorage.getItem(APP)||'{}'));}catch(e){P=JSON.parse(JSON.stringify(DEF));}
let saveT=0;function save(){clearTimeout(saveT);saveT=setTimeout(()=>{try{localStorage.setItem(APP,JSON.stringify(P));}catch(e){}},300);}

/* ---------- audio ---------- */
let ctx=null,node=null,analyser=null,lastNote=null,gateOn=false,activeEngine=P.engine;
const WASM_B64='__WASM__';
const WORKLET_SRC=__WORKLET__;
function b64(s){const b=atob(s),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);return u.buffer;}
function status(t,err){const s=$('status');s.textContent=t;s.className=err?'err':'';}
function post(m){if(node)node.port.postMessage(m);}
function setP(key,v){P[key]=v;post({t:'p',id:K[key],v});}
function sendOut(){post({t:'out',a:P.outA,b:P.outB,vol:P.vol});}
function pushAll(){['freq','harmonics','timbre','morph','fmAmt','timbreAmt','morphAmt','engine','decay','colour'].forEach(k=>post({t:'p',id:K[k],v:P[k]}));
  post({t:'p',id:K.gateMode,v:P.lpg?1:0});sendOut();}
let starting=null;
function ensureAudio(){
  if(ctx){if(ctx.state!=='running')ctx.resume();return Promise.resolve();}
  if(starting)return starting;
  starting=(async()=>{
    try{
      const AC=window.AudioContext||window.webkitAudioContext;
      ctx=new AC({latencyHint:'interactive'});
      const url=URL.createObjectURL(new Blob([WORKLET_SRC],{type:'text/javascript'}));
      await ctx.audioWorklet.addModule(url);
      node=new AudioWorkletNode(ctx,'tresses',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:{wasm:b64(WASM_B64)}});
      node.port.onmessage=ev=>{if(ev.data.engine!=null)activeEngine=ev.data.engine;};
      analyser=ctx.createAnalyser();analyser.fftSize=2048;
      node.connect(analyser);analyser.connect(ctx.destination);
      pushAll();
      if(ctx.state!=='running')await ctx.resume();
      status(P.lpg?'Sound on. Play the keys; each note pings the low-pass gate.':'Sound on. Drone mode: the voice plays continuously.');
    }catch(e){status('Audio could not start: '+e.message,true);ctx=null;}
  })();
  return starting;
}
['pointerdown','keydown'].forEach(t=>addEventListener(t,()=>ensureAudio(),{capture:true}));

const held=[];
function noteOn(n,vel){ensureAudio().then(()=>post({t:'note',n,vel:vel==null?1:vel}));const i=held.indexOf(n);if(i>=0)held.splice(i,1);held.push(n);lastNote=n;gateOn=true;renderAll();show('NOTE',nn(n));}
function noteOff(n){const i=held.indexOf(n);if(i>=0)held.splice(i,1);
  if(held.length){const m=held[held.length-1];post({t:'note',n:m,vel:1});lastNote=m;}else if(!playHeld){post({t:'off'});gateOn=false;}}
let playHeld=false;
function playDown(){playHeld=true;const n=lastNote!=null?lastNote:60;ensureAudio().then(()=>post({t:'note',n,vel:1}));lastNote=n;gateOn=true;show('PLAY',nn(n));}
function playUp(){playHeld=false;if(!held.length){post({t:'off'});gateOn=false;}}
function trig(){playDown();setTimeout(playUp,40);}

/* ---------- MIDI in (Chrome / Edge) ---------- */
let midi=null,midiPort=null;
function fillMidi(){
  const s=$('midiIn');s.innerHTML='';s.add(new Option(midi?'MIDI in — none':'MIDI in — n/a',''));
  if(midi)midi.inputs.forEach(p=>s.add(new Option(p.name,p.id)));
  if(midi&&!P.midiIn&&midi.inputs.size)P.midiIn=midi.inputs.values().next().value.id;
  s.value=midi&&midi.inputs.get(P.midiIn)?P.midiIn:'';bindMidi();
}
function bindMidi(){
  if(midiPort)midiPort.onmidimessage=null;
  midiPort=midi&&P.midiIn?midi.inputs.get(P.midiIn)||null:null;
  if(midiPort)midiPort.onmidimessage=ev=>{
    const [s,a,b]=ev.data,t=s&0xF0;
    if(t===0x90&&b>0)noteOn(a,b/127);
    else if(t===0x80||(t===0x90&&b===0))noteOff(a);
    else if(t===0xE0){const v=((b<<7)|a)-8192;post({t:'p',id:K.bend,v:v/8192*2});}
    else if(t===0xB0&&a===1){setP('morph',b/127);renderAll();}
  };
}
$('midiIn').onchange=e=>{P.midiIn=e.target.value;save();bindMidi();};
if(navigator.requestMIDIAccess)navigator.requestMIDIAccess().then(m=>{midi=m;m.onstatechange=fillMidi;fillMidi();},()=>fillMidi());else fillMidi();

/* ---------- panel (800 x 1697, fitted to the panel file's drill layer) ---------- */
const PW=800,PH=1697;
const panel=$('panel');
const renders=[];
function renderAll(){renders.forEach(f=>f());info();}
let readT=0;
function show(l,v){$('rl').textContent=l;$('rv').textContent=v;clearTimeout(readT);readT=setTimeout(idleRead,2400);}
function idleRead(){$('rl').textContent='ENGINE '+(P.engine+1);$('rv').textContent=ENGINES[P.engine];}
const bankOf=e=>Math.floor(e/8);
function info(){
  const sep='<i>/</i>';
  $('info').innerHTML=[ENGINES[P.engine],['newer','classic','noise & drums'][bankOf(P.engine)],P.lpg?'low-pass gate':'drone',lastNote!=null?nn(lastNote):'C4'].join(sep);
  $('rs').innerHTML='HARMONICS <b>'+Math.round(P.harmonics*100)+'%</b>';
  $('rs2').innerHTML='DECAY <b>'+Math.round(P.decay*100)+'%</b>';
  $('bankF').innerHTML='BANK <b>'+['ORANGE','TEAL','RED'][bankOf(P.engine)]+'</b>';
}
/*@KIT*/
const pct=v=>Math.round(v*100)+'%';
const pk=(key,o)=>Object.assign({get:()=>P[key],set:v=>setP(key,v),def:DEF[key]},o);

// hardware
const JX=[97.6,248.7,399.8,550.8,701.9];
JX.forEach(x=>{hwEl('jk',x,1273.4,52);hwEl('jk',x,1466.1,52);});
hwEl('pbn',341,225.1,31);hwEl('pbn',458.5,225.1,31);
const LEDY=[326.1,397.4,468.7,540,611.3,682.6,753.9,825.1];
LEDY.forEach(y=>hwEl('ledh',399.8,y,14));
screws([[99,39,13],[702.1,39,-21],[99,1656.1,37],[702.1,1656.2,-4]],28);

// knobs
knob(panel,pk('freq',{x:161,y:384.8,r:118,min:-1,max:1,step:.001,label:'FREQUENCY',def:0,fmt:v=>{const n=60+v*48;return nn(n)+' '+((n-Math.round(n))*100>=0?'+':'')+Math.round((n-Math.round(n))*100)+' ct';}}));
knob(panel,pk('harmonics',{x:638.6,y:384.8,r:118,min:0,max:1,step:.001,label:'HARMONICS',fmt:pct}));
knob(panel,pk('timbre',{x:144.5,y:745.3,r:90,min:0,max:1,step:.001,label:'TIMBRE',fmt:pct}));
knob(panel,pk('morph',{x:655,y:745.3,r:90,min:0,max:1,step:.001,label:'MORPH',fmt:pct}));
[['timbreAmt',144.4,'TIMBRE ← ENVELOPE'],['fmAmt',399.7,'FM ← ENVELOPE'],['morphAmt',655,'MORPH ← ENVELOPE']].forEach(([k,x,l])=>{
  const el=knob(panel,pk(k,{x,y:1063.5,r:54,min:-1,max:1,step:.01,label:l,def:0,fmt:v=>(v>0?'+':'')+Math.round(v*100)+'%'}));el.classList.add('trim');});

// engine select: buttons, LEDs, icons
function setEngine(e){P.engine=e;post({t:'p',id:K.engine,v:e});save();renderAll();show('ENGINE '+(e+1),ENGINES[e]);}
function bankStep(bank){const e=P.engine;setEngine(bankOf(e)===bank?bank*8+((e%8)+1)%8:bank*8);}
function btn(x,bank){const h=hot(x,225.1,34,'btn',null,'Engine');let t=0,long=false;
  h.addEventListener('pointerdown',()=>{long=false;t=setTimeout(()=>{long=true;bankStep(0);},600);});
  h.addEventListener('pointerup',()=>{clearTimeout(t);if(!long)bankStep(bank);});
  h.addEventListener('pointerleave',()=>clearTimeout(t));}
btn(341,1);btn(458.5,2);
const leds=LEDY.map(y=>led(399.8,y,16));
LEDY.forEach((y,i)=>{
  hot(344,y,24,'',()=>setEngine(8+i),ENGINES[8+i]);
  hot(456,y,24,'',()=>setEngine(16+i),ENGINES[16+i]);
  hot(399.8,y,20,'',()=>setEngine(bankOf(P.engine)*8+i),'Engine');
});
const iconRings=LEDY.map(y=>[ring(344,y,24),ring(456,y,24)]);
renders.push(()=>{const b=bankOf(P.engine),r=P.engine%8;iconRings.forEach((pair,i)=>{setRing(pair[0],BANKCOL[1],b===1&&i===r);setRing(pair[1],BANKCOL[2],b===2&&i===r);});});

// jacks: TRIG, LEVEL (LPG), OUT, AUX
const jr=JX.map(x=>{const r=ring(x,1466.1,46);r.classList.add('jack');return r;});
hot(JX[0],1466.1,48,'',()=>trig(),'Trigger');
hot(JX[1],1466.1,48,'',()=>toggleLpg(),'Low-pass gate on / off (drone)');
hot(JX[2],1466.1,48,'',()=>{lastNote=60;show('V/OCT','reset to C4');},'Reset pitch');
hot(JX[3],1466.1,48,'',()=>{P.outA=!P.outA;sendOut();save();renderAll();},'OUT');
hot(JX[4],1466.1,48,'',()=>{P.outB=!P.outB;sendOut();save();renderAll();},'AUX');
function toggleLpg(){P.lpg=!P.lpg;post({t:'p',id:K.gateMode,v:P.lpg?1:0});save();renderAll();show('LOW-PASS GATE',P.lpg?'ON · notes ping it':'OFF · drone');}
let trigT=0;
renders.push(()=>{setRing(jr[1],'#f0993c',P.lpg);setRing(jr[3],'#16968c',P.outA);setRing(jr[4],'#6a4fd6',P.outB);$('lpg').classList.toggle('on',P.lpg);});

/* ---------- side panel ---------- */
[0,1,2].forEach(b=>chips($('eng'+b),ENGINES.slice(b*8,b*8+8).map((n,i)=>[b*8+i,n]),()=>P.engine,setEngine));
sideKnob('VOLUME',{min:0,max:1,step:.01,get:()=>P.vol,set:v=>{P.vol=v;sendOut();},def:DEF.vol,fmt:pct},'#16968c');
sideKnob('DECAY',pk('decay',{min:0,max:1,step:.01,fmt:pct}),'#6a4fd6');
sideKnob('LPG COLOUR',pk('colour',{min:0,max:1,step:.01,fmt:v=>v<.2?'VCA':v>.8?'VCF':pct(v)}),'#1fa9c2');
const playBtn=$('play');
playBtn.addEventListener('pointerdown',e=>{e.preventDefault();playBtn.setPointerCapture(e.pointerId);playBtn.classList.add('on');playDown();});
['pointerup','pointercancel'].forEach(t=>playBtn.addEventListener(t,()=>{playBtn.classList.remove('on');playUp();}));
$('lpg').onclick=()=>toggleLpg();

/* ---------- keyboard ---------- */
const kb=$('kb'),keyEls={};
const WH=[0,2,4,5,7,9,11],BK={1:0,3:1,6:3,8:4,10:5};
function buildKb(){
  kb.innerHTML='';const base=48+12*P.oct;
  for(let o=0;o<2;o++)WH.forEach(s=>{const n=base+o*12+s,k=document.createElement('div');k.className='wk';k.dataset.n=n;if(s===0)k.innerHTML='<span>'+nn(n)+'</span>';kb.appendChild(k);keyEls[n]=k;});
  const top=base+24,k=document.createElement('div');k.className='wk';k.dataset.n=top;k.innerHTML='<span>'+nn(top)+'</span>';kb.appendChild(k);keyEls[top]=k;
  for(let o=0;o<2;o++)Object.entries(BK).forEach(([s,i])=>{const n=base+o*12+ +s,k=document.createElement('div');k.className='bk';k.dataset.n=n;k.style.left='calc('+((o*7+i+1)/15*100)+'% - 3.1%)';kb.appendChild(k);keyEls[n]=k;});
  $('octV').textContent=(P.oct>0?'+':'')+P.oct;
}
const ptrNote={};
kb.addEventListener('pointerdown',e=>{const k=e.target.closest('[data-n]');if(!k)return;e.preventDefault();kb.setPointerCapture(e.pointerId);const n=+k.dataset.n;ptrNote[e.pointerId]=n;k.classList.add('dn');noteOn(n);});
const kbUp=e=>{const n=ptrNote[e.pointerId];if(n==null)return;delete ptrNote[e.pointerId];if(keyEls[n])keyEls[n].classList.remove('dn');noteOff(n);};
kb.addEventListener('pointerup',kbUp);kb.addEventListener('pointercancel',kbUp);
$('octDn').onclick=()=>{P.oct=Math.max(-3,P.oct-1);save();buildKb();};
$('octUp').onclick=()=>{P.oct=Math.min(3,P.oct+1);save();buildKb();};
const KEYMAP={KeyA:0,KeyW:1,KeyS:2,KeyE:3,KeyD:4,KeyF:5,KeyT:6,KeyG:7,KeyY:8,KeyH:9,KeyU:10,KeyJ:11,KeyK:12,KeyO:13,KeyL:14,KeyP:15,Semicolon:16};
const keyNote={};
addEventListener('keydown',e=>{
  if(e.repeat||e.metaKey||e.ctrlKey||e.altKey||e.target.tagName==='SELECT')return;
  if(e.code==='Space'){e.preventDefault();playBtn.classList.add('on');playDown();return;}
  if(e.code==='KeyZ'){P.oct=Math.max(-3,P.oct-1);save();buildKb();return;}
  if(e.code==='KeyX'){P.oct=Math.min(3,P.oct+1);save();buildKb();return;}
  if(e.code in KEYMAP){const n=60+12*P.oct+KEYMAP[e.code];keyNote[e.code]=n;if(keyEls[n])keyEls[n].classList.add('dn');noteOn(n);}
});
addEventListener('keyup',e=>{
  if(e.code==='Space'){playBtn.classList.remove('on');playUp();return;}
  const n=keyNote[e.code];if(n==null)return;delete keyNote[e.code];if(keyEls[n])keyEls[n].classList.remove('dn');noteOff(n);
});

/* ---------- scope + LEDs ---------- */
const sc=$('scope'),sctx=sc.getContext('2d');let buf=null;
function fitViz(){const r=devicePixelRatio||1;sc.width=sc.clientWidth*r;sc.height=sc.clientHeight*r;}
addEventListener('resize',fitViz);fitViz();
function frame(){
  const W=sc.width,H=sc.height;sctx.clearRect(0,0,W,H);
  if(analyser){if(!buf)buf=new Float32Array(analyser.fftSize);analyser.getFloatTimeDomainData(buf);
    let z=0;for(let i=1;i<buf.length/2;i++)if(buf[i-1]<0&&buf[i]>=0){z=i;break;}
    sctx.strokeStyle='#6a4fd6';sctx.lineWidth=1.6*(devicePixelRatio||1);sctx.beginPath();
    const N=Math.min(1024,buf.length-z);for(let i=0;i<N;i++){const x=i/N*W,y=H/2-buf[z+i]*H*.45;i?sctx.lineTo(x,y):sctx.moveTo(x,y);}sctx.stroke();}
  const e=P.engine,b=bankOf(e),r=e%8;
  leds.forEach((l,i)=>setLed(l,BANKCOL[b],i===r?1:0));
  jr[0].style.setProperty('--c','#7ee0a8');jr[0].style.opacity=gateOn?.9:0;
  requestAnimationFrame(frame);
}
buildKb();renderAll();idleRead();requestAnimationFrame(frame);
})();
