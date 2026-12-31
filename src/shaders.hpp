#pragma once
#include "vegetation.hpp"
namespace ik {
constexpr char screenVs[] = R"GL(#version 330 core
out vec2 uv;
void main(){
 uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 gl_Position=vec4(uv*2.-1.,1,1);
}
)GL";
constexpr char commonFs[] = R"GL(#version 330 core
uniform vec3 eye,solar,aircraft;
uniform float time,cloud,spin,dawn;
uniform int lighting;
uniform sampler2D grain;
float N(vec2 uv){return texture(grain,uv/256.).r;}
float fractal(vec2 p){
 mat2 r=mat2(1.64,-1.23,1.23,1.64);
 return .53*N(p)+.266*N(r*p)+.134*N(r*r*p)+.07*N(r*r*r*p);
}
vec3 sky(vec3 d){
 float h=max(.0,d.y),s=max(dot(d,solar),.0);
 float glow=pow(s,11.);
 vec3 horizon=mix(vec3(.96,.64,.48),vec3(.895,.859,.733),dawn);
 vec3 c=mix(horizon,vec3(.31,.56,.716),smoothstep(.09,.47,h));
 c=mix(c,vec3(.049,.199,.379),smoothstep(.31,.99,h));
 vec2 q=d.xz/max(.055,h+.035)*vec2(4.,8.5)+vec2(time*.021,-time*.005);
 vec2 stretch=q*vec2(.88,1.42);
 float layer=fractal(stretch*.58+fractal(q*.39)*1.24);
 float veil=fractal(q*2.7+layer*.96);
 float density=layer*.8+veil*.2;
 float band=smoothstep(.445,.678,density)*smoothstep(.055,.34,h);
 float edge=smoothstep(.435,.51,density)*(1.-smoothstep(.49,.65,density));
 vec3 high=mix(vec3(.568,.574,.684),vec3(1.,.844,.713),.23+glow*.52+veil*.22);
 vec3 lining=mix(vec3(1.,.623,.395),vec3(1.,.93,.79),dawn);
 high=mix(high,lining,edge*.71);
 c=mix(c,high,band*cloud*.91);
 c=mix(c,lining,.22*edge*smoothstep(.12,.22,h));
 c+=vec3(.282,.148,.053)*glow+vec3(.259,.162,.065)*pow(s,105.);
 c=mix(c,vec3(1.,.913,.706),smoothstep(.9976,.99966,s)*.63);
 c=mix(c,vec3(1.,.981,.886),smoothstep(.999782,.99984,s));
 if(lighting!=0) c+=vec3(.76,.38,.102)*pow(s,177.)+vec3(3.2,2.1,1.3)*smoothstep(.99980,.99994,s);
 return c;
}
vec3 mist(vec3 c,vec3 p,float d,float sun){
 float f=1.-exp(-d*.00092);
 float layer=exp(-abs(p.y-26.)*.026);
 float bank=smoothstep(52.,280.,d)*layer*(.35+.68*fractal(p.xz*.011+vec2(time*.048,.02*time)));
 vec3 haze=mix(vec3(.329,.508,.684),vec3(.985,.705,.534),pow(sun,8.)*.89);
 c=mix(c,haze,min(.80,f*.84));
 c=mix(c,vec3(.89,.835,.806)+.07*pow(sun,18.),min(.80,bank*cloud*.84));
 return c;
}
)GL";
constexpr char skyFs[] = R"GL(
in vec2 uv;out vec4 color;
uniform mat4 invView;
void main(){
 vec4 ray=invView*vec4(2.*uv-1.,1.,1.);
 vec3 d=normalize(ray.xyz-eye*ray.w);
 color=vec4(sky(d),1.);
}
)GL";
inline const std::string worldVs = std::string("#version 330 core\n") + vegetation::plantGLSL + R"GL(
layout(location=0) in vec3 a;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) in float kind;
uniform mat4 model,vp;
uniform vec3 eye;
uniform float time;
out vec3 pos,nor,col,local;flat out int mat;
void main(){
 local=a;
 pos=(model*vec4(a,1.)).xyz;nor=mat3(model)*n;col=c;mat=int(kind+.1);
 if(mat==7){
    pos.xz+=.075*n.y*breeze(vec2(sin(time*2.7+pos.z),cos(time*1.3+pos.x)));
    pos+=n.y*downwash(pos);
 }
 if(mat==2){
  vec3 rest=pos;
  float shake=.11*sin(time*1.6+pos.z*.29)+.046*sin(3.*time+pos.x);
  pos.xz+=n.y*n.y*breeze(vec2(shake,.14*shake));
  pos+=n.y*n.y*downwash(pos);
  pos+=leafFlutter(rest,eye,time,.55*n.y*(1.-.75*smoothstep(120.,165.,rest.y)));
 }
 gl_ClipDistance[0]=pos.y+.01;
 gl_Position=vp*vec4(pos,1.);
}
)GL";
// Carte de profondeur locale partagée entre la scène et son reflet.
constexpr char shadowVs[] = R"GL(#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
uniform mat4 sunVP;
out vec2 uv;
void main(){
 float variant=floor(fract(n.z*.872)*4.);
 uv=vec2((variant+.5+.498*n.x)*.25,n.y);
 gl_Position=sunVP*vec4(p,1.);
}
)GL";
constexpr char shadowFs[] = R"GL(#version 330 core
in vec2 uv;
uniform int needles;
uniform sampler2D spruce;
void main(){
 if(needles!=0 && texture(spruce,uv).r<.31)discard;
}
)GL";
constexpr char worldFs[] = R"GL(
in vec3 pos,nor,col,local;flat in int mat;out vec4 color;
uniform int progress,phantom;
uniform vec2 pixel;
uniform sampler2D mirror,mirrorDepth,shadow,spruce;
uniform int grade,gates,vehicle,river;
uniform bool seine;
uniform vec2 rippleUp,climate,mirrorParams;
uniform vec4 rotorJet,rotorMotion;
uniform vec3 waterBody;
uniform mat4 vp;
uniform int wakeCount;
uniform vec4 boats[4];
uniform vec3 strike,flow;
uniform sampler2DShadow solarDepth;
uniform mat4 sunVP;
// Filtrage matériel et quatre échantillons décalés pour adoucir les bords.
float sunlight(vec3 p){
 vec3 uv=(sunVP*vec4(p,1.)).xyz*.5+.5;
 float border=max(abs(uv.x-.5),abs(uv.y-.5));
 if(border>=.5||uv.z<.0||uv.z>1.)return 1.;
 uv.z-=.00038;
 vec2 s=vec2(1.)/vec2(textureSize(solarDepth,0));
 float sum=texture(solarDepth,uv+vec3(s*vec2(.73,.41),0.))
          +texture(solarDepth,uv+vec3(s*vec2(-.73,-.41),0.))
          +texture(solarDepth,uv+vec3(s*vec2(-.41,.73),0.))
          +texture(solarDepth,uv+vec3(s*vec2(.41,-.73),0.));
 return mix(.25*sum,1.,smoothstep(.42,.497,border));
}
uniform float opacity;
void main(){
 if(phantom>0){color=vec4(.15,1.,.94,.27);return;}
 if(mat==7){color=vec4(col,1.);return;}
 vec3 n=normalize(nor);vec3 d=pos-eye;float len=length(d);d/=max(len,.00001);
 float sun=max(0.,dot(d,solar));
 vec3 base=col;
 vec3 light=normalize(vec3(-.72+.35*dawn,.38+.44*dawn,-.54));

 if(mat==6){
  vec2 p=pos.xz;
  float t=time;
  float r=N(p*vec2(4.3,18.3)+vec2(.77,-1.91)*t);
  float q=N(p*vec2(1.47,6.1)+vec2(.59,.87)*t);
  float w=N(p*vec2(.25,.68)+vec2(-.12,.28)*t);
  float chop=N((p+vec2(.22,-.13)*t)*vec2(.84,2.1));
  // A fast FPV pass can cross several ripples between samples even if
  // each ripple is spatially resolved. The rotor wake follows the drone,
  // so only apply the shutter distance to the underlying surface.
  vec2 dx=dFdx(p),dy=dFdy(p);
  float xx=dot(dx,dx), yy=dot(dy,dy), xy=dot(dx,dy);
  // The longest axis of the image footprint is invariant under FPV roll.
  float footprint=seine?sqrt(.5*(xx+yy+sqrt((xx-yy)*(xx-yy)+4.*xy*xy))):sqrt(max(xx,yy));
  float span=max(footprint,mirrorParams.y);
  float fine=1.-smoothstep(.014,.079,span);
  r=mix(.5,r,fine);
  q=mix(.5,q,1.-smoothstep(.07,.34,span));
  chop=mix(.5,chop,1.-smoothstep(.23,.89,span));
  w=mix(.5,w,1.-smoothstep(.68,2.1,span));
  float wave=(q-.5)*.37+(r-.5)*.33+(w-.5)*.12+(chop-.5)*.18;
  vec3 rotor=rotorRipples(p,t,footprint,rotorJet,rotorMotion);
  vec2 capillary=waterChop(p,t,span);
  vec2 localSlope=.68*capillary+rotor.xy;
  float wake=0.;
  float pillars=0.;
  if(gates!=0)for(int i=0;i<3;i++){
   vec2 gate=i==0?vec2(0,-20):i==1?vec2(-5,-47):vec2(4,-74);
   float dist=length(gate-p);
   float damp=max(0.,1.-dist*.22);
   if(grade>0&&damp>0.)wake+=sin(11.*dist-t*2.65+w)*damp*damp*(1.-smoothstep(.08,.22,span));
   pillars+=.55*max(0.,1.-dist*.64);
  }
  float depth=min(length((p-vec2(27.8,-87.5))*vec2(.65,1.)),length((p-vec2(-66.5,-126.5))*vec2(.65,1.)));
  if(river!=0){
    pillars=.41*(1.-smoothstep(2.7,5.1,length(p-vec2(47.,-46.))));
    pillars+=.31*(1.-smoothstep(1.0,4.1,length(p-vec2(77.53,-85.49))));
  } else pillars+=.41*(1.-smoothstep(3.,7.,depth));
  vec2 uv=gl_FragCoord.xy*pixel;
  float jitter=clamp(23./len,.23,1.);
  vec2 offset=vec2((wave+.19*(w-.5))*.021,((r-.5)*.012+(q-.5)*.023+(w-.5)*.025+.017*wake))*jitter;
  vec2 mirrorSlope=localSlope;
  float mirrorWeight=jitter, unresolved=0.;
  if(seine){
    // Match riverCoherence in gpu/water_pixel.glsl. A visible micro-ripple
    // can still fold a reflected arch if it carries the entire mirror.
    // Keep fine noise in the lighting normal, not in the reflected ray.
    vec3 rate=(footprint/pixel.y)*vec3(.0085,.037,.105);
    vec3 keep=inversesqrt(1.+rate*rate);
    vec2 swell=sin(vec2(dot(p,vec2(.22,-.38)),dot(p,vec2(.61,.14)))-vec2(.92,.78)*t);
    float gustPatch=seineGust(swell,eye.y,footprint);
    vec2 piers=seinePiers(p,t,span,swell);
    localSlope+=.066*piers;
    vec2 wind=sin(vec2(dot(p,vec2(2.68,.54)),dot(p,vec2(-.88,3.05)))-vec2(4.93,5.21)*t+swell.yx);
    vec2 surface=(.40*swell+.17*swell.yx)*keep.x*(1.-smoothstep(.75,3.6,footprint));
    surface+=((.22+.26*climate.x+.14*gustPatch)*wind*(1.-smoothstep(.26,.82,span))+piers)*keep.y;
    mirrorSlope=.061*surface+capillary*(.13+.25*fine)*keep.z+.68*rotor.xy;
    mirrorWeight=(1.-smoothstep(35.,440.,len))*smoothstep(0.,.09,abs(d.y));
    unresolved=(1.-keep.y)*(1.+gustPatch)*mirrorWeight;
    offset=vec2(0.);
  }
  vec2 slope=vec2(0.);
  float foam=0., crest=0., churn=0.;
  if(strike.z>=-.4){
   float age=max(0.,strike.z);
   float power=flow.z;
   vec2 drift=flow.xy;
   vec2 delta=p-strike.xy;
   float path=clamp(dot(delta,drift)/max(.0001,dot(drift,drift)),0.,1.);
   vec2 q=delta-drift*min(path,smoothstep(.0,.117,age));
   float r=length(q);
   if(r<.61+2.55*age+power*.69){
    float ripples=fractal(p*vec2(14.,21.)+vec2(age*2.,-age*.82));
    float bubbles=N(p*117.+age*2.);
    float turbulence=(ripples-.5)*.084+(bubbles-.5)*.019;
    vec2 dir=q/max(.001,r);
    float waveR=r+turbulence;
    float lead=.117+age*(1.015+.39*power);
    float envelope=exp(-abs(waveR-lead)*8./(1.+age))*(1.-smoothstep(.0,.16,r-lead));
    float rip=sin((waveR-lead)*34.-age*3.25);
    float secondary=sin(49.*waveR-26.*age)*exp(-abs(r-.55*age-.13)*5.5);
    float pulse=smoothstep(.0,.045,age)*exp(-age*.74);
    float wake=(.37+power*.95)*pulse*(rip*envelope+.5*secondary);
    slope=dir*wake+vec2(bubbles-.5,ripples-.5)*pulse*exp(-2.5*r);
    offset+=slope*vec2(.045,.126);
    crest=smoothstep(.06,.68,wake)*.58;
    float width=.145+.21*power+age*.26;
    churn=(1.-smoothstep(.0,width,r))*pulse;
    float cells=smoothstep(.414,.63,ripples*.66+bubbles*.34);
    float rim=exp(-abs(waveR-(.095+.86*age))*(28.-7.*power));
    foam=clamp((1.75*churn+rim*(.37+power)*pulse)*(.16+.96*cells),0.,1.);
    foam+=.38*envelope*pulse*smoothstep(.60,.82,bubbles)*exp(-age*1.6);
   }
  }
  if(river==2&&!seine){
    float micro=N(p*vec2(9.,23.)+vec2(-2.2,1.37)*t);
    offset*=.71;
    offset+=vec2(micro-.5,(micro-.5)*.51)*.005*jitter*fine;
  }
  float trail=0.;
  for(int i=0;i<wakeCount;i++){
     vec2 local=p-boats[i].xy;
     float back=10.4-dot(local,boats[i].zw);
     if(back<=0.||back>=65.)continue;
     float across=abs(dot(local,vec2(boats[i].w,-boats[i].z)));
     float swell=across-(1.4+.203*back+.43*(chop-.5));
     float envelope=smoothstep(0.,8.,back)*(1.-smoothstep(24.,65.,back));
     float line=exp(-abs(swell)*1.48)*envelope;
     float wash=smoothstep(19.,23.,back)*(1.-smoothstep(23.,59.,back))*(1.-smoothstep(1.,5.,across));
     trail+=line+wash*(.46+.63*q);
     offset+=vec2(.02,.07)*jitter*(line+wash)*wave;
  }
  if(climate.x>0.)offset+=climate.x*.012*vec2(r-.5,q-.5)*fine;
  // Two wind directions at different spatial scales. The projected vertical
  // follows the horizon when the FPV camera banks.
  vec2 axis=rippleUp;
  vec2 crosswind=vec2(axis.y,-axis.x);
  vec2 facet=vec2(0.);
  if(lighting!=0){
    vec2 side=mat2(.863,.505,-.505,.863)*p;
    float swell=N(side*vec2(.31,1.38)+vec2(.12,-.56)*t)-.5;
    float detail=N(side*vec2(2.36,11.1)+vec2(-.87,1.65)*t)-.5;
    detail*=1.-smoothstep(.048,.21,span);
    swell*=1.-smoothstep(.34,1.3,span);
    facet=vec2(.054*swell+.043*detail,.083*swell+.102*detail);
    if(!seine)offset=offset*vec2(.79,1.18)+facet*vec2(.063,.116)*jitter;
  }
  offset=crosswind*offset.x+axis*offset.y;
  // First-order deviation of the reflection ray in the mirrored view.
  // Project world-space slopes even when looking straight down or rolling.
  vec4 bend=vp*vec4(-d.y*mirrorSlope.x,dot(d.xz,mirrorSlope),-d.y*mirrorSlope.y,0.);
  offset+=.32*(bend.xy-(2.*uv-1.)*bend.w)*(len*gl_FragCoord.w)*mirrorWeight;
  // At a quay or bank the reflection has almost no path left beyond
  // the surface. Limit the displacement to that projected gap to stop
  // distorted samples from reaching the clipped sky behind the shore.
  vec2 texel=1./vec2(textureSize(mirror,0));
  float reflectedZ=textureLod(mirrorDepth,uv,0.).r;
  float gap=clamp((reflectedZ-gl_FragCoord.z)*mirrorParams.x/gl_FragCoord.w,0.,1.);
  vec2 gradient=vec2(dFdx(d.y),dFdy(d.y))/pixel;
  float clearance=abs(d.y)*gap/max(length(gradient),.001);
  float limit=min(.012+.017*min(1.,length(slope)),max(.08*texel.y,.52*clearance));
  offset*=.65;
  offset*=inversesqrt(1.+dot(offset,offset)/(limit*limit));
  offset*=smoothstep(vec2(0.),abs(offset)+.003,min(uv,1.-uv));
  // The mirror is often smaller than the scene. Keep a minimum bilinear
  // footprint in actual mirror texels, even when the wave crosses zero.
  float roughness=smoothstep(.008,.20,span);
  float room=smoothstep(0.,5.*texel.y,clearance);
  vec2 center=uv+offset-axis*texel*(1.-room);
  vec2 extent=texel*mix(.36,1.04+.48*roughness,room);
  // The GL mirror has no mip pyramid. Broaden the existing taps smoothly
  // for unresolved ripples without crossing the stone/water contact.
  float scatter=room*unresolved*(1.25/1200.);
  if(seine)extent=sqrt(extent*extent+scatter*scatter);
  vec2 spread=extent*vec2(.52,1.);
  vec3 mid=textureLod(mirror,center,0.).rgb;
  vec3 a=textureLod(mirror,center-spread,0.).rgb;
  vec3 b=textureLod(mirror,center+spread,0.).rgb;
  vec3 refl=.50*mid+.25*(a+b);
  if(lighting!=0){
    vec2 across=extent*vec2(1.,-.52);
    vec3 c=textureLod(mirror,center+across,0.).rgb;
    vec3 e=textureLod(mirror,center-across,0.).rgb;
    // Keep lamp highlights on the filtered wave, not on independent rays.
    vec3 streaks=max(a-.91,0.)+max(b-.91,0.)+max(c-.91,0.)+max(e-.91,0.);
    refl=.36*mid+.16*(a+b+c+e)+streaks*(lighting==2?.17:.065);
  }
  vec2 tilt=vec2(.106*(q-.5)+.058*(chop-.5),.235*wave+.028*wake)+facet+localSlope+.71*slope;
  vec3 waterN=normalize(vec3(tilt.x,1.,tilt.y));
  float angle=clamp(-dot(d,waterN),0.,1.);
  float fres=clamp(.19+.79*pow(1.-angle,3.8)+.11*wave,.13,.975);
  vec3 body=waterBody*(1.+.54*wave+.17*(w-.5));
  if(lighting==2)body*=vec3(.36,.33,.48);
  if(lighting==1)body*=vec3(.91,.8,.82);
  vec3 water=mix(body,refl*vec3(.88,.947,.995),fres);
  float matchLight=max(0.,dot(reflect(d,waterN),solar));
  float glint=pow(matchLight,mix(440.,124.,roughness))*mix(.78,.21,roughness);
  float halo=pow(matchLight,59.);
  float spark=pow(max(0.,dot(d.xz/max(length(d.xz),.001),normalize(solar.xz))),135.)*
              smoothstep(.08,.34,wave)*(.8-.65*roughness);
  if(lighting==0){
    water=mix(water,vec3(1.,.694,.33),.16*halo);
    water=mix(water,vec3(1.,.875,.633),min(.94,glint*.93+spark*.53));
  }
  water+=vec3(.04,.077,.089)*wave+.027*wake;
  water+=vec3(.105,.156,.163)*rotor.z*(lighting==2?.4:1.);
  water*=1.-min(.7,pillars);
  if(detailed||river==2){
    float sunmap=sunlight(pos+vec3(.035*wave,0.,.04*(q-.5)));
    if(lighting==0)water*=mix(vec3(.63,.77,.84),vec3(1.),sunmap);
    else if(lighting==1){
       water*=mix(vec3(.77,.85,.904),vec3(1.),sunmap);
       water+=vec3(1.,.686,.33)*(.158*halo+1.57*glint+.45*spark)*sunmap;
    }
    if(lighting!=0 && river==2){
       float spill=lampField(pos);
       water+=vec3(.68,.313,.098)*spill*(lighting==2?1.13:.46)*(.77+wave);
    }
    // Le reflet des lampes se brise dans les rides au pied du ponton.
    if(depth<16. && river==0){
     vec2 nearDock=pos.x>0.?vec2(27.8,-87.5):vec2(-66.5,-126.5);
     vec2 v=p-nearDock+vec2(.17*wave,.075*(w-.5));
     float drift=length(v*vec2(.35,1.));
     float lamp=exp(-abs(abs(v.y)-3.72)*2.5-abs(abs(v.x)-5.8)*.70);
     water+=vec3(.5,.205,.046)*lamp*smoothstep(-.05,.17,wave)*(1.-.7*dawn);
     water*=.64+.36*smoothstep(1.,4.7,drift);
    }
  }
  if(strike.z>=-.4){
   water=mix(water,vec3(.11,.46,.51),.64*churn);
   water=mix(water,vec3(.69,.875,.87),crest*.52);
   water=mix(water,vec3(.9,.989,.984),clamp(foam,0.,.95));
   water+=vec3(.86,.644,.33)*crest*.18;
  }
  water=mix(water,vec3(.7,.82,.83)*(lighting==2?.51:1.),min(.87,trail*(.17+.59*r)));
  if(lighting!=2) water=mist(water,pos,len,sun);
  else water=mix(water,vec3(.137,.206,.325),1.-exp(-len*.00055));
  if(river!=0){
    float horizon=min(5210.,2920.+abs(eye.y)*1.85);
    vec3 air=mix(vec3(.762,.79,.819),vec3(1.,.765,.574),pow(sun,8.));
    if(lighting==2)air=mix(vec3(.26,.32,.49),vec3(.92,.463,.293),pow(sun,6.));
    water=mix(water,air,smoothstep(.55*horizon,horizon,len));
  }
  float storm=climate.x+climate.y;
  if(storm>0.){
     water*=mix(vec3(1.),vec3(.68,.81,.92),storm);
     vec3 air=mix(vec3(.48,.57,.65),vec3(.784,.823,.859),climate.y);
     water=mix(water,air*(lighting==2?.51:1.),1.-exp(-len*.002*storm));
  }
  if(seine)water=mix(water,ikParisRim(d,solar,lighting==2,climate),ikParisMist(pos.xz,len,climate));
  color=vec4(water,1.);return;
 }
 if(mat==1){
  float a=fractal(pos.xz*.019+pos.y*.014);
  float b=fractal(pos.xz*.182+pos.y*.103);
  vec2 rockUV=vec2(pos.x*.86+pos.z*.6,pos.y*.91+pos.x*.23-pos.z*.18);
  float strata=fractal(rockUV*vec2(.072,.39)+a*2.4);
  float crack=abs(2.*strata-1.);
  vec3 face=normalize(cross(dFdx(pos),dFdy(pos)));if(face.y<0.)face=-face;
  n=normalize(mix(n,face,.19)+vec3(a-.53,crack*.59-.16,b-.46)*.84);
  vec3 stone=mix(vec3(.109,.13,.159),vec3(.515,.474,.445),.58*a+.17*b+.25*strata);
  float snowLine=pos.y+(a-.5)*109.+(b-.5)*107.+(n.y-.7)*207.+(strata-.5)*82.;
  float snow=smoothstep(119.,165.,snowLine)*smoothstep(.09,.61,n.y+b*.34);
  vec3 snowc=mix(vec3(.568,.713,.88),vec3(.994,.968,.897),smoothstep(.05,.81,dot(n,light)+.51*b));
  vec3 c=mix(stone*(.72+.35*smoothstep(.013,.18,crack)),snowc,snow);
  float grass=(1.-smoothstep(22.,106.,pos.y))*smoothstep(.47,.80,n.y);
  c=mix(c,mix(vec3(.062,.127,.106),vec3(.372,.38,.187),a),grass);
  float diff=max(0.,dot(n,light));
  float amber=smoothstep(.035,.76,diff)*(.69+.31*col.g);
  c*=mix(vec3(.42,.545,.76),mix(vec3(1.58,1.053,.75),vec3(1.18,1.15,1.05),dawn),amber);
  c+=vec3(.124,.044,.014)*pow(sun,8.)*diff;
  c*=col.r*(.79+.39*b);
  float pebbles=grade==0?.5:fractal(pos.xz*1.6+pos.y*.91);
  c=mix(c,vec3(.115,.121,.121)*(.5+1.6*pebbles),1.-smoothstep(.2,2.7,pos.y+b));
  c*=.81+pebbles*.39;
  c*=mix(1.,texture(shadow,(pos.xz+vec2(512.,592.))/1024.).r,1.-smoothstep(80.,160.,pos.y));
  base=c;
 }else if(mat==2){
  float h=nor.y;float u=abs(nor.x);
  float variant=floor(fract(nor.z*.872)*4.);
  vec2 uv=vec2((variant+.5+.498*nor.x)*.25,h);
  vec2 needles=texture(spruce,uv).rg;
  if(needles.r<(detailed?.27:.36))discard;
  float cap=needles.g/max(.2,needles.r);
  float shading=clamp(.72+.56*nor.x*cos(nor.z)+.45*cap,.36,1.28);
  base=mix(vec3(.018,.056,.063),col,.24+.76*h)*shading*(.45+.79*cap);
  base+=vec3(.335,.161,.039)*smoothstep(.41,.89,u+cap*.36)*h*(.45+.55*sun);
  base+=vec3(.069,.052,.025)*pow(h,4.)*sun;
  if(detailed){
    float cover=smoothstep(.15,.83,cap);
    float upLight=smoothstep(.09,.92,h);
    vec3 shaded=mix(vec3(.018,.062,.074),col,cover*.72+upLight*.23);
    float rad=nor.x*cos(nor.z);
    float side=clamp(.65+.37*rad+.21*cover,.25,1.26);
    base=shaded*side*(.42+.48*cover+.43*upLight);
    float scatter=pow(clamp(.52*cover+.36*u+.27*upLight,.0,1.),3.);
    base+=vec3(.50,.295,.088)*scatter*(.33+.67*sun);
    float fadeShadow=1.-smoothstep(100.,145.,len);
    if(fadeShadow>0.)base*=mix(vec3(.66,.775,.84),vec3(1.),1.-fadeShadow*(1.-sunlight(pos+solar*.18)));
  }
  if(h<.089)base=vec3(.088,.064,.043);
 }else if(mat==8){
  vec3 q=pos-(pos.x>0.?vec3(27.8,1.32,-87.5):vec3(-66.5,1.42,-126.5));
  q.x*=sign(pos.x);
  float grainWood=N(vec2((pos.x+pos.z)*3.,abs(n.y)>.75?q.x*95.:pos.y*151.));
  float uneven=N(vec2((pos.x+pos.z)*.65,pos.y*21.));
  float overhang=smoothstep(1.7,3.32,q.y);
  float lamp=exp(-2.2*length(q-vec3(-3.44,2.57,0.)));
  float railing=exp(-2.1*length(vec3(q.x+6.4,q.y-1.2,abs(q.z)-3.78)));
  base=col*(.41+.34*grainWood+.21*uneven+.56*abs(dot(n,light)))*(1.-.39*overhang);
  base+=vec3(.69,.31,.05)*(lamp+railing);
  base*=.69+.31*smoothstep(-.5,.4,q.y);
  if(detailed){
    float u=abs(n.x)>.7?pos.z:pos.x;
    vec2 uv=abs(n.y)>.75?q.zx:vec2(u,q.y);
    float plank=floor(uv.y*4.695);
    float warble=N(uv*vec2(.89,2.1)+plank);
    float grain=N(vec2(uv.x*2.7,uv.y*86.+warble*2.));
    float knot=abs(sin(grain*4.+uv.y*186.+warble*7.));
    float join=abs(fract(uv.y*4.695)-.5);
    float seam=smoothstep(.37,.5,join)*(1.-smoothstep(.08,.47,fwidth(uv.y)*4.695));
    float facing=max(.0,dot(n,solar));
    base*=.85+.22*grain+.16*warble-.29*seam;
    base*=1.-.135*knot*(1.-smoothstep(.05,.4,fwidth(uv.y)*18.));
    base*=vec3(.84,.898,.987)+vec3(1.09,.803,.417)*facing;
    base+=vec3(.34,.101,.012)*lamp;
    float window=exp(-abs(q.x+3.26)*.54-abs(q.y-1.6)*1.1-abs(abs(q.z)-1.9)*.95);
    float lantern=exp(-length(vec3(abs(q.z)-3.78,q.y-1.16,q.x+6.32))*1.91);
    base+=vec3(.312,.121,.023)*(window+1.6*lantern)*(1.-.66*dawn);
  }
 }else if(mat==15){
  float curtain=N(vec2((pos.x+pos.z)*7.,pos.y*.91));
  float skyLight=smoothstep(-.26,.63,reflect(d,n).y);
  float edge=pow(1.-abs(dot(n,d)),2.);
  base=mix(col*vec3(1.,.98,.91),vec3(.99,.859,.66),curtain*curtain);
  base*=.83+.18*curtain;
  base=mix(base,vec3(.28,.439,.51)+vec3(.37,.33,.29)*skyLight, .09+edge*.51+.48*dawn);
 }else if(mat==9){
  base=mix(col,vec3(1.,.836,.45),.23+.43*N(pos.xz));
  base*=1.-dawn*.56;
 }else{
  if(dot(n,d)>0.)n=-n;
  float diffuse=max(dot(n,light),0.);
  float rim=pow(1.-max(0.,dot(-d,n)),3.);
  vec3 bounced=vec3(.38,.47,.57)+vec3(.26,.26,.23)*max(n.y,0.);
  float spec=pow(max(0.,dot(n,normalize(light-d))),32.);
  base=col*(bounced+vec3(1.06,.80,.52)*diffuse)+vec3(1.,.75,.52)*spec*.61+vec3(.26,.32,.4)*rim;
  base+=vec3(.19,.109,.045)*max(0.,dot(n,-solar));
  if(vehicle!=0&&mat==0){
   vec3 refl=reflect(d,n);
   float env=smoothstep(-.28,.73,refl.y);
   float abrasion=N((local.xz+local.y*.49)*vec2(730.,105.));
   float ao=.59+.41*smoothstep(-.017,.041,local.y+max(0.,abs(local.x)-.028)*.53);
   float black=1.-smoothstep(.15,.43,max(col.r,col.g));
   float sheen=pow(max(0.,dot(refl,solar)),30.);
   base=base*ao*(.88+.20*abrasion);
   base+=mix(vec3(.016,.052,.065),vec3(.185,.254,.332),env)*(.17+.37*black+.42*rim);
   base+=vec3(1.,.539,.21)*(.46*sheen+.28*rim*max(.0,dot(n,solar)));
   base+=vec3(.16,.18,.224)*exp(-abs(refl.y)*13.)*(.44+black*.44);
  }
  if(mat==3)base=col*1.37;
  if(mat>=10&&mat<13)base=mat-10<progress?vec3(.08,.99,.82):mat-10==progress?vec3(1.,.861,.435):vec3(.78,.393,.18);
  if(mat==13)base=col*(.39+.72*diffuse)+vec3(.8,.71,.64)*(.59*spec+.45*rim);
  if(mat==4||mat==14){
   vec2 p=pos.xz;
   vec2 local=fract(p*1.1)-.5;
   vec2 f=abs(local);
   float edge=max(f.x,f.y);
   float aa=clamp(fwidth(edge),.0001,.05);
   float joint=smoothstep(.492-aa,.496+aa,edge);
   float bevel=smoothstep(.479-aa,.487+aa,edge)-joint;
   float bolt=length(f-.44);
   float bolts=1.-smoothstep(.013,.016+aa,bolt);
   float roll=N(p*vec2(.66,103.));
   float grit=N(p*151.);
   float wear=N(p*17.9)*.39+roll*.29+grit*.32;
   float panels=N(floor(p*1.1)+.5);
   float rain=max(0.,dot(reflect(d,n),solar));
   vec3 plate=mix(vec3(.103,.14,.164),vec3(.24,.309,.4),wear+.22*panels);
   plate+=vec3(.39,.202,.045)*pow(rain,19.)*(.22+.78*roll);
   plate+=vec3(.048,.066,.094)*bevel+vec3(.2,.205,.21)*bolts;
   if(mat==14) plate=mix(plate,col*(.72+.34*wear),smoothstep(.158,.328,wear));
   base=plate*(1.-.56*joint);
   float elev=max(0.,aircraft.y-pos.y);
   vec2 toDrone=p-aircraft.xz+solar.xz*elev*1.16;
   base*=1.-.7*exp(-dot(toDrone,toDrone)/(.017+.13*elev*elev)-1.65*elev);
  }
 }
 if(detailed && vehicle==0 && (mat==8||mat==0||mat==13||mat==14||mat==4)){
  float vis=sunlight(pos+n*.043);
  base*=mix(vec3(.655,.739,.85),vec3(1.),vis);
 }
 if(lighting!=0){
    if(lighting==2)base*=vehicle!=0?vec3(.68,.74,.91):vec3(.46,.547,.722);
    if(mat==3 || mat==9 || mat==15)base+=col*(lighting==2?1.18:.57);
    if(mat==4 || mat==14)base+=vec3(.107,.185,.24)*pow(max(0.,1.-abs(dot(n,d))),3.);
    if(vehicle!=0 && mat==0 && lighting==1)
        base+=vec3(.47,.276,.124)*pow(max(0.,dot(reflect(d,n),solar)),42.);
 }
 if(len>1.3 && lighting!=2)base=mist(base,pos,len,sun);
 if(pos.y>2.385&&pos.y<3.025&&abs(aircraft.y-pos.y)<2.2&&mat!=4&&mat!=14){
  float elev=max(0.,aircraft.y-pos.y);
  vec2 foot=pos.xz-aircraft.xz-vec2(.57,.34)*elev;
  base*=1.-.56*exp(-dot(foot,foot)/(.012+.085*elev*elev)-2.*elev);
 }
 color=vec4(base,opacity);
}
)GL";
// Réservé au profil Élevé. Luminances diffuses et rayons occultés par les crêtes.
constexpr char haloFs[] = R"GL(#version 330 core
in vec2 uv;out vec4 color;
uniform sampler2D scene,depth;
uniform vec2 pixel,sunuv;
uniform int lighting,reverseZ;
void main(){
 vec3 glow=vec3(0.);
 float occlusion=0.;
 vec2 ray=sunuv-uv;
 float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
 for(int i=0;i<12;i++){
   float theta=float(i)*2.39996;
   vec2 q=vec2(cos(theta),sin(theta));
   vec2 box=vec2(float(i%4)-1.5,float(i/4)-1.)*vec2(1.,1.32);
   vec3 c=texture(scene,uv+pixel*(lighting==0?q*(1.9+.74*float(i)):box)).rgb;
   float l=max(c.r,max(c.g,c.b));
   if(lighting==0)glow+=c*smoothstep(.74,1.,l)*smoothstep(.25,.68,dot(c,vec3(.24,.67,.09)));
   else glow+=c*smoothstep(.64,1.28,l)*(.5+.5*min(l,2.1));
   vec2 sampleUV=uv+ray*((float(i)+jitter)*.047);
   float z=texture(depth,sampleUV).r;
   occlusion+=reverseZ!=0?float(z==0.):step(.9999998,z);
 }
 float proximity=1.-smoothstep(.08,.72,length(ray*vec2(pixel.y/pixel.x,1.)));
 color=vec4(glow/12.,occlusion/12.*proximity);
}
)GL";
constexpr char postFs[] = R"GL(#version 330 core
in vec2 uv;out vec4 color;uniform sampler2D scene;uniform int menu,fpv;
uniform vec3 impactFX;
uniform vec2 pixel;uniform vec2 sunuv;
uniform sampler2D depth,fog,halo,unfiltered;
uniform int volumetric;
uniform float focus;
uniform vec2 projection;
uniform int contactShading,reverseZ;
uniform int lighting;
uniform float farClip;
float cameraDepth(vec2 q){
 float nearZ=fpv!=0?.038:.075;
 float d=textureLod(depth,q,0.).x;
 float ratio=nearZ/farClip;
 // Keep d small at distance rather than subtracting it from 1 first.
 return nearZ/(reverseZ!=0 ? ratio+d*(1.-ratio) : 1.-d*(1.-ratio));
}
float skyMask(vec2 p){
 float z=texture(depth,p).r;
 return reverseZ!=0?float(z==0.):step(.9999998,z);
}
vec3 viewPoint(vec2 q){
 return vec3((q*2.-1.)*projection,-1.)*cameraDepth(q);
}
// Reconstruct a normal from the smoother side of a depth edge. Reject the
// background, so a passing cable does not darken an entire facade.
float occlusion(vec2 p,out vec3 v,out vec3 n){
 vec2 q=(floor(p/pixel)+.5)*pixel;
 v=viewPoint(q);
 n=vec3(0.);
 if(v.z< -260.)return 0.;
 vec3 left=v-viewPoint(q-vec2(pixel.x,0.)),right=viewPoint(q+vec2(pixel.x,0.))-v;
 vec3 down=v-viewPoint(q-vec2(0.,pixel.y)),up=viewPoint(q+vec2(0.,pixel.y))-v;
 vec3 dx=abs(left.z)<abs(right.z)?left:right;
 vec3 dy=abs(down.z)<abs(up.z)?down:up;
 n=normalize(cross(dx,dy)+vec3(0.,0.,1.e-13));
 float radius=clamp(-v.z*.050,.16,4.2);
 float reach=clamp(radius/(-2.*v.z*projection.y*pixel.y),3.,37.);
 float occ=0.;
 vec2 dir=vec2(.932,.362);
 // More samples on nearby receivers only. The pattern never rotates with time.
 float closeWeight=1.-smoothstep(14.,33.,-v.z);
 for(int j=0;j<12;j++){
    float s=(float(j)+.8)/12.;
    vec2 h=q+round(dir*(1.+reach*s*s))*pixel;
    vec3 other=viewPoint(h)-v;
    float len=length(other);
    float cosine=dot(n,other)/max(.0001,len);
    occ+=max(cosine-.095,0.)*(1.-smoothstep(.15,1.,len/radius));
    dir=mat2(-.73737,.67549,-.67549,-.73737)*dir;
 }
 // Keep the twelve base directions when changing distance. A denser
 // cross samples the skirting/plinth contact, fading before mid-range.
 if(closeWeight>.001){
    float fine=0.;
    for(int k=0;k<4;k++){
       vec3 other=viewPoint(q+round(dir*reach*.33)*pixel)-v;
       float len=length(other);
       fine+=max(dot(n,other)/max(.0001,len)-.095,0.)*(1.-smoothstep(.15,1.,len/radius));
       dir=vec2(-dir.y,dir.x);
    }
    occ=mix(occ,occ*.84+fine*.78,closeWeight);
 }
 return min(.34+.03*closeWeight,occ*.10)*(1.-smoothstep(145.,260.,-v.z));
}
// Screen-space reflections on selected panes, metal and damp asphalt.
// Inverse depth is affine along the projected ray. Reject discontinuities
// and fade back to the material's environment at the edges of the screen.
vec3 reflection(vec2 p,vec3 v,vec3 n,vec3 base,float gloss){
    if(gloss<.035 || v.z< -165. || dot(n,n)<.6)return base;
    // The FPV lens warps p between texel centres. Intersect the actual
    // viewing ray with the receiver plane instead of snapping a whole
    // reflection to the nearest depth sample.
    vec3 direction=vec3((p*2.-1.)*projection,-1.);
    vec3 incoming=normalize(direction);
    vec3 ray=reflect(incoming,n);
    float incidence=-dot(n,incoming);
    if(incidence<.035)return base;
    v=direction*(dot(n,v)/dot(n,direction));
    gloss*=smoothstep(.035,.095,gloss)*smoothstep(.035,.15,incidence);
    float reach=min(155.,12.-v.z*4.);
    if(ray.z>.001)reach=min(reach,-.95*v.z/ray.z);
    vec3 end=v+ray*reach;
    vec2 start=p;
    vec2 delta=.5-.5*end.xy/(end.z*projection)-start;
    vec2 bounds=mix(start,1.-start,greaterThan(delta,vec2(0.)))/max(abs(delta),vec2(.0001));
    float stop=min(1.,min(bounds.x,bounds.y));
    float pixels=length(delta/pixel);
    if(stop*pixels<5.)return base;
    float low=0.,prev=0.;
    vec2 invZ=-1./vec2(v.z,end.z);
    for(int i=1;i<=20;i++){
        float u=float(i)*.05;
        float high=mix(1.5/pixels,stop,u*(.32+.68*u));
        float z=1./mix(invZ.x,invZ.y,high);
        float gap=z+viewPoint(start+delta*high).z;
        if(gap>0. && prev<0.) {
            for(int j=0;j<5;j++){
                float mid=(low+high)*.5;
                float depthRay=1./mix(invZ.x,invZ.y,mid);
                if(depthRay+viewPoint(start+delta*mid).z>0.) high=mid;
                else low=mid;
            }
            vec2 hit=start+delta*high;
            float hitZ=1./mix(invZ.x,invZ.y,high);
            float err=abs(hitZ+viewPoint(hit).z);
            float edge=min(min(hit.x,hit.y),min(1.-hit.x,1.-hit.y));
            float trust=(1.-smoothstep(.0,.13+.022*hitZ,err))*smoothstep(.002,.088,edge);
            trust*=smoothstep(2.,11.,pixels*high)*(1.-smoothstep(110.,165.,-v.z));
            // Integrate a small footprint at the hit only. A window frame or
            // an HDR street lamp smaller than one pixel otherwise flashes on
            // and off over wet asphalt. The underlying scene stays sharp.
            vec2 tap=pixel*mix(.48,1.08,smoothstep(3.,52.,hitZ));
            vec3 reflected=.25*(textureLod(scene,hit-tap,0.).rgb+textureLod(scene,hit+tap,0.).rgb+
                               textureLod(scene,hit+vec2(tap.x,-tap.y),0.).rgb+
                               textureLod(scene,hit+vec2(-tap.x,tap.y),0.).rgb);
            vec3 hot=max(reflected-.84,0.);
            reflected=min(reflected,.84)+hot/(1.+hot*1.65);
            return mix(base,reflected*vec3(.82,.91,.98),gloss*trust);
        }
        low=high;
        prev=gap;
    }
    return base;
}
float luma(vec3 x){return dot(x,vec3(.25,.65,.1));}
float hash(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
// Hairlines on the protective glass, anchored in lens coordinates. Only
// hard collisions reach this threshold. Sampling never depends on wall time.
float fissure(vec2 q,float slope,float reach,float seed){
 float x=q.x*29.+seed;
 float zig=mix(hash(vec2(floor(x),seed)),hash(vec2(floor(x)+1.,seed)),fract(x));
 float d=q.y-slope*q.x-(zig-.5)*.021;
 float halfPixel=max(pixel.y*.75,.00066);
 float line=exp(-abs(d)/halfPixel)-.78*exp(-abs(d-1.6*halfPixel)/halfPixel);
 return line*step(0.,q.x)*(1.-smoothstep(.48*reach,reach,q.x));
}
void main(){
 vec2 a=uv-.5;vec2 p=uv;
 if(fpv!=0)p=.5+a*(.934+.124*dot(a,a));
 float age=impactFX.x,power=impactFX.y,kick=0.,crack=0.;
 if(power>0.){
   kick=power*exp(-age*12.)*smoothstep(.0,.018,age);
   p.x+=kick*(.014*sin(31.*uv.y+age*38.)+.008*(hash(vec2(floor(uv.y*34.),floor(age*47.)))-.5));
   if(power>.56){
     vec2 q=vec2((.432-impactFX.z*a.x)*pixel.y/pixel.x,a.y-.22);
     float len=smoothstep(.56,.94,power)*smoothstep(.012,.087,age);
     if(q.x>-.16&&q.x<.49&&len>0.){
       crack=fissure(q,-.57,.44*len,2.)+fissure(q,.26,.27*len,4.)
            +fissure(q,-1.95,.25*len,7.)+fissure(-q,-.61,.14*len,5.)
            +fissure(-q,1.24,.15*len,3.)+fissure(q-vec2(.135,-.079),.03,.15*len,6.);
       crack*=len;
       p+=vec2(.003,.002)*crack;
     }
   }
 }
 vec4 surface=texture(scene,p);
 vec3 c=surface.rgb;
 if(kick>.001){
   c.r=texture(scene,p+kick*.017*a).r;
   c.b=texture(scene,p-kick*.017*a).b;
 }
 vec3 ne=texture(scene,p+pixel*vec2(.73,.73)).rgb;
 vec3 se=texture(scene,p+pixel*vec2(.73,-.73)).rgb;
 vec3 nw=texture(scene,p+pixel*vec2(-.73,.73)).rgb;
 vec3 sw=texture(scene,p-pixel*.73).rgb;
 vec3 avg=.25*(ne+se+nw+sw);
 float edge=abs(luma(c)-luma(avg));
 vec2 grad=vec2(luma(ne+se-nw-sw),luma(ne+nw-se-sw));
 float contrast=max(edge,length(grad)*.37);
 float blend=smoothstep(.035,.23,contrast);
 if(volumetric!=0&&contrast>.065){
   vec2 along=vec2(-grad.y,grad.x)*pixel*.69/max(.075,length(grad));
   vec3 tangent=(texture(scene,p-along).rgb+texture(scene,p+along).rgb)*.5;
   c=mix(c,tangent,.69*blend);
 }
 c=mix(c,avg,.063+.24*blend);
 if(contactShading!=0){
    vec3 v,n;
    float ao=occlusion(p,v,n);
    // Sharpen only resolved albedo, never amplify a one-pixel depth
    // discontinuity or the switching point of an offscreen reflection.
    c+=clamp(c-avg,vec3(-.2),vec3(.2))*(.11-.095*blend);
    if(lighting!=0) c=reflection(p,v,n,c,clamp(textureLod(unfiltered,p,0.).a-1.,0.,.78));
    c*=1.-ao*vec3(1.,.945,.84);
 }
 if(focus>0.){
   float dist=cameraDepth(p);
   float coc=smoothstep(.22,1.,abs(1.-focus/max(.1,dist)));
   vec3 blurred=vec3(0.);
   for(int i=0;i<8;i++){
     float ang=float(i)*2.39996;
     blurred+=texture(scene,p+pixel*vec2(cos(ang),sin(ang))*coc*(1.+.39*float(i))).rgb;
   }
   c=mix(c,blurred*.125,coc*.68);
 }
 if(volumetric>0){
   vec4 layer=texture(fog,p);
   float gate=smoothstep(4.,38.,(fpv!=0?.038:.075)/max(.000025,1.-texture(depth,p).r));
   c=c*(1.-gate*layer.a)+layer.rgb*gate;
 }
 vec2 sd=p-sunuv;sd.x*=pixel.y/pixel.x;
 float vis=0.;
 if(lighting!=2 && all(lessThan(abs(sunuv-.5),vec2(.5)))){
   // The high quality daylight halo already integrates sky visibility
   // across the sun. A wire crossing a single depth tap must not flash
   // the entire lens, especially when flying under a bridge.
   if(lighting==1 && abs(volumetric)==2){
     vis=smoothstep(.13,.87,textureLod(halo,sunuv,0.).a);
   }else if(volumetric>0 || lighting!=0){
     vec2 o=vec2(.005,.007);
     vis=skyMask(sunuv)+skyMask(sunuv+o)+skyMask(sunuv-o);
     o.x=-o.x;
     vis+=skyMask(sunuv+o)+skyMask(sunuv-o);
     vis*=.2;
   }else vis=skyMask(sunuv);
   vis*=1.-smoothstep(.468,.5,max(abs(sunuv.x-.5),abs(sunuv.y-.5)));
 }
 float glare=exp(-length(sd)*5.6);
 c+=vec3(.097,.066,.031)*glare*vis;
 c+=vec3(.112,.064,.033)*exp(-abs(sd.y)*173.)*exp(-abs(sd.x)*4.1)*vis;
 if(abs(volumetric)==2){
    vec4 glow=texture(halo,p);
    if(lighting==0)c+=glow.rgb*(1.-c)*.20+vec3(.106,.066,.021)*glow.a*vis;
    else {
       c+=glow.rgb*(lighting==2?.485:.218)/(1.+glow.rgb*.542);
       c+=vec3(.141,.084,.04)*glow.a*vis;
    }
 }
 c*=1.04-.37*dot(a,a);
 if(lighting==0){
    c=(c-.34)*1.063+.337;
    c=mix(c,c*vec3(.936,1.044,1.069)+vec3(.012,.009,.018),1.-smoothstep(.0,.78,c.g));
    vec3 shoulder=max(c-.82,0.);
    c=min(c,.82)+shoulder/(1.+shoulder*2.39);
 }else{
    // The existing materials are display-referred. Retain the midtones
    // and compress only the bright end of the floating-point range.
    c=max(vec3(.0),(c-.31)*(lighting==2?1.048:1.115)+.31);
    c+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,c.g));
    c=mix(vec3(luma(c)),c,1.055);
    vec3 shoulder=max(c-.704,0.);
    c=min(c,.704)+shoulder/(1.+shoulder*3.378);
 }
 if(power>0.){
   c*=1.-kick*(.27+.38*dot(a,a));
   c+=vec3(.58,.68,.76)*crack;
 }
 if(menu==1){
  float w=smoothstep(.065,.61,p.x);
  c=mix(vec3(.017,.062,.083),c,.23+.77*w);
  c=mix(c,vec3(.016,.039,.054),.57*(1.-smoothstep(.0,.23,p.y)));
 }
 if(menu==2)c=mix(c,vec3(.019,.052,.079),.84);
 c+=.0105*(hash(gl_FragCoord.xy)-.5);
 color=vec4(c,1.);
}
)GL";
} // namespace ik
