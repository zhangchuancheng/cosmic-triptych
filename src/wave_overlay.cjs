// Transparent animated-poster foreground. Reuse the still's lit actor layers
// and typography before the print renderer starts generating the background.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const sharp = require('sharp');
const width = 2160, height = 3240;
const output = path.join(__dirname, '..', 'work', 'wave-overlay.rgba');

async function main() {
  const source = path.join(__dirname, 'echo_print.cjs');
  const master = fs.readFileSync(source,'utf8');
  const end = master.indexOf('  const light=await exposure();');
  assert(end > master.indexOf('  const plates=[') && end > 0);
  const code = master.slice(0,end) + 'return {plates, w, h}; } run();';
  const {plates, w, h} = await vm.runInNewContext(code, {
    require, __dirname, Buffer, process:{argv:[]}
  }, {filename:source});
  assert(w===8000 && h===12000 && plates.length===3);

  // Align each local viewport with the global 27:100 resampling grid.
  // Alpha-aware filtering avoids dark fringes on the gold and ivory edges.
  const result = Buffer.alloc(width*height*4);
  for (const plate of plates) {
    const {width:pw, height:ph} = plate.raw || await sharp(plate.input).metadata();
    const x = Math.floor((plate.left-16)/100), y = Math.floor((plate.top-16)/100);
    const dx = plate.left-x*100, dy = plate.top-y*100;
    const nx = Math.ceil((dx+pw+16)/100), ny = Math.ceil((dy+ph+16)/100);
    const canvas = {width:nx*100,height:ny*100,channels:4,background:'#00000000'};
    const hi = await sharp({create:canvas}).composite([{...plate,left:dx,top:dy}])
      .raw().toBuffer();
    const raw = {width:nx*100,height:ny*100,channels:4};
    const rgba = await sharp(hi,{raw}).resize(nx*27,ny*27).raw().toBuffer();
    for (let j=0; j<ny*27; j++) {
      const offset = ((y*27+j)*width+x*27)*4;
      rgba.copy(result,offset,j*nx*27*4,(j+1)*nx*27*4);
    }
  }
  assert.equal(result.length,27993600);
  fs.writeFileSync(output,result,{flag:'wx'});
  console.log(output, result.length);
}
main().catch(e=>{console.error(e);process.exitCode=1;});
