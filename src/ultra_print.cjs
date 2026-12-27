// Run after ultra_wave.py -- 16000 5.0 12. Inputs are four Cycles passes
// and two full-resolution RGBA elements. Original plates are kept intact.
const fs = require('node:fs');
const path = require('node:path');
const sharp = require('sharp');
sharp.cache(false);
sharp.concurrency(6);
const root = path.dirname(__dirname);
const work = name => path.join(root, 'work', name);
const w = 16000, h = w * 1.5;
const zoom = w / 8000;
const options = {limitInputPixels:w*h};
const destination = path.join(root, '01 回声·超清版.png');
const output = process.argv.includes('--print');
const rgb = {width:w, height:h, channels:3};
const {cos, sin, round, exp, max, min} = Math;
function focus(sign) {
  return [w * (.5 + sign * .178 * cos(.604)), w * (.75 - .063 - sign * .178 * sin(.604))];
}
const [ax, ay] = focus(-1), [bx, by] = focus(1);
function ease(x) {
  const s = max(0,min(1,x));
  return s*s*(3-2*s);
}

// Read the series' geometric title strokes directly from the original type master.
function lettering() {
  const master = fs.readFileSync(path.join(__dirname, 'titles.py'), 'utf8');
  const strokes = [...'回声'].map((key, i) => {
    const data = master.split("'"+key+"':[")[1].split(']')[0];
    const lines = [...data.matchAll(/\(([\d,]+)\)/g)].map(m =>
      '<polyline points="'+m[1]+'"/>').join('');
    return '<g transform="translate('+(30+i*717)+' 11) scale(3.695 3.47)">'+lines+'</g>';
  }).join('');
  const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="2288" height="1178" viewBox="0 0 1144 589" fill="none" stroke="#fff6df">'+
    '<g stroke-width="6.6" stroke-linejoin="round">'+strokes+'</g>'+
    '<g stroke-width="16" transform="translate(154 505)">'+
    '<path d="M66 7H8V75H66 M8 40H60 M322 15C300 -5 235 -2 235 41C235 84 298 88 322 66 M493 0V82M566 0V82M493 40H566"/>'+
    '<ellipse cx="779" cy="41" rx="49" ry="34"/></g></svg>';
  return {input:Buffer.from(svg), left:3428*zoom, top:10818*zoom};
}

// Film response. Evaluate the optical diffusion at a lower spatial frequency
// to keep individual particle edges intact in the 384 MP plate.
async function exposure(){
  const scene = Buffer.allocUnsafe(w*h*3);
  const size = w*h*3/4;
  for(let i=0;i<4;i++){
    const {data, info} = await sharp(work('ultra-band-'+i+'.png')).removeAlpha().raw().toBuffer({resolveWithObject:true});
    if(info.width!==w||info.height!==h/4||data.length!==size) throw Error('Wrong wave band '+i);
    data.copy(scene,size*i);
    console.log('Band '+i+' read');
  }
  const small = await sharp(scene,{raw:rgb,...options}).resize(1600).raw().toBuffer();
  const lobes = new Float32Array(small.length);
  for (const [sigma,factor] of [[2.4,.23],[13,.41],[43,.33]]) {
    const plane = await sharp(small,{raw:{width:1600,height:2400,channels:3}}).blur(sigma).raw().toBuffer();
    for(let j=0;j<plane.length;j++) lobes[j]+=max(0,plane[j]-13)*factor;
  }
  const curve=Float32Array.from({length:8192},(_,i)=>{
    const f=i/10;
    return f<177?f:255-78*exp((177-f)/86);
  });
  const gx = (x,s) => Float32Array.from({length:w},(_,i)=>exp(-.5*((i-x)/s)**2));
  const blue=gx(ax,265*zoom), gold=gx(bx,259*zoom), center=gx(3995*zoom,585*zoom);
  let seed=924362;
  for (let y=0,k=0;y<h;y++){
    const sy=max(0,min(2398.999,(y+.5)/(5*zoom)-.5)), iy=sy|0, fy=sy-iy;
    const shade=1-.91*ease((y/h-.776)/.19);
    const vy=(y/h-.475)**2*1.88;
    const ca=exp(-.5*((y-ay)/(348*zoom))**2), cb=exp(-.5*((y-by)/(240*zoom))**2);
    const cc=exp(-.5*((y-5500*zoom)/(456*zoom))**2);
    for (let x=0;x<w;x++){
      const sx=max(0,min(1598.999,(x+.5)/(5*zoom)-.5)),ix=sx|0,fx=sx-ix;
      const a=blue[x]*ca, b=gold[x]*cb, c=center[x]*cc;
      const p=3*(iy*1600+ix);
      const radius=(x/w-.5)**2*2.55+vy;
      const gain=1.058*shade*(1-.29*radius*radius)*(1+.057*c);
      seed=(Math.imul(1664525,seed)+1013904223)>>>0;
      const grain=((seed>>>24)+(seed&255)-255)*.008;
      for(let f=0;f<3;f++,k++){
        const u=p+f,v=u+4800;
        const glow=(lobes[u]*(1-fx)+lobes[u+3]*fx)*(1-fy)+(lobes[v]*(1-fx)+lobes[v+3]*fx)*fy;
        const room=f===0?1.35+a*1.8+b*27:f===1?1.6+a*12+b*11:3.0+a*25+b*3;
        const linear=(scene[k]+glow)*gain+room;
        scene[k]=min(255,max(0,round(curve[min(8191,round(10*linear))]+grain)));
      }
    }
  }
  return scene;
}
// Reflected light from the two particle fields. Fold shadows receive mostly
// skylight from the near field; acute fabric highlights keep the far key.
function relight(layer, info, human){
  const {width,height}=info;
  function sample(x,y){
    if(x<0||x>=width||y<0||y>=height)return 0;
    return layer[4*(y*width+x)+3]/255;
  }
  const response=v=>round(max(0,v<223?v:255-32*exp((223-v)/32)));
  for(let y=0,p=0;y<height;y++)for(let x=0;x<width;x++,p+=4){
    if(layer[p+3]===0)continue;
    const r=layer[p],g=layer[p+1],b=layer[p+2],u=x/width,v=y/height;
    const l=.24*r+.66*g+.10*b;
    const le=1-(.46*sample(x-4*zoom,y+2*zoom)+.32*sample(x-12*zoom,y+8*zoom)+.22*sample(x-28*zoom,y+21*zoom));
    const ri=1-(.53*sample(x+3*zoom,y-3*zoom)+.25*sample(x+10*zoom,y-11*zoom)+.22*sample(x+21*zoom,y-24*zoom));
    if(human){
      const key=ease((l+26*(u-v)-117)/92), deep=ease((l-10)/108);
      const shadow=(1-key)*deep;
      const lift=ease((u-.53)/.4)*ease((.43-v)/.21);
      const bounce=le*(.36+.83*ease((b-r+19)/70))*(.45+.55*deep);
      const edge=ri*(.48+.52*lift)*deep;
      const ambient=.17+.83*ease((l-8)/82);
      const lum=1.025-.125*shadow-.09*(1-deep)+.06*key;
      const warmRim=ease((.5-v)/.45)*ease((u-.16)/.5)*deep;
      layer[p]=response(r*(lum-.167*shadow-.07*(1-key)*ambient*(1-u)) + 37*edge+5*bounce+16*warmRim);
      layer[p+1]=response(g*(lum+.04*shadow)+44*bounce+28*edge+lift*14*deep);
      layer[p+2]=response(b*(lum+.198*shadow+.074*ambient)+80*bounce+23*edge+lift*25*deep);
    } else {
      const spec=ease((l-75)/95), low=ease((l-3)/57);
      const ice=le*ease((.54-u)/.5)*low, heat=ri*(.4+.6*(1-v))*low;
      layer[p]=response(r*(1.15+.16*spec)+31*heat+7*ice);
      layer[p+1]=response(g*(1.08+.18*spec)+16*heat+23*ice);
      layer[p+2]=response(b*(.95+.32*spec)+9*heat+42*ice);
    }
  }
}
async function actor(file, width, angle, x, y){
  const asset=await sharp(work(file)).resize(width).png().toBuffer();
  const {data,info} = await sharp(asset).rotate(angle,{background:'#00000000'})
    .ensureAlpha().raw().toBuffer({resolveWithObject:true});
  relight(data,info,angle===0);
  return {input:data,raw:{width:info.width,height:info.height,channels:4},
    left:round(x-info.width/2),top:round(y-info.height/2)};
}
async function run(){
  if(output && fs.existsSync(destination)) throw Error('Existing print: '+destination);
  const plates=[
    await actor('echo-eva.png',558*zoom,0,ax-12*zoom,ay+47*zoom),
    await actor('echo-amber.png',659*zoom,-16,bx-12*zoom,by+14*zoom),
    lettering()
  ];
  const light=await exposure();
  const poster=await sharp(light,{raw:rgb,...options}).composite(plates).raw().toBuffer({resolveWithObject:true});
  const page=()=>sharp(poster.data,{...options,raw:{width:w,height:h,channels:poster.info.channels}}).removeAlpha();
  const proof=(im,f)=>im.jpeg({quality:97,chromaSubsampling:'4:4:4'}).toFile(work(f+'.jpg'));
  await proof(page().resize(1200),'ultra-full');
  await proof(page().extract({left:4840,top:11650,width:1600,height:1930}),'ultra-human');
  console.log('Proofs complete');
  if(output){
    const info=await page().withMetadata({density:300}).png({compressionLevel:4}).toFile(destination);
    console.log(destination,info);
  }
}
run().catch(e=>{console.error(e);process.exitCode=1});
