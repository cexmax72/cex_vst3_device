// Confronto di dsp/spectral con il device M4L dentro Max: node max_spectral.js cartella src.wav vb.mi.pvoc~.mxe64 cartella_di_cex_audio_Spectral gruppo
// Gruppo 0: tre vocoder senza valori a caso e lo Scrub dentro pfft~, con i comandi mossi a fotogrammi fissi. Gruppo 1: un vocoder con fasi a caso e Glitch.
// (src.wav lo scrive max_compare.js.) Aprire in Max la patch scritta in patch.txt, poi compilare ed eseguire cmp.cpp nella cartella.
const fs=require('fs');const [,,dir,srcwav,ext,dev,group]=process.argv;const d=dir.replace(/\\/g,'/');fs.copyFileSync(ext,d+'/vb.mi.pvoc~.mxe64');
// position, warp, pitch, refresh, quant, glitch
const G=[[[.3,.75,5,.5,.3,0],[.8,.2,-7,.62,.8,0],[0,.5,0,.5,.5,0]],[[.4,.6,3,.9,.4,1]]][+group],reel=+group===0,len=44100*8,tag=Date.now().toString(36);
const f=fs.readFileSync(srcwav);let p=12;while(f.toString('ascii',p,p+4)!=='data')p+=8+f.readUInt32LE(p+4);const sn=f.readUInt32LE(p+4)/8,s=(i,c)=>f.readFloatLE(p+8+(i%sn)*8+c*4);
{const ch=2,b=Buffer.alloc(44+len*ch*4);b.write('RIFF',0);b.writeUInt32LE(36+len*ch*4,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(3,20);b.writeUInt16LE(ch,22);b.writeUInt32LE(44100,24);b.writeUInt32LE(44100*ch*4,28);b.writeUInt16LE(ch*4,32);b.writeUInt16LE(32,34);b.write('data',36);b.writeUInt32LE(len*ch*4,40);for(let i=0;i<len;i++)for(let c=0;c<ch;c++)b.writeFloatLE(s(i,c)*.7,44+(i*ch+c)*4);fs.writeFileSync(d+'/par0.wav',b);}
const boxes=[],lines=[];let id=0;
const add=(text,x,y,o={})=>{boxes.push({box:{id:'obj-'+(++id),maxclass:'newobj',text,numinlets:1,numoutlets:1,outlettype:[''],patching_rect:[x,y,200,22],...o}});return 'obj-'+id;},link=(a,ao,b,bi)=>lines.push({patchline:{source:[a,ao],destination:[b,bi]}});
const gen=(code,ni,no,x,y)=>{const bx=[{box:{id:'obj-1',maxclass:'codebox',code,fontface:0,fontname:'<Monospaced>',fontsize:12,numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill(''),patching_rect:[20,60,600,300]}}],l=[];for(let i=1;i<=ni;i++){bx.push({box:{id:'i'+i,maxclass:'newobj',text:'in '+i,numinlets:0,numoutlets:1,outlettype:[''],patching_rect:[20*i,20,40,22]}});l.push({patchline:{source:['i'+i,0],destination:['obj-1',i-1]}});}for(let i=1;i<=no;i++){bx.push({box:{id:'o'+i,maxclass:'newobj',text:'out '+i,numinlets:1,numoutlets:0,patching_rect:[60*i,400,40,22]}});l.push({patchline:{source:['obj-1',i-1],destination:['o'+i,0]}});}
return add('gen~',x,y,{numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill('signal'),patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'dsp.gen',rect:[100,100,700,500],boxes:bx,lines:l}});};
const n=G.length+(reel?1:0),lb=add('loadbang',20,500),d1=add('delay 3500',20,530),on=add('startwindow',20,560,{maxclass:'message',numinlets:2}),dac=add('dac~',20,590,{numinlets:2,numoutlets:0}),d2=add('delay 11000',200,560),trg=add('t '+Array(n).fill('b').join(' '),200,590,{numoutlets:n});link(lb,0,d1,0);link(d1,0,on,0);link(on,0,dac,0);link(d1,0,d2,0);link(d2,0,trg,0);
const chain=(i,make)=>{const x=260+300*i;add(`buffer~ par${i}${tag} ${d}/par0.wav -1 2`,x,40,{numoutlets:2});add(`buffer~ rec${i}${tag} @samps ${len+2} 2`,x,20,{numoutlets:2});
const a=gen(`Buffer s("par${i}${tag}");\nHistory n(0);\nq = n;\nn = n + 1;\nout1 = peek(s, q, 0);\nout2 = peek(s, q, 1);`,0,2,x,80),b=gen(`Buffer w("rec${i}${tag}");\nHistory n(0);\npoke(w, in1, n, 0);\npoke(w, in2, n, 1);\nn = n + 1;\nif (n >= ${len}) { poke(w, samplerate, ${len}, 0); poke(w, vectorsize, ${len}, 1); }\nout1 = 0;`,2,1,x,180);
make(a,b,x);link(b,0,dac,0);const w=add(`; rec${i}${tag} samptype float32; rec${i}${tag} writewave ${d}/m${i}.wav`,200,640+40*i,{maxclass:'message',numinlets:2});link(trg,i,w,0);};
G.forEach((c,i)=>chain(i,(a,b,x)=>{const e=add('vb.mi.pvoc~',x,130,{numinlets:2,numoutlets:2,outlettype:['signal','signal']});link(a,0,e,0);link(a,1,e,1);link(e,0,b,0);link(e,1,b,1);
['drywet 1.','in_gain 0.','freeze 0',`position ${c[0]}`,`warp ${c[1]}`,`pitch ${c[2]}`,`refresh ${c[3]}`,`quant ${c[4]}`,`glitch ${c[5]}`].forEach((t,j)=>{const m=add(t.replace(/ (-?\d+)$/,(q,v)=>/freeze|glitch/.test(t)?q:' '+v+'.'),x,220+25*j,{maxclass:'message',numinlets:2}),dl=add('delay '+(100+40*j),x+130,220+25*j);link(lb,0,dl,0);link(dl,0,m,0);link(m,0,e,0);});}));
if(reel){const q=JSON.parse(fs.readFileSync(dev+'/sp_scrub.maxpat','utf8')),t=q.patcher.boxes.find(b=>b.box.text==='gen~').box.patcher.boxes.find(b=>b.box.maxclass==='codebox').box;let c=t.code.replace(/^Param .*$/gm,'');if(c.length===t.code.length)throw 'Param';
c=c.replace('FR = 400;','History fc(0);\nif (in3 < 0.5) fc = fc + 1;\nscrub = (fc >= 250) * (fc < 470) + (fc >= 520);\nspeed = 0.25 * (fc < 330) - 1.5 * (fc >= 330) * (fc < 400) + 2 * (fc >= 400) * (fc < 470) + (fc >= 470);\nscan = 0.3 * (fc < 400) + 0.9 * (fc >= 400) * (fc < 500);\nFR = 400;');if(!c.includes('fc + 1'))throw 'FR';t.code=c;
fs.writeFileSync(`${d}/sc_${tag}.maxpat`,JSON.stringify(q));chain(G.length,(a,b)=>{const e=add(`pfft~ sc_${tag} 2048 4`,260+300*G.length,130,{numinlets:2,numoutlets:3,outlettype:['signal','signal','signal']});link(a,0,e,0);link(e,0,b,0);link(e,1,b,1);});}
fs.writeFileSync(d+'/patch.txt','sp_'+tag+'.maxpat');fs.writeFileSync(d+'/sp_'+tag+'.maxpat',JSON.stringify({patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'box',rect:[60,90,1100,800],boxes,lines}}));
const root=require('path').resolve(__dirname,'../dsp').replace(/\\/g,'/');
fs.writeFileSync(d+'/cmp.cpp',`#include "${root}/granular/Grains.h"
#include "${root}/spectral/Reel.h"
#include <cstdio>
#include <memory>
#include <string>
static std::vector<float> rd(std::string p){std::vector<float> v;FILE*g=fopen(p.c_str(),"rb");if(!g)return v;char h[4];int z;fseek(g,12,0);for(;;){if(fread(h,1,4,g)<4)break;fread(&z,4,1,g);if(!memcmp(h,"data",4)){v.resize(z/4);fread(v.data(),4,v.size(),g);break;}fseek(g,z,1);}fclose(g);return v;}
int main(){using namespace grainlib;const int n=${len};auto in=rd("${d}/par0.wav");const std::vector<std::vector<double>> c{${G.map(c=>'{'+c+'}')}};
for(size_t i=0;i<c.size();i++){const auto&q=c[i];auto m=rd("${d}/m"+std::to_string(i)+".wav");if(m.size()<n*2){puts("manca il file");continue;}
uint32_t rnd=0x21;Random::state_=&rnd;std::vector<double> a(8192),b(8192);void*bf[2]{a.data(),b.data()};size_t sz[2]{65408,65408};auto V=std::make_unique<PhaseVocoder>();memset((void*)V.get(),0,sizeof(*V));V->Init(bf,sz,lut_sine_window_4096,4096,2,16,44100);Parameters p;memset(&p,0,sizeof p);
p.position=float(q[0]);p.pitch=float(q[2]);p.gate=q[5]>0;float w=float(q[1])-.5f;p.spectral.warp=4*w*w*w+.5f;float dn=float(q[3]),r=dn-.5f;r*=r*4.2f;r-=.05f;p.spectral.phase_randomization=std::clamp(r,0.f,1.f);p.spectral.refresh_rate=.01f+.99f*dn;p.spectral.quantization=float(q[4]);
double se=0,ss=0,mx=0;for(int j=0;j<n;j++){FloatFrame x{in[j*2],in[j*2+1]},y;V->Process(p,&x,&y,1);V->Buffer();for(int h=0;h<2;h++){double o=(h?y.r:y.l)*.70710678,z=o-m[j*2+h];se+=z*z;ss+=m[j*2+h]*m[j*2+h];mx=std::max(mx,std::abs(z));}}
printf("vocoder %d  sr %g vettore %g  errore %.0f dB  scarto max %.1e  rms %.3f\\n",int(i),m[n*2],m[n*2+1],10*log10(se/(ss+1e-30)+1e-30),mx,sqrt(ss/n/2));}
${reel?`{auto m=rd("${d}/m${G.length}.wav");if(m.size()<n*2){puts("manca il file");return 0;}for(int lead=-1;lead<=2;lead++){auto R=std::make_unique<cexspec::Reel>(44100.);std::vector<float> y(n);int k=0;
for(int j=0;j<n;j++){const int fc=j/512+1+lead;cexspec::Move v;v.scrub=(fc>=250&&fc<470)||fc>=520;v.speed=fc<330?.25:fc<400?-1.5:fc<470?2:1;v.scan=fc<400?.3:fc<500?.9:0;float l=in[j*2],r=in[j*2+1];R->tick(l,r,v);y[j]=l;}
double best=1e9;int at=0;double g=0;for(int L=-3000;L<=3000;L++){double e=0,xy=0,yy=0,mm=0;for(int j=4000;j<n-4000;j+=7){xy+=y[j]*m[(j+L)*2];yy+=y[j]*y[j];mm+=m[(j+L)*2]*m[(j+L)*2];}const double gg=xy/yy;e=(mm-gg*xy)/mm;if(e<best){best=e;at=L;g=gg;}}
double mx=0;std::string t;for(int s=0;s<8;s++){double e=0,q=0;for(int j=std::max(4000,s*44100);j<std::min(n-4000,(s+1)*44100);j++){const double z=y[j]*g-m[(j+at)*2];e+=z*z;q+=double(m[(j+at)*2])*m[(j+at)*2];mx=std::max(mx,std::abs(z));}t+=" "+std::to_string(int(10*log10(e/(q+1e-30)+1e-30)));}
printf("scrub, primo fotogramma %d: ritardo %d campioni, livello x%.5f, errore %.0f dB, scarto max %.1e, per secondo:%s\\n",lead,at,g,10*log10(best+1e-30),mx,t.c_str());}}`:''}
}
`);
