// Confronto di dsp/reverb/Plate.h con vb.mi.verb~ dentro Max: node max_plate.js cartella src.wav (src.wav lo scrive max_compare.js).
// Aprire in Max la patch scritta in patch.txt, poi compilare ed eseguire cmp.cpp nella cartella.
const fs=require('fs');const [,,dir,srcwav]=process.argv;const d=dir.replace(/\\/g,'/');fs.copyFileSync(srcwav,d+'/src.wav');
// time, diffusion, damp, hp, lfo
const cases=[[.55,.62,.4,.15,.5],[.9,1,0,0,.05],[1.1,.3,.7,.6,3]],len=44100*3,tag=Date.now().toString(36);const boxes=[],lines=[];let id=0;
const add=(text,x,y,o={})=>{boxes.push({box:{id:'obj-'+(++id),maxclass:'newobj',text,numinlets:1,numoutlets:1,outlettype:[''],patching_rect:[x,y,200,22],...o}});return 'obj-'+id;},link=(a,ao,b,bi)=>lines.push({patchline:{source:[a,ao],destination:[b,bi]}});
const gen=(code,ni,no,x,y)=>{const bx=[{box:{id:'obj-1',maxclass:'codebox',code,fontface:0,fontname:'<Monospaced>',fontsize:12,numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill(''),patching_rect:[20,60,600,300]}}],l=[];for(let i=1;i<=ni;i++){bx.push({box:{id:'i'+i,maxclass:'newobj',text:'in '+i,numinlets:0,numoutlets:1,outlettype:[''],patching_rect:[20*i,20,40,22]}});l.push({patchline:{source:['i'+i,0],destination:['obj-1',i-1]}});}for(let i=1;i<=no;i++){bx.push({box:{id:'o'+i,maxclass:'newobj',text:'out '+i,numinlets:1,numoutlets:0,patching_rect:[60*i,400,40,22]}});l.push({patchline:{source:['obj-1',i-1],destination:['o'+i,0]}});}
return add('gen~',x,y,{numinlets:Math.max(ni,1),numoutlets:Math.max(no,1),outlettype:Array(Math.max(no,1)).fill('signal'),patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'dsp.gen',rect:[100,100,700,500],boxes:bx,lines:l}});};
add(`buffer~ src${tag} ${d}/src.wav`,20,20,{numoutlets:2});const lb=add('loadbang',20,500),d1=add('delay 2500',20,530),on=add('startwindow',20,560,{maxclass:'message',numinlets:2}),dac=add('dac~',20,590,{numinlets:2,numoutlets:0}),d2=add('delay 12000',200,560),trg=add('t b b b',200,590,{numoutlets:3});link(lb,0,d1,0);link(d1,0,on,0);link(on,0,dac,0);link(d1,0,d2,0);link(d2,0,trg,0);
cases.forEach(([t,df,dm,h,f],i)=>{const x=260+260*i;add(`buffer~ rec${i}${tag} @samps ${len+1} 2`,x,20,{numoutlets:2});
const a=gen(`Buffer s("src${tag}");\nHistory n(0);\nq = n;\nn = n + 1;\nout1 = peek(s, q, 0);\nout2 = peek(s, q, 1);`,0,2,x,80),e=add('vb.mi.verb~',x,130,{numinlets:2,numoutlets:2,outlettype:['signal','signal']}),b=gen(`Buffer w("rec${i}${tag}");\nHistory n(0);\npoke(w, in1, n, 0);\npoke(w, in2, n, 1);\nn = n + 1;\nif (n >= ${len}) { poke(w, samplerate, ${len}, 0); }\nout1 = 0;`,2,1,x,180);
for(let k=0;k<2;k++){link(a,k,e,k);link(e,k,b,k);}link(b,0,dac,0);
['drywet 1.','time '+t,'diffusion '+df,'damp '+dm,'hp '+(h||'0.'),`lfo ${f} ${f*.6}`].forEach((s,k)=>{const m=add(s,x,220+25*k,{maxclass:'message',numinlets:2});link(lb,0,m,0);link(m,0,e,0);});
const w=add(`; rec${i}${tag} samptype float32; rec${i}${tag} writewave ${d}/m${i}.wav`,200,640+40*i,{maxclass:'message',numinlets:2});link(trg,i,w,0);});
fs.writeFileSync(d+'/patch.txt','pl_'+tag+'.maxpat');fs.writeFileSync(d+'/pl_'+tag+'.maxpat',JSON.stringify({patcher:{fileversion:1,appversion:{major:9,minor:0,revision:0,architecture:'x64',modernui:1},classnamespace:'box',rect:[60,90,1100,800],boxes,lines}}));
fs.writeFileSync(d+'/cmp.cpp',`#include "${require("path").resolve(__dirname,"../dsp/reverb/Plate.h").replace(/\\/g,"/")}"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
int main(){const int n=${len};std::vector<float> s(n*2);FILE*f=fopen("${d}/src.wav","rb");fseek(f,44,0);fread(s.data(),4,s.size(),f);fclose(f);const double c[][5]={${cases.map(c=>'{'+c+'}')}};
for(int i=0;i<${cases.length};i++){plate::Engine e;e.prepare(44100);e.set(c[i][0],c[i][1],c[i][2],c[i][3],c[i][4],false);FILE*g=fopen((std::string("${d}/m")+char('0'+i)+".wav").c_str(),"rb");if(!g){puts("manca il file");continue;}char h[4];int z;fseek(g,12,0);for(;;){fread(h,1,4,g);fread(&z,4,1,g);if(!memcmp(h,"data",4))break;fseek(g,z,1);}std::vector<float> m((n+1)*2);fread(m.data(),4,m.size(),g);fclose(g);double se=0,ss=0,w=0;int at=-1;
for(int j=0;j<n;j++){double o[2];e.tick(s[j*2],s[j*2+1],o[0],o[1]);for(int q=0;q<2;q++){const double x=m[j*2+q],y=std::abs(x-o[q]);se+=y*y;ss+=x*x;if(y>w)w=y;if(y>1e-4&&at<0)at=j;}}
printf("time %g diffusion %g damp %g hp %g lfo %g  sr %g  errore %.0f dB  scarto max %.1e  primo >1e-4 a %d  (rms %.3f)\\n",c[i][0],c[i][1],c[i][2],c[i][3],c[i][4],m[n*2],10*log10(se/(ss+1e-30)+1e-30),w,at,sqrt(ss/n/2));}}
`);
