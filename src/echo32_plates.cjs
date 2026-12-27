// Full resolution foreground renderer. No need for a full 32k RGBA canvas.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const sharp = require('sharp');
const work = name => path.join(__dirname,'..','work','plate32'+name);
const {sin,cos,exp,abs,min,max,floor,round,imul,sqrt} = Math;
const types = ['human','amber','title'];

async function loadActors() {
  // Reuse the exact material response and type outlines from the 16k master.
  const file = path.join(__dirname,'ultra_print.cjs');
  const master = fs.readFileSync(file,'utf8');
  const end = master.indexOf('  const light=await exposure();');
  assert(end>master.indexOf('  const plates=[') && end>0);
  const code = master.slice(0,end)
    .replace('const w = 16000,','const w = 32000,')
    .replace('width="2288" height="1178"', 'width="4576" height="2356"')
    + 'return {plates,w,h}; } run();';
  const {plates,w,h}=await vm.runInNewContext(code,{require,__dirname,Buffer,process:{argv:[]}},{filename:file});
  assert(w===32000 && h===48000 && plates.length===3);
  const {data,info}=await sharp(plates[2].input).ensureAlpha().raw().toBuffer({resolveWithObject:true});
  assert(info.width===4576 && info.height===2356 && info.channels===4);
  Object.assign(plates[2],{input:data,raw:{width:info.width,height:info.height,channels:4}});
  return plates;
}

function sat(f) { return max(0,min(1,f)); }
function ease(t) { const f=sat(t); return f*f*(3-2*f); }
function hash(x,y) {
  let a=imul(x,0x9e3779b1)^imul(y,0x85ebca77);
  a=imul(a^(a>>>16),0x21f0aaad);
  a=imul(a^(a>>>15),0x735a2d97);
  return ((a^(a>>>15))>>>0)/2147483648-1;
}
function noise(x,y) {
  const i=floor(x),j=floor(y),u=ease(x-i),v=ease(y-j);
  return ((1-u)*hash(i,j)+u*hash(i+1,j))*(1-v)+((1-u)*hash(i,j+1)+u*hash(i+1,j+1))*v;
}
function radial(x,y,rx,ry) {
  return 1-ease(((x/rx)**2+(y/ry)**2-.75)*2);
}
function cloth(x,y) {
  // Distinct thread directions in the backpack, sleeves, thigh, pants and gloves.
  if(y<308 && x>280 && x<666)return 0;
  if((x>134 && x<217 && y>247 && y<352)||(x>178 && x<265 && y>377 && y<479)||
     (x>140 && x<226 && y>604 && y<727)||(x>104 && x<208 && y>680 && y<833))return 0;
  if(y>551 && y<677 && x>296 && x<525)return .33;
  if((x>696 && x<872 && y>225 && y<387)||(x>550 && x<727 && y>500 && y<615))return .14;
  if((x>170 && y>1233 && y-.84*(x-195)>1263)||(y>1418 && x<181))return .13;
  return 1;
}
function textile(x,y,a,b,l,slope,fold,occlusion,incident,noisePixel) {
  const fabric=cloth(a,b);
  const grazing=.65+.5*sat(slope*.055);
  const p=a-553,q=b-167,visor=radial(p,q,98,118);
  if(visor>.01 && l<55) return 0;
  let cs=.992,sn=.126;
  if(b>904) {cs=.84;sn=.543;}
  else if(b>645 && a>240) {cs=.82;sn=-.572;}
  else if(a>418 && b<523){cs=.9;sn=-.435;}
  const s=x*cs+y*sn,t=-x*sn+y*cs;
  // Displacement of the twill follows changes of tension and the broad folds.
  const grain=noise(s/22,t/44),tension=noise(s/124+31,t/141);
  const u=s+2.85*grain+9*tension+fold*.056;
  const v=t+3.5*noise(s/64,t/35)+.035*fold-6*noise(s/173,t/104);
  const phase=cos(1.413*u+.43*noise(u/7,v/21))*sin(1.692*v+.47*noise(u/17,v/8));
  const warp=(.78+.28*grain)*sin(1.413*u+.25*phase);
  const weft=(.56+.32*tension)*sin(1.692*v-.4*phase);
  const shade=(warp+weft)*2.45+phase*2.7+noisePixel*2.6;
  const twill=shade*(.59+.5*abs(incident)+.27*grain)*grazing;
  // Short brushed edge reflections on exposed fasteners and wrist fittings.
  const brushing=(noise(s/11,1.31*t)+noisePixel*.65)*(.84+.7*sat(slope*.04));
  const metal=(1-visor)*(brushing*2.25+incident*1.6);
  // Cavity shadow only in stitching troughs; no uniform unsharp mask.
  const trough=ease((occlusion-6)/18)*ease((slope-2)/12);
  return (1.28*fabric*twill+(1-fabric)*metal-4.2*trough)*ease((l-16)/71)*ease((260-l)/61);
}
function crystal(x,y,u,v,l,slope,incident,grain) {
  // Local grain follows the tapered prisms of the five articulated limbs.
  let a=0;
  if(v>.538 && u<.398)a=-.72;
  else if(v>.55 && u<.622)a=v>.66?(v>.74?.12:-.81):1.61;
  else if(v>.485 && u>.763)a=v>.57?-1.21:.71;
  else if(v<.44 && u<.48)a=u<.309?-1.29:.49;
  else if(v<.39 && u>.539)a=u>.75?.96:u>.62?.065:-1.05;
  else a=Math.atan2(v-.446,u-.553);
  const cs=cos(a),sn=sin(a),s=x*cs+y*sn,t=y*cs-x*sn;
  // Interlocking crystal domains. Narrow, interrupted veins split naturally at
  // three-way junctions, on a low-angle striation field.
  const vx=s/25+.18*noise(x/53,y/37),vy=t/9+.23*noise(x/51,y/65);
  const ix=floor(vx),iy=floor(vy);
  let d1=100,d2=100,refl=0;
  for(let j=iy-1;j<=iy+1;j++)for(let i=ix-1;i<=ix+1;i++){
    const dx=i+.5+.42*hash(i,j)-vx,dy=j+.5+.44*hash(i+532,j)-vy;
    const d=dx*dx+dy*dy;
    if(d<d1){d2=d1;d1=d;refl=hash(i+313,j-49);}
    else if(d<d2)d2=d;
  }
  const delta=sqrt(d2)-sqrt(d1);
  const stripe=noise(s/30+7,t*.6);
  const vein=ease(1-delta*6.75)*ease(.44+.77*stripe+.45*refl);
  const roughness=.7+.4*sat(slope*.043),light=ease((l-9)/77)*ease((262-l)/55);
  const sheen=1+.32*incident+.32*noise(s/39,t/41);
  return light*roughness*(sheen*(5.55*refl+6.2*stripe+3.1*grain+24*vein)-1.45);
}
async function render(plate,kind) {
  const d=plate.input, {width:w,height:h}=plate.raw;
  const isSuit=kind==='human', isTitle=kind==='title';
  const light=new Uint8Array(w*h);
  let top=h,left=w,right=0,bottom=0;
  for(let i=0,p=0;i<light.length;i++,p+=4){
    if(d[p+3]<8){d[p+3]=0;continue;}
    const x=i%w,y=floor(i/w);
    light[i]=round(d[p]*.24+d[p+1]*.66+d[p+2]*.1);
    left=min(x,left);right=max(x,right);top=min(y,top);bottom=max(y,bottom);
  }
  const width=right-left+1,height=bottom-top+1;
  const raw={width,height,channels:4};
  const buf=Buffer.alloc(width*height*4);
  const coarse=isTitle?null:await sharp(Buffer.from(light.buffer),{raw:{width:w,height:h,channels:1}})
    .blur(6.5).extractChannel(0).raw().toBuffer();
  let count=0,sum=0,squares=0;
  for(let y=top,p=0;y<=bottom;y++)for(let x=left;x<=right;x++,p+=4){
    const i=y*w+x,k=i*4,alpha=d[k+3];
    if(!alpha)continue;
    let f=0;
    if(!isTitle&&alpha>180 && x>4 && x<w-5 && y>4 && y<h-5) {
      const dx=(light[i+3]-light[i-3])*.23;
      const dy=(light[i+3*w]-light[i-3*w])*.23;
      const slope=sqrt(dx*dx+dy*dy);
      const inc=(dx-dy)*.707/(slope+3);
      const grain=hash(x+493,y+274);
      f=isSuit?textile(x,y,x*1024/w,y*1536/h,light[i],slope,coarse[i],coarse[i]-light[i],inc,grain):
        crystal(x,y,x/w,y/h,light[i],slope,inc,grain);
      f*=ease((alpha-180)/60);sum+=f;squares+=f*f;count++;
    }
    for(let c=0;c<3;c++){
      const spectral=isTitle?1:isSuit?.68+.32*d[k+c]/(light[i]+1):[1,.86,.55][c];
      buf[p+c]=min(255,max(0,round(d[k+c]+f*spectral)));
    }
    buf[p+3]=alpha;
  }
  if(count)console.log(kind,'material mean / RMS',sum/count,sqrt(squares/count));
  return {input:buf,raw,left:plate.left+left,top:plate.top+top};
}
async function main(){
  const originals=await loadActors();
  const movie=Buffer.alloc(4320*6480*4), layout={};
  for(const [index,original] of originals.entries()){
    const kind=types[index],plate=await render(original,kind);
    const {width,height}=plate.raw;
    layout[kind]={left:plate.left,top:plate.top,width,height};
    console.log(kind,layout[kind]);
    // Crop on a global 27:200 grid, keeping a transparent filter guard band.
    const x=floor((plate.left-30)/200),y=floor((plate.top-30)/200);
    const dx=plate.left-200*x,dy=plate.top-200*y;
    const nx=Math.ceil((dx+width+30)/200),ny=Math.ceil((dy+height+30)/200);
    const raw={width:nx*200,height:ny*200,channels:4};
    const big=Buffer.alloc(raw.width*raw.height*4);
    for(let j=0;j<height;j++)plate.input.copy(big,4*((j+dy)*raw.width+dx),4*j*width,4*(j+1)*width);
    const small=await sharp(big,{raw}).resize(nx*27,ny*27).raw().toBuffer();
    for(let j=0;j<ny*27;j++)small.copy(movie,4*((j+y*27)*4320+x*27),4*j*nx*27,4*(j+1)*nx*27);
    if(process.argv.includes('--proof')){
      const canvas=sharp(plate.input,{raw:plate.raw}).flatten({background:'#090d1b'});
      const crop=kind==='human'?{left:10760-plate.left,top:0,width:1080,height:1030}:
        {left:19950-plate.left,top:18180-plate.top,width:1240,height:1020};
      if(kind!=='title') await canvas.clone().extract(crop).png().toFile(work('-'+kind+'-detail.png'));
      await canvas.resize(kind==='human'?820:960).png().toFile(work('-'+kind+'-proof.png'));
    }
    if(!process.argv.includes('--test'))fs.writeFileSync(work('-'+kind+'.rgba'),plate.input,{flag:'wx'});
  }
  assert.equal(movie.length,111974400);
  if(!process.argv.includes('--test')){
    fs.writeFileSync(work('-movie.rgba'),movie,{flag:'wx'});
    fs.writeFileSync(work('.json'),JSON.stringify(layout,null,2),{flag:'wx'});
  }
}
main().catch(e=>{console.error(e);process.exitCode=1});
