// Prepare the online viewer. Never rewrite the offline atlas or its ZIP.
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const path = require('node:path');
const sharp = require('sharp');

async function main() {
  if (process.argv.length !== 4) throw Error('Usage: node src/pages.cjs SOURCE_ATLAS OUTPUT_DIR');
  const from = path.resolve(process.argv[2]);
  const site = path.resolve(process.argv[3]);
  const out = path.join(site, 'work/fall_atlas');
  const viewer = path.resolve(__dirname, '../不可抵达·放大看.html');
  await fs.mkdir(site);
  await fs.mkdir(out, {recursive: true});
  const files = [];
  for (const [prefix, cols, quality] of [['m',8,86],['',16,89],['u',32,91]]) {
    for(let y=0;y<cols*1.5;y++) for(let x=0;x<cols;x++) {
      files.push({name:prefix+x+'_'+y+'.jpg', quality});
    }
  }
  assert.equal(files.length,2016);
  const cover = path.join(from,'cover.jpg');
  const small = await sharp(cover).resize(1100).jpeg({quality:86, progressive:true})
    .toFile(path.join(out,'preview.jpg'));
  const large = await sharp(cover).jpeg({quality:85, progressive:true})
    .toFile(path.join(out,'cover.jpg'));
  assert.deepEqual([large.width,large.height,small.width,small.height],[2000,3000,1100,1650]);
  console.log('Initial image in bytes, mobile / desktop',small.size,large.size);
  let bytes=large.size+small.size, done=0;
  sharp.cache(false);
  sharp.concurrency(1);
  async function worker() {
    while (files.length) {
      const {name,quality}=files.pop();
      const tile=await sharp(path.join(from,name),{failOn:'warning'})
        .jpeg({quality, chromaSubsampling:'4:4:4', optimiseCoding:true})
        .toFile(path.join(out,name));
      assert.equal(tile.width,1000,name);
      assert.equal(tile.height,1000,name);
      bytes+=tile.size;
      if(++done%500===0) console.log(done,'tiles');
    }
  }
  await Promise.all(Array.from({length:6},worker));
  assert.equal(done,2016);
  const html=await fs.readFile(viewer,'utf8');
  assert.ok(html.includes("const atlas='work/fall_atlas/'"));
  const metadata=[
    '<meta property="og:type" content="website">',
    '<meta property="og:title" content="文明的指纹 · 不可抵达">',
    '<meta property="og:description" content="放大这枚指纹，沿着红色的脊线走进一座城市。免费分享，禁止商用。">',
    '<meta property="og:image" content="https://zhangchuancheng.github.io/cosmic-triptych/work/fall_atlas/preview.jpg">',
    '<meta property="og:image:alt" content="由街道和楼群构成的红色指纹">',
    '<link rel="icon" href="data:,">'
  ].join('\n');
  await fs.writeFile(path.join(site,'index.html'),html.replace('</head>',metadata+'\n</head>'));
  const total=bytes+(await fs.stat(path.join(site,'index.html'))).size;
  assert.ok(total<990000000);
  console.log(done,'tiles and two covers.',total,'bytes with viewer');
}
main().catch(err=>{ console.error(err); process.exitCode=1; });
