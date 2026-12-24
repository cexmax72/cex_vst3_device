// Confronto di dsp/crossmod/Xmod.h con vb.mi.wrps~ dentro Max: node max_wrps.js cartella src.wav
// (src.wav lo scrive max_compare.js). Aprire in Max la patch scritta in patch.txt, poi compilare ed eseguire cmp.cpp nella cartella.
const fs=require('fs');const [,,dir,srcwav]=process.argv;const d=dir.replace(/\\/g,'/');fs.copyFileSync(srcwav,d+'/src.wav');
// algo, timbre, hz, source, shift, level1, level2
const L=.85,cases=[[.06,.5,110,0,0,L,L],[.2,.7,110,0,0,L,L],[.3,.4,110,0,0,L,L],[.45,.6,110,0,0,L,L],[.6,.3,110,0,0,L,L],[.69,.5,110,0,0,L,L],[.8,.5,110,0,0,L,L],[.9,.7,130.8,1,0,L,L],[.76,.3,220,2,0,L,L],[.85,.4,880,3,0,L,L],[.3,.5,110,1,0,L,L],[.45,.5,220,2,0,L,L],[.18,.6,98,3,0,L,L],[.3,.2,110,0,1,.5,1],[.75,.7,110,1,1,.6,.8],[.2,.5,110,3,1,0,1]],len=44100*2,tag=Date.now().toString(36);const boxes=[],lines=[];let id=0;
const add=(text,x,y,o={})=>{boxes.push({box:{id:'obj-'+(++id),maxclass:'newobj',text,numinlets:1,numoutlets:1,outlettype:[''],patching_rect:[x,y,200,22],...o}});return 'obj-'+id;},link=(a,ao,b,bi)=>lines.push({patchline:{source:[a,ao],destination:[b,bi]}});
const gen=(code,ni,no,x,y)=>{const bx=[{box:{id:'obj-1',maxclass:'codebox',code,fontface:0,fontname:'<Monospaced>',fontsize:12,numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill(''),patching_rect:[20,60,600,300]}}],l=[];for(let i=1;i<=ni;i++){bx.push({box:{id:'i'+i,maxclass:'newobj',text:'in '+i,numinlets:0,numoutlets:1,outlettype:[''],patching_rect:[20*i,20,40,22]}});l.push({patchline:{source:['i'+i,0],destination:['obj-1',i-1]}});}for(let i=1;i<=no;i++){bx.push({box:{id:'o'+i,maxclass:'newobj',text:'out '+i,numinlets:1,numoutlets:0,patching_rect:[60*i,400,40,22]}});l.push({patchline:{source:['obj-1',i-1],destination:['o'+i,0]}});}
return add('gen~',x,y,{numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill('signal'),patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'dsp.gen',rect:[100,100,700,500],boxes:bx,lines:l}});};
add(`buffer~ src${tag} ${d}/src.wav`,20,20,{numoutlets:2});const lb=add('loadbang',20,500),d1=add('delay 3500',20,530),on=add('startwindow',20,560,{maxclass:'message',numinlets:2}),dac=add('dac~',20,590,{numinlets:2,numoutlets:0}),d2=add('delay 9000',200,560),trg=add('t '+cases.map(()=>'b').join(' '),200,590,{numoutlets:cases.length});link(lb,0,d1,0);link(d1,0,on,0);link(on,0,dac,0);link(d1,0,d2,0);link(d2,0,trg,0);
const num=v=>Number.isInteger(v)?v+'.':''+v;
cases.forEach((c,i)=>{const x=260+260*i;add(`buffer~ rec${i}${tag} @samps ${len+2} 1`,x,20,{numoutlets:2});
const a=gen(`Buffer s("src${tag}");\nHistory n(0);\nq = n;\nn = n + 1;\nout1 = peek(s, q, 0);\nout2 = peek(s, q, 1);`,0,2,x,80),e=add('vb.mi.wrps~',x,130,{numinlets:6,numoutlets:2,outlettype:['signal','signal']}),b=gen(`Buffer w("rec${i}${tag}");\nHistory n(0);\npoke(w, in1, n, 0);\nn = n + 1;\nif (n >= ${len}) { poke(w, samplerate, ${len}, 0); poke(w, vectorsize, ${len+1}, 0); }\nout1 = 0;`,1,1,x,180);
link(a,0,e,0);link(a,1,e,1);link(e,0,b,0);link(b,0,dac,0);
['pre_gain 1.',`level1 ${num(c[5])}`,`level2 ${num(c[6])}`,`algo ${num(+(c[0]*8).toFixed(6))}`,`timbre ${num(c[1])}`,`freq ${num(c[2])}`,`osc_shape ${c[3]}`,`easteregg ${c[4]}`].forEach((s,j)=>{const m=add(s,x,220+25*j,{maxclass:'message',numinlets:2}),dl=add('delay '+(100+40*j),x+130,220+25*j);link(lb,0,dl,0);link(dl,0,m,0);link(m,0,e,0);});
const w=add(`; rec${i}${tag} samptype float32; rec${i}${tag} writewave ${d}/m${i}.wav`,200,640+40*i,{maxclass:'message',numinlets:2});link(trg,i,w,0);});
fs.writeFileSync(d+'/patch.txt','wr_'+tag+'.maxpat');fs.writeFileSync(d+'/wr_'+tag+'.maxpat',JSON.stringify({patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'box',rect:[60,90,1100,800],boxes,lines}}));
fs.writeFileSync(d+'/cmp.cpp',`#include "${require("path").resolve(__dirname,"../dsp/crossmod/Xmod.h").replace(/\\/g,"/")}"
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
int main(){const int n=${len};std::vector<float> s(n*2);FILE*f=fopen("${d}/src.wav","rb");fseek(f,44,0);fread(s.data(),4,s.size(),f);fclose(f);const double c[][7]={${cases.map(c=>'{'+c+'}')}};
for(int i=0;i<${cases.length};i++){const double*q=c[i];auto core=std::make_unique<xmod::Core>(44100);double lp[4]{};const double to[4]{q[5],q[6],std::min(1.0,q[0]),q[1]};xmod::Params p;p.freq=(float)q[2];p.source=(int)q[3];
FILE*g=fopen((std::string("${d}/m")+std::to_string(i)+".wav").c_str(),"rb");if(!g){puts("manca il file");continue;}char h[4];int z;fseek(g,12,0);for(;;){fread(h,1,4,g);fread(&z,4,1,g);if(!memcmp(h,"data",4))break;fseek(g,z,1);}std::vector<float> m(n+2);fread(m.data(),4,m.size(),g);fclose(g);double se=0,ss=0,w=0;int at=-1,k=0;float a[60]{},b[60]{},o[60]{};
for(int j=0;j<n;j++){if(j%64==0){for(int u=0;u<4;u++)lp[u]+=.33*.08*(to[u]-lp[u]);p.drive[0]=(float)(lp[0]*lp[0]);p.drive[1]=(float)(lp[1]*lp[1]);p.algo=(float)lp[2];p.timbre=(float)lp[3];}
a[k]=s[j*2];b[k]=s[j*2+1];if(++k==60){core->process(a,b,o,p,q[4]>0);k=0;}const double x=m[j],e=std::abs(x-o[k]);se+=e*e;ss+=x*x;if(e>w)w=e;if(e>1e-4&&at<0)at=j;}
printf("caso %d: algo %g timbre %g source %g shift %g  sr %g vettore %g  errore %.0f dB  scarto max %.1e  primo >1e-4 a %d  (rms %.3f)\\n",i,q[0],q[1],q[3],q[4],m[n],m[n+1],10*log10(se/(ss+1e-30)+1e-30),w,at,sqrt(ss/n));}}
`);
