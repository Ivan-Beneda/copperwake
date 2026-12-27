// The Copperwake print shop, all plates in an original 512-unit grid.
// Optional art tool. The shipped game needs just the checked-in plates.
// Run with Node 24 and sharp 0.35.4. Choose an empty output folder.
'use strict';

const fs = require('node:fs');
const path = require('node:path');
const sharp = require('sharp');

const navy = '#193944', dark = '#0a2531', sea = '#086569', jade = '#56bfa5';
const brass = '#bd732e', gold = '#ffcb63', wheat = '#f9df97', red = '#b53922';
const milk = '#fff4d6', white = '#fffcee', cream = '#f9ecc9', rust = '#90351d';
const foil = 'url(#foil)', enamel = 'url(#sea)', vermilion = 'url(#wax)';
const paper = 'url(#paper)';
const gradients = [
    ['foil',20,0,90,90,[brass,wheat,'#ffe9a8','#d1842f','#fff2bc','#d4963a']],
    ['sea',0,0,50,100,['#0d7874','#104954',dark]],
    ['paper',10,20,90,90,[white,cream,'#e7c478']],
    ['ink',0,0,80,100,[sea,navy,dark]],
    ['wax',10,10,75,92,['#e8683d',red,'#8e2718','#c43e29']],
    ['sky',70,12,22,100,['#5daaaa','#ebefc7',wheat]],
    ['ice',30,0,62,100,['#355a87','#63c7c9','#d6f2e7']],
    ['plum',20,0,55,98,['#301d4d','#a05d84','#ffb46f']],
    ['aurora',24,2,76,100,['#172648','#1d6373','#67c998']],
    ['lift',15,0,61,97,['#f5fff0','#8bf5d4','#1d9587']],
    ['fade',0,0,100,6,['#d2995e','#f5d490','#f9e3b1']]
].map(([id,a,b,c,d,colors]) =>
    `<linearGradient id="${id}" x1="${a}%" y1="${b}%" x2="${c}%" y2="${d}%">`+
    colors.map((s,i)=>`<stop offset="${i*100/(colors.length-1)}%" stop-color="${s}"/>`).join('')+
    '</linearGradient>').join('');

const style = (f,s,w,alpha) => `fill="${f}" stroke="${s}" stroke-width="${w}" opacity="${alpha}"`;
const mark = (d,f='none',s='none',w=1,alpha=1) => `<path d="${d}" ${style(f,s,w,alpha)}/>`;
const dot = (x,y,r,f,s='none',w=1,alpha=1) => `<circle cx="${x}" cy="${y}" r="${r}" ${style(f,s,w,alpha)}/>`;
const round = (r,...args) => dot(256,256,r,...args);
const group = (t,art) => `<g transform="${t}">${art}</g>`;
const at = (x,y,s,art) => group(`translate(${x} ${y}) scale(${s})`,art);
const repeat = (n,fn) => Array.from({length:n},(_,i)=>fn(i)).join('');
const spin = (n,fn) => repeat(n,i=>group(`rotate(${i*360/n} 256 256)`,fn(i)));
const mirror = (axis,art) => art+group(`translate(${axis*2} 0) scale(-1 1)`,art);
const flash = (x,y,r,f,s='none',w=1) =>
    at(x,y,r/100,mark('M0 -100Q5 -9 83 0Q5 7 0 100Q-6 7 -83 0Q-5 -9 0 -100Z',f,s,w*100/r));
const sprite = (id,art) => group(`translate(${id%4*512} ${Math.floor(id/4)*512})`,art);
const svg = (width,height,art) => Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" stroke-linecap="round" stroke-linejoin="round"><defs>${gradients}</defs>${art}</svg>`);

function brassDial() {
    return round(234,navy,white,8)+round(222,foil,dark,5)+round(204,enamel,rust,3)+
        round(197,'none',wheat,3)+round(165,cream,brass,5)+round(159,paper,navy,5)+
        spin(60,i=>i%15===0 ? mark('M256 66L267 79L256 91L245 79Z',gold)+dot(256,79,4,red) :
            mark(i%5===0?'M256 67v18':'M256 72v10','none',milk,i%5===0?6:3))+
        spin(8,i=>i%2===0 ? mark('M246 31L256 9L266 31Z',foil,dark,4) : dot(256,42,7,navy)+dot(256,42,3,white))+
        round(117,'none',brass,2)+round(85,'none',brass,2)+
        spin(16,i=>mark(i%2?'M256 145v54':'M256 103v112','none',i%2?brass:navy,i%2?2:3,.8))+
        spin(4,()=>group('rotate(45 256 256)',
            mark('M256 130L281 233L256 260L231 233Z',foil,brass,3)+mark('M256 130V249L231 233Z',brass)))+
        spin(4,()=>mark('M256 110L290 223L256 256L222 223Z',navy,navy,3)+
            mark('M256 114V249L226 223Z',sea))+
        round(46,cream,navy,5)+round(31,brass);
}

function needle() {
    return mark('M257 65L308 234L282 302L257 407L229 301L207 242Z',dark,milk,12)+
        mark('M256 99L305 258L256 404L208 258Z',navy,navy,5)+
        mark('M256 243V395L215 258Z',jade)+mark('M256 53L313 257L256 219L199 257Z',red,dark,6)+
        mark('M256 65L255 211L207 244Z','#ff8451')+
        round(49,foil,dark,7)+round(33,enamel,rust,3)+flash(256,256,26,milk);
}

function seal() {
    const rim = Array.from({length:220},(_,i)=>{
        const t=i*Math.PI/110,r=214+5*Math.sin(13*t)+5*Math.cos(8*t)+9*Math.sin(4*t)+3*Math.sin(25*t);
        return (i?'L':'M')+(256+r*Math.cos(t)).toFixed(2)+' '+(256+r*Math.sin(t)).toFixed(2);
    }).join('')+'Z';
    return mark(rim,vermilion,'#76281b',9)+
        round(185,'none','#ed9560',8,.81)+round(173,'none','#842316',12)+
        round(160,'none','#f8af6a',4,.88)+
        spin(36,i=>i%3?dot(256,110,3.8,wheat):mark('M256 104V134','none',wheat,8))+
        round(85,'#842113','#ffbd7e',7)+round(72,'none',wheat,3)+
        flash(256,256,65,foil)+spin(4,()=>group('rotate(45 256 256)',dot(256,211,6,wheat)));
}

function envelope() {
    return mark('M52 96H460V342H314L256 435L198 342H52Z',navy,milk,22)+
        mark('M62 105H450V329H62Z',paper,dark,18)+
        mark('M72 313L253 179L437 313Z','#f3c572',brass,14)+
        mark('M77 122L256 273L436 122Z',white,sea,17)+
        dot(256,248,50,red,dark,10)+flash(256,248,38,milk)+mark('M218 348H294L256 399Z',gold);
}

function crest() {
    const wing = mark('M466 208Q371 122 217 132Q102 137 51 84Q66 179 158 199Q131 202 108 191Q142 257 227 260L172 268Q236 320 316 311L262 331Q350 366 447 305Z',paper,navy,10)+
        mark('M64 110Q111 184 218 168Q356 148 453 232L448 253Q354 197 243 202Q91 209 64 110Z',foil,brass,3)+
        mark('M117 195Q215 224 279 209Q334 202 433 253M181 270Q265 270 320 250Q375 242 434 272M259 330Q341 290 418 293','none',navy,6)+
        mark('M137 212Q253 246 357 215M214 278Q277 296 372 251','none',brass,7)+
        repeat(5,i=>mark(`M${145+i*29} 142l28 22`,'none',navy,3))+
        mark('M24 49Q157 104 239 91T436 140M94 42Q174 77 236 64','none',brass,5)+
        flash(310,88,36,red)+flash(176,63,18,sea);
    return mirror(512,wing)+at(288,32,.875,brassDial())+
        at(340,105,.674,envelope());
}

function quill() {
    return mark('M14 164Q107 208 173 189Q370 70 497 124Q531 137 584 151Q811 89 989 98Q790 142 590 171Q553 203 482 201Q292 195 196 220Q92 247 14 164Z',enamel,navy,7)+
        mark('M146 213Q267 184 448 166Q678 140 996 101M405 166L478 122M343 177L390 119M276 191L325 132M235 201L274 156M314 185L368 189M394 176L462 193M510 154L539 186','none',cream,5)+
        mark('M22 133Q96 156 206 130Q253 129 295 88T430 51Q480 40 488 17Q481 71 418 76Q316 77 273 120T140 169Q78 179 22 133Z',brass)+
        flash(133,118,69,red)+flash(206,65,20,navy)+flash(579,79,47,brass);
}

function astrolabe() {
    return round(238,'none',brass,4)+round(228,'none',brass,2)+round(201,'none',brass,3)+
        spin(72,i=>mark(i%9===0?'M256 23V62':'M256 31V43','none',brass,i%9===0?5:3))+
        spin(4,()=>mark('M256 7L276 43L256 78L236 43Z',paper,brass,4)+dot(256,43,9,sea))+
        repeat(3,i=>group(`rotate(${i*60} 256 256)`,mark('M256 55C380 96 385 396 256 457C119 399 126 116 256 55Z','none',brass,2,.43)))+
        mark('M54 256H458M256 54V458','none',brass,2,.47)+
        repeat(3,i=>round(45+i*56,'none',brass,1.5,.4));
}

function lantern(lit) {
    return dot(128,87,42,'none',navy,23)+
        mark('M53 182L85 139L71 120H185L170 139L203 182V337L183 359L205 393H149L128 444L108 393H51L73 359L53 337Z',lit?foil:milk,navy,17)+
        mark('M64 187H192V323H64Z',lit?'#ffbf3e':cream,navy,12)+
        mark('M60 179H197M60 339H197M78 370H177','none',navy,11)+
        (lit?flash(128,255,68,white,red,9):mark('M87 222L168 294','none',navy,13));
}

function bellows(lit) {
    const feather = mark('M17 25Q54 71 115 102L115 236Q46 199 36 151L64 159Q23 125 23 89L56 97Q17 66 17 25Z',lit?'url(#lift)':cream,navy,13)+
        mark('M52 91L104 148M50 142L104 193','none',navy,8);
    return mirror(128,feather)+flash(128,136,68,lit?wheat:milk,navy,10);
}

// A different engraved skyline for each three-flight province, and a
// fifth plate for the original day route. No external fonts or images.
function vignette(region) {
    const rim = mark('M42 42H470V470H42Z',milk,navy,5)+
        spin(4,()=>repeat(11,i=>dot(66+i*38,41,12,milk,navy,4)))+
        mark('M47 48H465V465H47Z',milk)+
        mark('M63 63H449V449H63Z',navy,brass,4)+
        mark('M80 80H432V432H80Z',cream);
    const field = mark('M86 86H426V426H86Z',['url(#sky)','url(#ice)','url(#plum)','url(#aurora)','url(#sky)'][region]);
    const cloud = mark('M0 39Q-3 15 34 15Q52 -11 73 17Q99 9 111 33L151 38Z',white,'none',1,.9);
    const sun = dot(337,156,46,cream,wheat,7)+
        dot(337,156,58,'none',cream,3,.8)+at(104,135,.81,cloud)+at(290,159,.8,cloud);
    const stars = repeat(14,i=>flash(108+(i*83)%291,112+(i*47)%166,5+i%3*3,cream));
    const hills = mark('M86 288L127 254L208 286L259 248L350 269L403 221L426 266V426H86Z',sea)+
        mark('M86 310L155 278L220 341L320 253L426 328V426H86Z',navy)+
        mark('M86 392Q169 307 287 329L426 305V426H86Z',brass)+
        mark('M86 376Q177 325 279 375L426 338V426H86Z',wheat);
    const pier = mark('M101 342Q163 326 207 355L342 332L409 361L426 399V426H86V367Z',navy)+
        mark('M86 396Q164 349 236 399Q331 427 426 344V426H86Z',sea)+
        repeat(3,i=>mark(`M126 ${387+i*12}q52 -20 98 0t108 0`,'none',cream,3));
    const mill = mark('M168 350L193 199H255L284 350Z',milk,navy,7)+
        mark('M177 205L218 143L274 205Z',red,navy,7)+
        mark('M204 350V306Q222 275 238 306V350Z',sea,navy,5)+
        group('rotate(-27 225 214)',repeat(4,i=>group(`rotate(${i*90} 225 214)`,
            mark('M223 212V92H257V175H225',wheat,navy,6)+
            mark('M225 122H256M225 147H256','none',brass,5))))+
        dot(225,214,17,red,navy,6);
    const glacier = mark('M88 310L132 169L186 271L229 138L290 310L380 208L424 259V369H88Z',cream,navy,4)+
        mark('M131 171L155 369L187 271L205 352L230 142L325 333L379 210L424 260V378H116Z','#4f9faf')+
        mark('M225 147L238 293L188 352L252 327L305 339L383 210L372 294L419 262L422 365H163Z',sea)+
        mark('M151 320L224 295L287 323L209 354Z',white)+
        mark('M259 330L343 315L398 341L294 359Z',cream);
    const plume = mark('M106 281Q129 159 257 185Q282 194 320 219Q338 168 324 148Q300 123 362 121Q404 141 393 161Q369 163 351 186Q345 228 402 249Q374 271 333 254Q224 360 125 294Z',enamel,navy,7)+
        mark('M113 275Q190 310 333 248Q218 368 113 292Z',cream,navy,5)+
        mark('M196 272Q220 308 262 282L224 251Z',sea,navy,4)+
        dot(148,250,15,cream,brass,4)+dot(150,250,8,navy)+
        mark('M146 207Q238 175 294 239','none',gold,7)+
        repeat(3,i=>dot(196+31*i,230+i*6,7,gold,navy,3));
    const aurora = mark('M90 95Q135 149 198 139T342 164Q365 178 421 104Q398 201 360 201T240 174Q140 181 90 95Z',jade,'none',0,.76)+
        mark('M91 96Q161 202 255 167Q368 152 363 183Q360 201 425 105','none',wheat,5,.9)+
        repeat(3,i=>group(`translate(0 ${i*12})`,mark('M96 115Q143 183 206 154T352 172Q381 209 418 115','none',milk,2,.61)));
    const tower = mark('M188 352L212 192H291L319 352Z',cream,navy,7)+
        mark('M209 224H299L303 257H201ZM196 294H309L314 320H191Z',red)+
        mark('M212 186V139L254 104L291 139V186Z',gold,navy,7)+
        mark('M195 188H311V207H195Z',navy)+
        mark('M199 143L253 101L306 143Z',sea,navy,7)+
        flash(252,161,39,white)+dot(253,278,12,sea,navy,5);
    const cut = [sun+hills+mill, sun+glacier+pier, stars+plume+pier,
                 aurora+stars+glacier+at(180,151,.57,plume)+pier,
                 sun+at(91,196,.68,cloud)+tower+pier][region];
    return rim+field+cut+mark('M82 82H430V430H82Z','none',milk,8)+
        spin(4,()=>flash(67,66,21,gold,navy,4));
}

const cancellation = repeat(4,i=>mark(`M20 ${53+i*47}C167 21 309 63 432 ${53+i*47}S741 ${40+i*47} 998 ${33+i*47}`,'none',sea,8,.78));
const tag = mark('M34 10H478V173L256 143L34 173Z',paper,navy,6)+
    mark('M48 18H462V156L256 128L48 156Z','none',brass,5)+
    mark('M48 30H464','none',navy,3)+
    repeat(8,i=>mark(`M${65+48*i} 13l-12 15h24l10 -15Z`,i%2?red:sea));
const plates = [
    sprite(0,brassDial()),sprite(1,needle()),sprite(2,seal()),sprite(3,envelope()),
    ...Array.from({length:4},(_,i)=>sprite(4+i,vignette(i))),
    sprite(8,crest()),sprite(10,astrolabe()),sprite(11,lantern(false)+at(256,0,1,lantern(true))),
    sprite(12,quill()+at(0,256,1,cancellation)),
    sprite(14,tag+at(0,203,1,bellows(false))+at(256,203,1,bellows(true))),sprite(15,vignette(4))
].join('');

function sheet() {
    // A rough deckle, two postal colours on the selvage, then the
    // impressions left by a pair of folds in a once-mailed letter.
    const edge = Array.from({length:257},(_,i)=>{
        const x=996+5*Math.sin(i*.53)+4*Math.cos(i*.146)+1.4*Math.sin(i*3.1)+3*Math.sin(i*1.22);
        return (i?'L':'M')+x.toFixed(1)+' '+i*4;
    }).join('')+'H0V0Z';
    return mark(edge,'#966238')+group('translate(-4 0)',mark(edge,paper))+
        mark('M0 0H984V1024H0Z','#f9eed1')+
        mark('M0 336H955M0 681H955','none','#c99c62',1,.61)+
        mark('M0 339H955M0 684H955','none',white,3,.72)+
        mark('M95 0V1024M124 0V1024M927 0V1024','none','#ca9b66',1,.44)+
        repeat(29,i=>mark(`M960 ${i*38}l17 -17v21l-17 17Z`,i%2?red:sea))+
        mark('M951 0V1024M955 0V1024M982 0V1024','none',brass,2,.8)+
        repeat(4,i=>at(939,74+i*277,.42,flash(0,0,24,brass)))+
        `<g opacity=".055">${repeat(2,i=>at(482,164+i*588,.29,astrolabe()))}</g>`;
}

function roughen(raw) {
    let seed=783011;
    const random=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296;};
    for (let i=0;i<raw.length;i+=4) {
        const x=(i/4)%1024,y=Math.floor(i/4096);
        if (!raw[i+3]) continue;
        const age=4*Math.sin(.012*x+.001*y)+2*Math.cos(.036*y)-6*(x/1024)**10;
        const n=Math.round(age+3*(random()+random()-1)-(random()<.009?11:0));
        for (let j=i;j<i+3;j++) raw[j]=Math.min(255,Math.max(0,raw[j]+n));
    }
    return raw;
}

// A wide, soft-edged cloud under the dark lettering on moving scenery.
// The middle third stays opaque, including against a moonlit background.
function cloud() {
    const bytes=Buffer.alloc(768*384*4,255);
    const smooth=x=>x<=0?0:x>=1?1:x*x*(3-2*x);
    for(let i=0;i<768*384;i++) {
        const u=(i%768+.5)/384-1,v=(Math.floor(i/768)+.5)/192-1;
        const r=Math.pow(u**4+v**4,.25);
        const t=Math.atan2(v,u);
        const edge=.941+.025*Math.cos(11*t)+.028*Math.cos(6*t)+.011*Math.sin(21*t+.1);
        bytes[4*i+3]=Math.round(255*smooth((edge-r)*2.16));
    }
    return bytes;
}

async function print() {
    if(!process.argv[2]) throw Error('Provide an empty output folder');
    const folder=path.resolve(process.argv[2]);
    fs.mkdirSync(folder,{recursive:true});
    const save=async(name,pipeline)=>{
        const out=path.join(folder,name+'.png');
        const png=await pipeline.png({compressionLevel:9}).toBuffer();
        fs.writeFileSync(out,png,{flag:'wx'});
        if(!fs.readFileSync(out).equals(png)) throw Error('Plate mismatch');
        console.log(name,png.length);
    };
    const master=svg(2048,2048,plates);
    await save('Press',sharp(master));
    // Canvas has no implicit UI mip chain on a transient texture. Match
    // each displayed symbol to the closest filtered plate at draw time.
    for(const n of [1024,512,256]) await save('Press'+n,sharp(master).resize(n,n));
    const paperBytes=roughen(await sharp(svg(1024,1024,sheet())).ensureAlpha().raw().toBuffer());
    await save('Scrip',sharp(paperBytes,{raw:{width:1024,height:1024,channels:4}}));
    await save('Mist',sharp(cloud(),{raw:{width:768,height:384,channels:4}}));
}

print().catch(error=>{console.error(error.message);process.exitCode=1;});
