// From the project directory: node src/echo32_publish.cjs --selftest | --publish | --verify
// The print is a lossless container for complete RGB24 rows. No grading or pixel
// changes occur in the print path. Only the JPEG pyramid is resampled.
const fs = require('node:fs');
const path = require('node:path');
const z = require('node:zlib');
const {promisify} = require('node:util');
const {Readable} = require('node:stream');
const assert = require('node:assert/strict');
const sharp = require('sharp');
sharp.cache(false);
sharp.concurrency(3);
const action=process.argv[2], test=action==='--selftest';
assert(['--selftest','--publish','--verify'].includes(action),'Explicit mode required');
const root=path.dirname(__dirname), work=path.join(root,'work');
const src=path.join(work,'echo32.rgb'), atlas=path.join(work,'echo32_atlas');
const png=path.join(root,'01 回声·连续波纹.png'), preview=path.join(work,'echo32.jpg');
const partial=path.join(work,'echo32-publish.part');
const W=test?8000:32000, H=W*3/2, stride=3*W;
const profile=Buffer.from('sRGB\0\0','ascii'), sig=Buffer.from('89504e470d0a1a0a','hex');
const raw=(data,width,height)=>sharp(data,{raw:{width,height,channels:3}});
const jpeg=im=>im.jpeg({quality:97,chromaSubsampling:'4:4:4'}).toBuffer();
const progress=(...args)=>console.log(new Date().toISOString(),...args);
const deflate=promisify(z.deflateRaw);
const trial=new Map(), parts=[];
let fd;
function read(file,at,n) {
  const b=Buffer.allocUnsafe(n);
  let done=0;
  while(done<n){
    const count=fs.readSync(file,b,done,n-done,at+done);
    if(!count)throw Error('Truncated input at byte '+(at+done));
    done+=count;
  }
  return b;
}
function rows(start,n){
  assert(start>=0 && start+n<=H);
  if(!test)return read(fd,start*stride,n*stride);
  // A deterministic repeating test chart with a diagonal impulse and ramps.
  const buf=Buffer.allocUnsafe(n*stride);
  for(let y=0;y<n;y++){
    const row=buf.subarray(y*stride,(y+1)*stride), v=start+y;
    if(y>=53)buf.copy(row,0,(y-53)*stride,(y-52)*stride);
    else {
      for(let x=0;x<W;x++){
        row[x*3]=(x%257)+(v%53);
        row[x*3+1]=x*.075+(v%53)*3;
        row[x*3+2]=(x%438>202)?230:11;
      }
    }
  }
  return buf;
}
const int=n=>{const b=Buffer.alloc(4); b.writeUInt32BE(n); return b;};
function adler32(bytes,prev){
  let a=prev&65535, b=prev>>>16;
  for(let at=0;at<bytes.length;){
    const until=Math.min(at+5552,bytes.length);
    for(;at<until;at++){a+=bytes[at]; b+=a;}
    a%=65521; b%=65521;
  }
  return ((b<<16)|a)>>>0;
}
function emit(out,type,data){
  const key=Buffer.from(type,'ascii');
  const hash=z.crc32(data,z.crc32(key));
  out(int(data.length)); out(key); out(data); out(int(hash));
}
async function print(){
  const color=await raw(Buffer.alloc(3),1,1).withMetadata({density:300}).png().toBuffer();
  const {icc}=await sharp(color).metadata();
  assert(icc && icc.toString('ascii',36,40)==='acsp');
  const dest=test?null:fs.openSync(partial,'wx');
  const out=block=>{
    if(test){parts.push(block);return;}
    let n=0;
    while(n<block.length)n+=fs.writeSync(dest,block,n,block.length-n);
  };
  try{
    out(sig);
    emit(out,'IHDR',Buffer.concat([int(W),int(H),Buffer.from([8,2,0,0,0])]));
    emit(out,'iCCP',Buffer.concat([profile,z.deflateSync(icc)]));
    emit(out,'pHYs',Buffer.concat([int(11811),int(11811),Buffer.from([1])]));
    emit(out,'IDAT',Buffer.from([0x78,1]));
    let checksum=1;
    for(let start=0;start<H;start+=400){
      const jobs=[];
      for(let y=start;y<start+400;y+=100){
        const pixels=rows(y,100), filtered=Buffer.allocUnsafe(100*(stride+1));
        for(let i=0;i<100;i++){
          filtered[i*(stride+1)]=0;
          pixels.copy(filtered,i*(stride+1)+1,i*stride,(i+1)*stride);
        }
        checksum=adler32(filtered,checksum);
        jobs.push(deflate(filtered,{level:2,chunkSize:262144,
          finishFlush:y+100===H?z.constants.Z_FINISH:z.constants.Z_SYNC_FLUSH}));
      }
      for(const bytes of await Promise.all(jobs))emit(out,'IDAT',bytes);
      if((start+400)%4000===0)progress('PNG rows',start+400);
    }
    emit(out,'IDAT',int(checksum));
    emit(out,'IEND',Buffer.alloc(0));
  }finally{if(!test)fs.closeSync(dest);}
}
async function put(file,buf){
  if(test)trial.set(file,buf);
  else await fs.promises.writeFile(file,buf,{flag:'wx'});
}
const tile=(prefix,x,y)=>path.join(atlas,prefix+x+'_'+y+'.jpg');
const coverFile=path.join(atlas,'cover.jpg');
async function strip(region,width,top,prefix,ty){
  let col=0;
  async function worker(){
    while(col*1000<width){
      const x=col++;
      const square=Buffer.allocUnsafe(3000000);
      for(let row=0;row<1000;row++){
        const p=((top+row)*width+x*1000)*3;
        region.copy(square,row*3000,p,p+3000);
      }
      await put(tile(prefix,x,ty),await jpeg(raw(square,1000,1000)));
    }
  }
  await Promise.all(Array.from({length:5},worker));
}
async function pyramid(){
  const cw=W/16, ch=H/16, cover=Buffer.allocUnsafe(3*cw*ch);
  for(let y=0;y<H;y+=4000){
    const start=Math.max(0,y-96), end=Math.min(H,y+4096);
    const gap=y-start, height=end-start;
    const region=rows(start,height);
    for(let k=0;k<4;k++)await strip(region,W,gap+1000*k,'u',y/1000+k);
    const mid=await raw(region,W,height).resize(W/2,height/2).raw().toBuffer();
    for(let k=0;k<2;k++)await strip(mid,W/2,gap/2+1000*k,'',y/2000+k);
    const low=await raw(mid,W/2,height/2).resize(W/4,height/4).raw().toBuffer();
    await strip(low,W/4,gap/4,'m',y/4000);
    const small=await raw(low,W/4,height/4).resize(cw,height/16).raw().toBuffer();
    const skip=gap/16*cw*3;
    small.copy(cover,y/16*cw*3,skip,skip+250*cw*3);
    progress('Pyramid rows',y+4000);
  }
  await put(coverFile,await jpeg(raw(cover,cw,ch)));
  await put(preview,await jpeg(raw(cover,cw,ch).resize(1100,1650)));
}
async function checkPng(){
  const file=action==='--verify'?png:partial;
  const source=test?Buffer.concat(parts):fs.openSync(file,'r');
  const length=test?source.length:fs.fstatSync(source).size;
  let pos=0;
  function take(n){
    const b=test?source.subarray(pos,pos+n):read(source,pos,n);
    pos+=n;
    return b;
  }
  function* chunks(){
    assert(take(8).equals(sig));
    const fields=[];
    while(pos<length){
      const n=take(4).readUInt32BE();
      assert(n<=12*1024*1024);
      const name=take(4),data=take(n),key=name.toString('ascii');
      assert.equal(take(4).readUInt32BE(),z.crc32(data,z.crc32(name)),key+' CRC');
      if(key==='IDAT'){yield data;continue;}
      fields.push(key);
      if(key==='IHDR')assert(data.equals(Buffer.concat([int(W),int(H),Buffer.from([8,2,0,0,0])])));
      if(key==='iCCP'){
        assert(data.subarray(0,6).equals(profile));
        assert.equal(z.inflateSync(data.subarray(6)).toString('ascii',36,40),'acsp');
      }
      if(key==='pHYs')assert(data.equals(Buffer.concat([int(11811),int(11811),Buffer.from([1])])));
      if(key==='IEND')assert.equal(n,0);
    }
    assert.equal(pos,length);
    assert.deepEqual(fields,['IHDR','iCCP','pHYs','IEND']);
  }
  let row=0,cursor=0,pixels;
  const inflate=z.createInflate({chunkSize:1024*1024});
  const reader=Readable.from(chunks());
  reader.on('error',e=>inflate.destroy(e));
  try{
    for await (const block of reader.pipe(inflate)){
      for(let at=0;at<block.length;){
        if(!cursor){
          assert.equal(block[at++],0);
          if(row%100===0)pixels=rows(row,100);
          cursor=1;
        }
        const count=Math.min(block.length-at,stride+1-cursor);
        const base=(row%100)*stride+cursor-1;
        if(!block.subarray(at,at+count).equals(pixels.subarray(base,base+count)))
          throw Error('RGB mismatch at row '+row);
        at+=count;cursor+=count;
        if(cursor===stride+1){row++;cursor=0;}
      }
    }
  }finally{if(!test)fs.closeSync(source);}
  assert.equal(row,H); assert.equal(cursor,0);
  progress('PNG verified against source RGB, 300 DPI, embedded sRGB, bytes',length);
}
async function checkTiles(){
  const files=[[coverFile,W/16,H/16],[preview,1100,1650]];
  for(const [tag,scale] of [['u',1],['',2],['m',4]])
    for(let y=0;y<H/(1000*scale);y++)for(let x=0;x<W/(1000*scale);x++)
      files.push([tile(tag,x,y),1000,1000]);
  assert.equal(test?trial.size-1:fs.readdirSync(atlas).length,files.length-1);
  let next=0;
  async function inspect(){
    while(next<files.length){
      const [name,w,h]=files[next++];
      const file=test?trial.get(name):await fs.promises.readFile(name);
      assert.equal(file.readUInt16BE(file.length-2),0xffd9,name);
      const im=sharp(file);
      const meta=await im.metadata();
      assert.equal(meta.width,w,name);assert.equal(meta.height,h,name);
      assert.equal(meta.chromaSubsampling,'4:4:4',name);
      const bytes=await im.raw().toBuffer();
      assert.equal(bytes.length,w*h*3,name);
    }
  }
  await Promise.all(Array.from({length:4},inspect));
  progress('JPEGs decoded',files.length,'including cover and preview');
}
async function main(){
  progress(action,W,H);
  if(!test){
    assert.equal(fs.statSync(src).size,H*stride,'Unexpected RGB length');
    fd=fs.openSync(src,'r');
  }
  try{
    if(action!=='--verify'){
      if(!test){
        for(const p of [partial,atlas,png,preview])assert(!fs.existsSync(p),'Occupied: '+p);
        fs.mkdirSync(atlas);
      }
      await Promise.all([print(),pyramid()]);
    }
    await Promise.all([checkPng(),checkTiles()]);
    if(action==='--publish'){
      assert(!fs.existsSync(png));
      fs.renameSync(partial,png);
    }
    progress('Verified',action);
  }finally{if(!test)fs.closeSync(fd);}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
