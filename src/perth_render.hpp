#pragma once
#include "resources.hpp"
#include "airlight.hpp"
#include "paris_horizon.hpp"
#include "perth_detail.hpp"
#include "metro_render.hpp"
#include "perth_surfaces.hpp"
#include "paris_render.hpp"
#include "storefront_render.hpp"
// Included after the renderer's GL helpers. IKP vertices remain packed on the GPU.
namespace ik {
inline const std::string urbanVS = std::string("#version 330 core\n") + vegetation::plantGLSL + R"GL(
layout(location=0) in vec3 position;
layout(location=1) in vec3 n;
layout(location=2) in vec4 tint;
layout(location=3) in vec2 st;
layout(location=4) in float kind;
layout(location=5) in vec4 base;
layout(location=6) in vec4 angleTint;
uniform int instanced;
uniform vec3 translation;
uniform float backgroundReach;
uniform vec3 eye;
uniform float time;

uniform mat4 vp;
out vec3 pos,normal,localPoint;
out vec2 uv;
out vec4 albedo;
flat out int mat;
void main(){
 pos=position; localPoint=position; normal=n; albedo=tint; uv=st; mat=int(kind);
 if((mat==57 || mat==58) && instanced==0) {
   float t=smoothstep(backgroundReach-340.,backgroundReach,length(position-eye));
   pos.y-=(1.-t)*255.*tint.a;
 }
 if(instanced==2) pos+=translation;
 if(instanced==1){
   float angle=angleTint.x;
   float s=sin(angle),c=cos(angle);
   mat2 rot=mat2(c,-s,s,c);
   pos.xz=rot*position.xz;
   normal.xz=rot*n.xz;
   pos=pos*base.w+base.xyz;
   vec3 rest=pos;
   albedo.rgb*=angleTint.yzw;
   if(mat>=32){
     // Keep the tip free to bend and the base anchored to the branch.
     float phase=dot(base.xz,vec2(.159,.042))+dot(position,vec3(.69,.33,.51));
     pos.xz+=st.y*breeze(vec2(1.,.26))*(.064*base.w*sin(phase-time*2.7));
     pos+=clamp(st.y,0.,1.)*downwash(pos);
     pos+=leafFlutter(rest,eye,time,clamp(st.y,0.,1.));
   }else if(mat==6){
     float gust=sin(dot(base.xz,vec2(.07,.1))+time*.87)+.28*sin(pos.y*3.+time*2.7);
     pos.xz+=.011*max(0.,position.y)*gust*breeze(vec2(1.,.26));
     pos+=.42*smoothstep(.15,1.8,position.y)*downwash(pos);
     float tip=.42*smoothstep(.15,1.8,position.y)*smoothstep(.15,.95,length(position.xz));
     pos+=leafFlutter(rest,eye,time,tip);
   }
 }
 gl_Position=vp*vec4(pos,1.);
 gl_ClipDistance[0]=pos.y+.005;
}
)GL";
// Separate cutout pass keeps early depth testing for the much larger opaque city.
constexpr char leafFS[] = R"GL(#version 330 core
uniform sampler2DArray materials;
uniform sampler2DShadow shade;
uniform vec3 eye,solar;
uniform int lighting,sampleLeaves,mirror;
uniform mat4 lightVP;
in vec3 pos,normal;
in vec2 uv;
in vec4 albedo;
flat in int mat;
out vec4 color;
void main(){
    vec2 p=uv*2.-1.;
    vec3 ray=pos-eye;
    float dist=length(ray);
    vec4 leaf;
    float opacity=1.;
    vec3 tint;
    if(mat>=32) {
       vec4 mask=texture(materials,vec3(uv,float(mat-32+16)));
       if(albedo.a>.5) mask*=1.-smoothstep(27.,54.,dist*(mirror!=0?2.:1.));
       float twig=mask.g*(1.+.94*smoothstep(7.,102.,dist));
       float a=clamp(mask.a+(1.-mask.a)*twig,0.,1.);
       if(a<(sampleLeaves!=0?.05:mix(.46,.29,smoothstep(42.,125.,dist))))discard;
       if(sampleLeaves!=0) opacity=a;
       leaf=vec4(albedo.rgb*(mask.r/max(mask.a,.01)*1.49),mask.a);
       tint=mix(vec3(.308,.258,.204),leaf.rgb,clamp(mask.a/max(a,.001),0.,1.));
    }else{
       vec2 sampleUV=uv*.58+albedo.a*vec2(1.7,3.8);
       leaf=texture(materials,vec3(sampleUV,3.),sampleLeaves!=0?.13:-.25);
       float cutoff=.142+.236*dot(p,p)+.255*smoothstep(82.,156.,dist);
       if(mirror==2) cutoff+=.99*smoothstep(57.,84.,dist);
       if(sampleLeaves!=0) {
          float edge=clamp(.73*fwidth(leaf.a-cutoff)+.035*smoothstep(28.,107.,dist),.052,.32);
          opacity=smoothstep(-edge,edge,leaf.a-cutoff)*(1.-smoothstep(135.,161.,dist));
          if(opacity<=.001)discard;
       }else if(leaf.a<cutoff)discard;
       tint=mix(albedo.rgb,leaf.rgb,.48)*(.77+.73*leaf.a);
    }
    vec3 n=normalize(normal);
    vec3 suv=(lightVP*vec4(pos+.24*n,1.)).xyz*.5+.5;
    float shadow=texture(shade,suv-vec3(0.,0.,.00024));
    float light=max(0.,dot(n,solar))+.38*max(0.,-dot(n,solar));
    float back=pow(max(0.,dot(normalize(ray),solar)),4.);
    vec3 direct=(vec3(.78,.54,.32)*light+vec3(.51,.42,.12)*back)*shadow;
    vec3 bounce=vec3(.49,.61,.66)*(.91+.21*n.y);
    float vein=1.-smoothstep(.03,.20,abs(p.x+.065*sin(p.y*4.)));
    tint*=1.+.118*vein*(1.-smoothstep(5.,22.,dist));
    direct+=vec3(.39,.344,.074)*light*back*shadow*(1.-leaf.a);
    color=vec4(mix(tint*(bounce+direct),vec3(.762,.79,.819),1.-exp(-dist*.00043)),opacity);
    if(lighting==2) color.rgb*=vec3(.39,.50,.68);
}
)GL";
inline const std::string riverLight = std::string("#version 330 core\n") + airlightGLSL + R"GL(
uniform sampler2D clouds;
uniform vec3 eye,solar;
uniform int lighting;
uniform vec2 climate;
uniform float skyTime;
uniform int paris;
vec3 overcast(){
    return ikCloudRim(climate.y,lighting==2);
}
vec3 distantAir(vec3 d){
 if(paris==1)return ikParisRim(d,solar,lighting==2,climate);
 return ikRim(d,solar,lighting==2,climate);
}
vec3 atmosphere(vec3 d){
 float y=clamp(d.y,0.,1.);
 vec2 q=vec2(atan(d.x,-d.z)*.15915494+.57,1.-asin(y)*.63661977);
 vec3 air=textureLod(clouds,q,0.).rgb*2.;
 float haze=exp(-6.*y);
 float s=max(0.,dot(d,solar));
 if(lighting==2){
    float west=pow(s,5.);
    vec3 sky=mix(vec3(.097,.172,.347),vec3(.023,.055,.162),smoothstep(.15,.83,y));
    sky+=air*vec3(.156,.18,.28);
    vec3 sunset=mix(vec3(.448,.36,.549),vec3(1.09,.46,.253),west);
    sky=mix(sky,sunset*(.51+.7*air),exp(-5.65*y));
    sky+=vec3(.208,.075,.047)*west*exp(-19.*abs(y-.086));
    return mix(distantAir(d),sky,paris==1?smoothstep(0.,.083,d.y):smoothstep(-.044,.072,d.y));
 }
 if(lighting==1){
    vec3 sky=air*mix(vec3(.47,.661,.924),vec3(1.03,.754,.549),haze);
    sky=mix(sky,vec3(1.01,.71,.478),.47*haze);
    sky+=vec3(.56,.241,.077)*pow(s,22.)+vec3(.782,.477,.139)*pow(s,402.);
    return mix(distantAir(d),sky,paris==1?smoothstep(0.,.146,d.y):smoothstep(-.035,.058,d.y));
 }
 vec3 base=air*mix(vec3(.56,.74,.92),vec3(.98,.77,.71),haze);
 base=mix(base,vec3(.93,.758,.611),haze*.58);
 base+=vec3(.72,.369,.115)*pow(s,28.)+vec3(.88,.585,.27)*pow(s,620.);
 return mix(distantAir(d),base,smoothstep(-.035,.058,d.y));
}
)GL";
constexpr char riverSkyFS[] = R"GL(
in vec2 uv;
uniform mat4 invView;
out vec4 color;
void main(){
 vec4 p=invView*vec4(uv*2.-1.,1.,1.);
 vec3 d=normalize(p.xyz-p.w*eye);
 float disk=smoothstep(.99989,.99996,dot(d,solar));
 vec3 sky=atmosphere(d)+vec3(1.,.79,.61)*disk*(lighting==2?0.:(lighting==1?4.:1.));
 float storm=climate.x+climate.y;
 if(storm>0.){
    vec3 v=normalize(d+vec3(.0019,0.,-.0012)*skyTime);
    vec2 q=vec2(atan(v.x,-v.z)*.15915494+.57,1.-asin(clamp(v.y,0.,1.))*.63661977);
    vec3 cl=textureLod(clouds,q,0.).rgb;
    float layer=dot(cl,vec3(.6,1.19,.21));
    vec3 bank=overcast()*(.56+.61*layer);
    bank+=.08*pow(max(0.,dot(d,solar)),6.);
    sky=mix(sky,mix(overcast(),bank,smoothstep(-.05,.26,d.y)),storm);
 }
 color=vec4(sky,1.);
}
)GL";
constexpr char urbanFS[] = R"GL(
uniform sampler2D land,regional,shelter;
uniform vec2 shelterOrigin;
uniform vec3 aircraft;
uniform vec2 heading;
#ifdef QUAY_SUPER
uniform sampler2D central;
#endif
uniform sampler2DShadow shade;
uniform mat4 lightVP;
uniform int reflection,premium,resident;
in vec3 pos,normal,localPoint;
uniform int instanced;
in vec2 uv;
in vec4 albedo;
flat in int mat;
out vec4 color;
float noise21(vec2 p){
 vec3 a=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
 a+=dot(a,a.yzx+33.33);
 return fract((a.x+a.y)*a.z);
}
void main(){
 vec3 n=normalize(normal+vec3(.00001));
 vec3 delta=pos-eye;
 float dist=length(delta);
 vec3 d=delta/max(.001,dist);
 if(mat==57 || mat==58){
   vec3 base=mat==58?ikBlockColour(albedo.rgb,pos,d,solar,lighting==2,climate,uv):albedo.rgb;
   color=vec4(ikBackdrop(base,pos.xz,d,solar,lighting==2,climate,dist,.5*(pos.y+abs(eye.y))),1.);
   return;
 }
 if(paris==1 && mat==20) n=petitPontReturn(pos,n);
 if(dot(d,n)>0.&&mat!=5)n=-n;
 vec3 c=albedo.rgb;
 int arcTag=int(albedo.a*255.+.5);
 if(paris==1 && pos.z<=-4096. && mat==0 && arcTag>=1 && arcTag<=5 && n.y>.55)
    c=ornanoFinish(c,pos.xz,arcTag,dist);
#ifdef PARIS_IRON
 if(mat>=39 && mat<=41) beaubourgSurvey(mat,arcTag,uv,dist,c,n);
 if(mat==33) parisArc(pos,uv,arcTag,dist,c,n);
 if(mat==38 || (mat==35 && arcTag==2) || (mat==37 && arcTag==1))
    hallesSurvey(mat,arcTag,uv,dist,c,n);
 if(resident==1 && arcTag==9 && abs(n.y)<.52 && dist<210.) parisArc(pos,uv,12,dist,c,n);
#endif
 vec3 localLight=vec3(0.);
 float carShade=1.;
 float gloss=0.;
 float ndl=max(0.,dot(n,solar));
 vec3 suv=(lightVP*vec4(pos+n*.19,1.)).xyz*.5+.5;
 float shadow=texture(shade,vec3(suv.xy,suv.z-.00017));
 if(premium==1 && reflection==0 && dist<350.) {
    vec2 dx=vec2(.00023,.00012),dy=vec2(-dx.y,dx.x);
    vec3 sc=vec3(suv.xy,suv.z-.00017);
    float pcf=texture(shade,sc+vec3(dx,0.))+texture(shade,sc-vec3(dx,0.))+
              texture(shade,sc+vec3(dy,0.))+texture(shade,sc-vec3(dy,0.));
    shadow=mix((pcf+shadow)*.2,shadow,smoothstep(260.,350.,dist));
 }
 float coverage=1.-smoothstep(.46,.5,max(abs(suv.x-.5),abs(suv.y-.5)));
 shadow=mix(1.,shadow,coverage);
#ifdef PARIS_IRON
 if(premium==1 && dist<84.) shadow=streetShadow(shadow,pos,n,dist);
 if(mat==30) {
    color=fountainSpray(uv,pos,d,n,dist,int(255.*albedo.a+.5),shadow);
    return;
 }
#endif
 vec3 bounce=vec3(.59,.683,.82)*(.83+.17*n.y);
 vec3 direct=vec3(.85,.587,.315)*ndl*shadow;
 if(lighting!=0){
    float sky=.5+.5*n.y;
    float fill=.5+.5*dot(n,-solar);
    bounce=mix(vec3(.395,.318,.266),vec3(.503,.655,.882),sky);
    bounce+=vec3(.093,.077,.054)*fill;
    direct=vec3(1.17,.738,.353)*ndl*shadow;
    if(lighting==2){
        bounce*=vec3(.445,.489,.607);
        direct*=vec3(.138,.125,.212);
    }
 }
 if(paris==1 && lighting!=2) {
    direct*=lighting==1?vec3(.752,.827,.93):vec3(.87,.916,.968);
    bounce+=vec3(.023,.021,.014);
 }
 if(mat==5 && paris==1){
    c=pos.x>=6144.?albedo.rgb:texture(regional,(pos.xz-vec2(2048.,0.))/8192.+.5).rgb;
    if(materialPass==1 && dist<380.) {
        vec3 photo=texture(land,pos.xz/1024.).rgb;
        c=mix(photo,c,smoothstep(243.,372.,dist));
    }
    float lawn=smoothstep(.03,.13,c.g-.5*(c.r+c.b));
    float stone=smoothstep(.39,.89,abs(n.y));
    c=mix(vec3(.52,.477,.393),c,stone);
    c=mix(c,c*vec3(.88,1.12,.87),lawn);
    c=clamp(c*1.03+.013,0.,1.);
    c=parisGroundPalette(c,lawn);
    if(materialPass==1 && dist<475.) c=concordeGround(c,pos.xz,dist);
    if(materialPass==1 && dist<720.) c=streetSurface(c,pos.xz,d,dist,shadow,premium,gloss,localLight,carShade,arcTag,uv.x);
    if(materialPass==1 && dist<410.) {
      c=parisPaving(c,pos.xz,dist,gloss);
      c=rivoliStreet(c,pos.xz,dist,gloss);
        c=quaisPaving(c,pos,dist,gloss);
        c=rambuteauPaving(c,pos,dist,gloss);
    }
    float w=0.;
    if(materialPass==1 && (arcTag==210 || petitPontApron(pos)))
        c=petitPontPaving(pos,n,dist,gloss,w);
    else if(arcTag>0 && arcTag<=192)
        w=quaisShoulder(c,pos,n,dist,albedo.a,gloss);
    direct*=1.-.28*w;
    bounce=mix(bounce,vec3(.452,.438,.433),w*(lighting==2?.04:.29));
    float grit=noise21(floor(pos.xz*27.))-.5;
    float grainWidth=max(length(dFdx(pos.xz)),length(dFdy(pos.xz)))*27.;
    c*=1.+grit*.13*(1.-smoothstep(6.,33.,dist))*(1.-smoothstep(.4,1.3,grainWidth))*float(parisDetail);
 }else if(mat==5){
    vec2 localUV=pos.xz/5850.;
    float blend=smoothstep(.45,.495,max(abs(localUV.x),abs(localUV.y)));
    c=mix(texture(land,localUV+.5).rgb,texture(regional,pos.xz/15600.+.5).rgb,blend);
#ifdef QUAY_SUPER
    // Reconstruct from metres to avoid half-precision UV quantisation on the ground.
    vec2 local=pos.xz/2925.;
    float edge=max(abs(local.x),abs(local.y));
    vec3 surface=texture(central,.5+local).rgb;
    float high=1.-smoothstep(.435,.496,edge);
    c=mix(c,surface,high);
    float lawn=smoothstep(.018,.056,c.g-.5*(c.r+c.b));
    float speck=noise21(floor(pos.xz*9.));
    float grain=(speck-.5)*(1.-smoothstep(3.,39.,dist));
    c*=1.+grain*mix(.093,.27,lawn);
    c=mix(c,c*vec3(.94,1.065,.89),lawn);
#endif
    float noise=noise21(floor(pos.xz*4.));
    c*=1.08+(.065*noise-.0325)*(1.-smoothstep(4.,38.,dist));
    if(materialPass==1 && dist<720.) c=streetSurface(c,pos.xz,d,dist,shadow,premium,gloss,localLight,carShade,arcTag,uv.x);
 }
 if(mat==20 && paris==1){
    c=vec3(.575,.539,.478);
    bounce=mix(bounce,vec3(.452,.438,.433),lighting==2?.04:.29);
    direct*=.72;
 }
 if(mat==6){
    bounce*=vec3(.94,1.08,.94);
    if(materialPass==1) {
        vec3 p=localPoint;
        // Blend three projections in branch space. A projection parallel to
        // a steep face loses its weight instead of stretching into long streaks.
        vec3 axis=cross(dFdx(p),dFdy(p));
        vec3 weights=axis*axis;
        weights/=max(dot(weights,vec3(1.)),1.e-19);
        vec4 leaves=vec4(.238,.303,.144,.264);
        float cluster=.264;
        if(dist<150.) {
            float fade=smoothstep(75.,150.,dist);
            vec4 detail=layer(p.zy*.53,3.)*weights.x+layer(p.xz*.53,3.)*weights.y+
                        layer(p.xy*.53,3.)*weights.z;
            leaves=mix(detail,leaves,fade);
            cluster=mix(layer(vec2(p.x+.32*p.z,p.z+.46*p.y)*.142,3.).a,cluster,fade);
        }
        vec3 tissue=mix(c,leaves.rgb,.37);
        c=tissue*(.93+1.08*(leaves.a-.264)+1.2*(cluster-.264));
        if(paris==1 && dist>60. && dist<565.){
            vec2 coords = vec2(p.x+.32*p.z,p.z+.46*p.y);
            float coarse=layer(coords*.176,3.).a;
            float textureMix=smoothstep(60.,147.,dist)*(1.-smoothstep(336.,565.,dist));
            c*=1.+textureMix*(1.71*(coarse-.265)+.65*(layer(coords*.37,3.).a-.265));
        }
        float transmission=pow(max(0.,dot(solar,d)),4.);
        direct+=vec3(.68,.57,.17)*shadow*transmission;
        bounce*=vec3(.93,1.,.86)*(.71+.34*max(0.,n.y)+.41*cluster);
    }else if(premium==1){
        float patch=noise21(floor(pos.xz*1.25)+floor(pos.y*1.6));
        vec3 rim=vec3(.46,.395,.142)*pow(max(0.,dot(d,solar)),5.);
        c*=mix(vec3(.77,.85,.67),vec3(1.23,1.13,.91),patch);
        direct+=rim*shadow;
    }
    direct+=vec3(.39,.305,.125)*max(0.,-dot(n,solar))*shadow;
    if(lighting==2) direct*=.16;
 }
 if(materialPass==1){
    if((mat==4 || mat==10) && dist<495. && !(paris==1 && mat==10 && albedo.a>.5))
        c=mix(roofFinish(c,pos,n,d,shadow,mat==10,dist),c,smoothstep(330.,495.,dist));
    if(mat==0 && dist<150. && (instanced==1 || (instanced==0 && albedo.a==1.))){
        vec2 st=vec2(localPoint.x+localPoint.z*.71,-localPoint.y)*.61;
        vec4 wood=layer(st,7.);
        c=mix(c,wood.rgb,.39)*(.94+1.48*(wood.a-.51));
    }else if((mat==0||mat==8||mat==12) && instanced==0 && resident==0 && dist<150.){
        vec2 plane=abs(n.y)>.68 ? pos.xz : vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y);
        vec3 cement=wallFinish(c,plane,0.,shadow);
        c=mix(cement,c,smoothstep(85.,150.,dist));
    }
 }
 float storm=climate.x+climate.y;
 if(storm>0.){
    bounce=mix(bounce,vec3(.61,.676,.737)*(.91+.14*n.y)*(lighting==2?.48:1.),.78*storm);
    direct*=1.-.88*storm;
 }
 vec3 rgb=c*carShade*(bounce+direct)+localLight;
 if(mat>=45 && mat<=49)
     rgb=streetFront(rgb,uv,mat,int(albedo.a*255.+.5),pos,n,d,dist,lighting,gloss);
 if(paris==1){
   if(resident==0 && (mat==20 || mat==8 || (mat==21 && int(albedo.a*255.+.5)!=250)) && materialPass==1 && dist<220.)
     rgb=parisStone(rgb,pos,n,dist,mat==20);
   if(mat==32) rgb=parisRailing(c,bounce+direct,d,dist)+localLight;
   if(mat==33 && lighting==2) rgb+=c*vec3(.244,.146,.071)*
      (.54+.46*cos(dot(pos.xz,vec2(.59,.43))))*(1.-smoothstep(50.,110.,pos.y));
   if(resident==0 && mat==8 && premium==1 && materialPass==1 && dist<85.)
     rgb=galleryStone(rgb,pos,n,dist);
   if(mat==15||mat==16)rgb=parisWall(rgb,c,pos,n,d,uv,mat,int(albedo.a*255.+.5),dist,shadow,gloss);
#ifdef PARIS_IRON
   if(mat==3) rgb=parisTower(uv,int(albedo.a*255.+.5),c,pos,d,n,bounce+direct,shadow,dist,gloss);
   if((mat>=39 && mat<=44) || (mat==24 && (arcTag==241 || arcTag==242)))
      rgb=beaubourgFinish(mat,arcTag,uv,pos,c,rgb,n,d,shadow,dist,gloss);
   if(mat>=34 && mat<=37) rgb=parisHalles(mat,arcTag,uv,c,rgb,bounce+direct,n,d,shadow);
   if(mat==29) rgb=poolSurface(pos,d,uv,arcTag,dist,shadow,gloss);
   if(mat==31 && arcTag==22) rgb=mandelaGrass(pos,rgb,bounce+direct,dist);
   else if(mat==31 && arcTag==23) rgb=clippedHedge(pos,rgb,n,dist);
   else if(mat==31 && materialPass==1) {
      vec4 turf=layer(pos.xz*.31,2.);
      float patch=layer(pos.xz*.036,1.).a-.69;
      float blades=1.-smoothstep(66.,187.,dist);
      rgb=mix(rgb,turf.rgb*(bounce+direct),.44*blades);
      rgb*=1.+.71*patch+.56*(turf.a-.42)*blades;
   }
   if(mat==26)
      rgb=surveyedWall(uv,floor(albedo.a*255.+.5),pos,d,n,bounce+direct,shadow,dist,gloss);
   if(mat==27 && materialPass==1 && dist<220.) rgb=parisGable(rgb,pos,n,dist);
   if(mat==28) {
      float aa=fwidth(uv.x)*2.1;
      float stripe=1.-smoothstep(.235-aa,.235+aa,abs(fract(uv.x*2.9)-.5));
      rgb=mix(rgb,(direct+bounce)*vec3(.84,.789,.69),stripe*.67*(1.-smoothstep(.2,.52,aa)));
      rgb*=.81+.19*uv.y;
      if(lighting==2)rgb+=vec3(.25,.113,.048)*uv.y;
   }
#endif
   if((mat==10||mat==22) && materialPass==1)
     rgb=parisRoof(rgb,pos,n,d,dist,shadow,mat==10?int(albedo.a*255.+.5):0,uv);
   if(mat==23 && materialPass==1 && dist<145.){
     float grit=layer(pos.xz*.78,0.).a-.31;
     float damp=smoothstep(.27,.43,layer(pos.xz*.084,0.).a);
      float weight=1.-smoothstep(91.,145.,dist);
      rgb*=1.+weight*(grit-.23*damp);
      gloss=.24*damp*weight;
      if(resident!=0)rgb=alexandreDeck(rgb,pos,bounce+direct,dist,gloss);
   }
   if(mat==25) rgb=glassPyramid(pos,n,d,shadow,gloss);
#ifdef PARIS_IRON
   if(resident==0 && lighting==2 && (mat==21 || mat==38 || mat==0)){
      float beam=pow(.5+.5*cos(dot(pos.xz,vec2(.7,.57))),2.);
      vec3 outside=mat==21?rgb+vec3(.421,.228,.088)*(.35+beam)*(.26+.74*abs(n.y-1.)):rgb;
      rgb=coeurNight(pos,n,c,rgb,outside);
   }
#endif
   if(mat==17) {
     rgb+=vec3(.26,.177,.09)*pow(max(0.,dot(reflect(d,n),solar)),23.)*shadow;
     if(lighting==2) rgb+=ironFloodlight(pos,n);
   }
   if(mat==18 || mat==19) {
     rgb+=vec3(.43,.34,.23)*pow(max(0.,dot(reflect(d,n),solar)),35.)*shadow;
     if(mat==19){
       vec3 ray=reflect(d,n);
       float sky=smoothstep(-.06,.37,ray.y);
       float rim=pow(1.-clamp(-dot(d,n),0.,1.),3.);
       rgb=mix(rgb*.69,atmosphere(ray)*vec3(.67,.83,.97),(.16+.28*sky+.34*rim));
       if(lighting==2) rgb+=vec3(.214,.109,.039)*(.33+.67*sky);
       gloss=.26+.36*rim;
     }
   }
#ifdef PARIS_IRON
   if(resident==1 && albedo.a>0. && materialPass==1 && mat<39 && mat!=25 && mat!=29)
     rgb=monumentFinish(rgb,pos,n,d,uv,int(albedo.a*255.+.5),dist,shadow,gloss);
#endif
 }
 if(mat==1 || mat==2 || (mat==3 && paris==0)){
    float bits=floor(255.*albedo.a+.5);
    vec2 module=max(vec2(1.05,2.4),vec2(mod(bits,16.)*.25,floor(bits/16.)/3.));
    vec2 tile=uv/module;
    vec2 cell=abs(fract(tile)-.5);
    vec2 footprint=fwidth(tile)*.56;
    vec2 aa=clamp(footprint,.002,.25);
    vec2 panes=1.-smoothstep(vec2(.42,.34)-aa,vec2(.42,.34)+aa,cell);
    vec2 unresolved=smoothstep(vec2(.15),vec2(.52),footprint);
    panes=mix(panes,vec2(.84,.68),unresolved);
    float cover=mat==3?1.:panes.x*panes.y;
    float detail=1.-.73*smoothstep(.22,1.,max(aa.x,aa.y)*4.);
    vec2 building=floor(normal.xz*4.);
    if(materialPass==1)building+=floor(c.rg*127.+.5)+vec2(bits,0.);
    float random=noise21(floor(tile)+building);
    if(mat!=3) cover=mix(.59,cover,sqrt(detail));
    float offices=noise21(floor(tile*.42)+building);
    vec3 reflected=reflect(d,n);
    float horizon=smoothstep(-.21,.23,reflected.y);
    vec3 sky=mix(vec3(.11,.168,.225),vec3(.51,.705,.84),horizon);
    float spark=pow(max(0.,dot(reflected,solar)),230.)*shadow;
    float glancing=pow(1.-clamp(-dot(d,n),0.,1.),3.);
    vec3 glass=sky*(.52+.35*glancing+.18*shadow)+vec3(1.,.74,.35)*spark*1.35;
    if(mat==3) glass=mix(glass,c,.38);
    else {
      glass*=mix(.68+offices*.39,.69+.38*random,detail);
      if(offices>.906) glass=mix(glass,vec3(1.,.809,.505),.55*(1.-detail));
      if(random>.938) glass=mix(glass,vec3(1.,.729,.391),.76*detail);
    }
    if(premium==1 && (reflection==0 || lighting!=0)){
      vec3 skyRay=reflect(d,normalize(n+vec3(0.,.004*(random-.5),0.)));
      vec3 skyColor=atmosphere(skyRay);
      float curtain=smoothstep(.15,.22,random)*(1.-smoothstep(.24,.48,random));
      vec2 inset=fract(tile+.09*vec2(dot(d,vec3(n.z,0.,-n.x)),d.y));
      float blinds=1.-.33*curtain*smoothstep(.36,.44,inset.x);
      float level=smoothstep(-.075,.13,skyRay.y);
      vec3 reflectedCity=mix(vec3(.132,.195,.27),skyColor*vec3(.78,.89,.98),level);
      float reflectionWeight=clamp(.17+.53*glancing+.24*level,.0,.76);
      glass=mix(glass*blinds,reflectedCity,reflectionWeight);
      if(lighting!=0){
        vec3 horizonTint=lighting==2?vec3(.066,.098,.181):vec3(.112,.19,.272);
        vec3 env=mix(horizonTint,skyColor*vec3(.73,.86,.97),level);
        glass=mix(glass*(lighting==2?.25:.84),env,.36+.40*glancing);
        if(lighting==1)glass+=vec3(1.8,1.08,.46)*spark;
      }
      if(mat!=3){
        float thin=1.-smoothstep(.008,.028,cell.x);
        glass*=1.-.27*thin*(1.-smoothstep(.02,.11,aa.x));
        if(random>.938) glass+=vec3(.19,.084,.013)*detail;
      }
    }
    if(materialPass==1 && mat!=3 && dist<265.){
        float brick=mat==2 && c.r>c.b+.065 ? 1.:0.;
        vec3 cladding=wallFinish(c,uv,brick,shadow)*(bounce+direct);
        cladding*=.68+.32*smoothstep(0.,1.16,uv.y);
        vec3 finish=windowFinish(cladding,glass,tile,aa,n,d,shadow,random,offices,glancing,mat==1);
        rgb=mix(finish,mix(rgb,glass,cover*.96),smoothstep(146.,265.,dist));
    }else rgb=mix(rgb,glass,cover*.96);
    if(lighting!=0){
       // Rooms cluster by floor and by office, with a different probability
       // for the blue hour. The same cells light up in the river mirror.
       vec2 size=mat==1?vec2(.446,.412):vec2(.371,.302);
       vec2 trim=smoothstep(-aa,aa,size-cell);
       trim=mix(trim,2.*size,unresolved);
       float pane=mat==3?1.:trim.x*trim.y;
       float floorLight=noise21(building+vec2(93.,floor(tile.y)));
       float lit=step(lighting==2?.696:.923,.57*random+.31*offices+.12*floorLight);
       if(mat==3)lit=0.;
       if(lighting==2) {
           rgb*=mix(vec3(1.),vec3(.50,.595,.75),pane);
           if(mat==3) rgb=mix(rgb,glass,.72);
       }
       vec3 lamp=mix(vec3(1.63,.842,.347),vec3(.785,.981,1.23),smoothstep(.55,.96,floorLight));
       vec2 q=fract(tile)-.5;
       float curtain=.58+.42*smoothstep(-.25,.25,q.y);
       // Keep panes and blinds legible from the street, then integrate rows
       // of offices before individual windows become smaller than a pixel.
       float close=1.-smoothstep(.014,.081,max(aa.x,aa.y));
       float shade=step(.49,offices)*smoothstep(.07,.1,q.y+.24*(offices-.5));
       float bar=band(q.x,.011,aa.x);
       float folds=cos(q.y*114.)*(1.-smoothstep(.006,.032,footprint.y));
       curtain*=1.-close*(.63*bar+.34*shade*(.69+.31*folds));
       float fade=1.-smoothstep(.155,.46,max(footprint.x,footprint.y));
       float group=step(.754,offices*.71+.29*floorLight);
       float block=1.-smoothstep(.28,.92,max(footprint.x*.42,footprint.y));
       float lights=mix(lighting==2?mix(.112,.034+.54*group,block):.008,lit*curtain,fade);
       if(mat!=3)rgb+=lamp*pane*lights*(lighting==2?.97:.68);
       gloss=pane*(1.-lit)*(.32+.415*glancing)*(1.-smoothstep(74.,160.,dist))*fade;
    }
 }
 if((mat==0||mat==9) && dist<125.){
    vec2 plane=abs(n.y)>.65?pos.xz:(abs(n.x)>.71?pos.zy:pos.xy);
    vec2 coord=plane*vec2(.31,.59);
    vec2 grid=abs(fract(coord)-.5);
    vec2 line=smoothstep(.494-fwidth(coord),vec2(.5),grid);
    float joint=max(line.x,line.y);
    float grit=noise21(floor(plane*28.));
    float material=mix(.98,1.04,noise21(floor(coord)))-.15*joint;
    material+=.06*(grit-.5)*(1.-smoothstep(3.,16.,dist));
    rgb*=mix(material,1.,smoothstep(8.,65.,dist));
    rgb*=mix(vec3(.57,.71,.75),vec3(1.),smoothstep(.0,.83,pos.y));
 }
 // Small ground features give the pilot a scale reference in the flare.
 if(materialPass==0 && (mat==4 || mat==5) && dist<45. && n.y>.72){
    vec2 grid=pos.xz;
    float fade=1.-smoothstep(8.,45.,dist);
    float footprint=max(length(dFdx(grid)),length(dFdy(grid)));
    float grit=noise21(floor(grid*123.))-.5;
    float coarse=noise21(floor(mat2(.8,-.6,.6,.8)*grid*55.))-.5;
    float detail=grit*(1.-smoothstep(.002,.012,footprint))+
                 .33*coarse*(1.-smoothstep(.006,.026,footprint));
    if(mat==4){
      vec2 panel=grid/vec2(1.35,2.7);
      vec2 seam=abs(fract(panel+.5)-.5);
      float joint=1.-smoothstep(.002,.006+footprint,min(seam.x,seam.y));
      float tint=noise21(floor(panel))-.5;
      rgb*=1.+fade*(.17*detail+.07*tint-.32*joint/(1.+80.*footprint));
    }else{
      float lawn=smoothstep(.018,.056,c.g-.5*(c.r+c.b));
      rgb*=1.+fade*(.11+.13*lawn)*detail;
    }
 }
 // Contact shadow under the chassis and the four feet, plus a short cast shadow.
 float dz=aircraft.y-pos.y;
 if(dz>=0. && dz<2.8 && n.y>.65 && reflection==0){
    vec2 offset=pos.xz-aircraft.xz;
    if(dot(offset,offset)<100.){
      vec2 local=vec2(dot(offset,vec2(-heading.y,heading.x)),dot(offset,heading));
      vec2 toes=abs(local)-.084;
      float air=max(0.,dz-.079);
      float footmark=exp(-dot(toes,toes)/(.00045+.10*air*air)-air*17.);
      float under=exp(-dot(offset,offset)/(.014+.07*air*air)-4.5*air);
      vec2 projected=offset+solar.xz*dz/solar.y;
      float penumbra=exp(-dot(projected,projected)/(.008+.015*dz*dz)-1.4*dz);
      rgb*=1.-min(.77,.44*under+.48*footmark+.45*penumbra*shadow);
    }
 }
 if(mat==7||mat==14) rgb=c*(paris==1 && lighting==0?1.09:1.75);
 if(mat==9) rgb+=.45*vec3(1.,.84,.61)*pow(max(0.,dot(reflect(d,n),solar)),34.)*shadow;
 if(lighting!=0){
    if(mat==7 || mat==14){
        rgb=pow(c,vec3(1.68))*(lighting==2?3.9:2.55);
    }else if((paris==1 || pos.y<18.) && dist<700.){
        float spill=lampField(pos)*(paris==1?(mat==6?.29:1.41):1.);
        rgb+=vec3(1.,.516,.179)*spill*(lighting==2?.96:.32)*(.88+.12*n.y)*(1.-smoothstep(500.,700.,dist));
    }
    if(mat==9){
        float rim=pow(1.-clamp(-dot(d,n),0.,1.),3.);
        rgb+=vec3(.093,.157,.21)*rim;
        gloss=.13+.22*rim;
    }
 }
 if(paris==1 && mat==7 && arcTag==234)
    rgb=parisLantern(uv,c,n,d,bounce+direct,lighting,climate);
 if(storm>0.) {
    float exposure=smoothstep(.35,.91,n.y);
    if(paris==1 && mat==20 && quayCourses(pos))
       exposure=min(exposure,.105);
    else if(paris==1 && mat==5 && arcTag>0 && arcTag<=192)
       exposure=quaisExposure(albedo.a,exposure);
    bool asphalt=mat==5||mat==20;
    if(mat==6) exposure=.22+.47*max(0.,n.y);
    if(exposure>0.){
       vec2 overhead=(pos.xz-shelterOrigin)/vec2(80.,-80.)+.5;
       float edge=max(abs(overhead.x-.5),abs(overhead.y-.5));
       if(edge<.5){
           float roof=512.-544.*textureLod(shelter,overhead,0.).x;
           float cover=smoothstep(.31,1.,roof-pos.y);
           exposure*=1.-cover*(1.-smoothstep(.415,.5,edge));
       }
       float weatherNoise=textureLod(clouds,fract(pos.xz*.029),1.6).g*1.5;
       float pools=smoothstep(.26,.61,weatherNoise+sin(pos.x*.47+pos.z*.21)*.085);
       float wet=exposure*climate.x;
       rgb*=1.-wet*(asphalt?.31:.12);
       if(asphalt){
          float fres=pow(1.-abs(dot(n,d)),3.);
          rgb=mix(rgb,overcast(),wet*(.031+.24*fres)*(.5+pools));
          gloss=max(gloss,wet*(.12+.58*pools));
       }
       float snow=climate.y*exposure;
       vec3 frost=vec3(.8,.87,.94)*(.83+.175*shadow+.065*weatherNoise);
       if(lighting==2) frost*=vec3(.48,.55,.69);
       if(asphalt) snow*=.26+.54*pools;
       if(mat==6) snow*=.61;
       rgb=mix(rgb,frost,clamp(snow,0.,.97));
       gloss*=1.-snow;
    }
 }
 if(paris==1 && ((mat==20 && arcTag==226) || (mat==43 && (arcTag==227 || arcTag==228))))
    rgb=etoileBore(arcTag,uv,albedo.rgb,rgb);
 float optical=dist;
#ifdef QUAY_SUPER
 float sun=max(0.,dot(d,solar));
 // Integrate light reaching a ray through the static city shadow map.
 // A fixed sampling pattern avoids temporal noise when hovering.
 if(reflection==0 && dist>12.){
    float reach=min(dist,570.);
    vec3 start=(lightVP*vec4(eye,1.)).xyz*.5+.5;
    vec3 stepUV=(lightVP*vec4(d*reach,0.)).xyz*(.5/16.);
    vec3 at=start+stepUV*.5;
    float visibility=0.;
    for(int i=0;i<16;++i){
        visibility+=mix(1.,texture(shade,vec3(at.xy,at.z-.00013)),coverage);
        at+=stepUV;
    }
    float light=visibility*(1./16.);
    float forward=pow(sun,8.);
    float airborne=smoothstep(12.,330.,reach);
    float beam=light*forward*airborne;
    optical*=mix(.71,1.,light);
    if(lighting!=2) rgb+=vec3(.111,.065,.028)*beam;
 }
#endif
 float extinction=ikCityFade(dist,eye.y,paris);
 if(paris==1) extinction=max(extinction,ikParisMist(pos.xz,dist,climate));
 rgb=ikAir(rgb,d,solar,lighting==2,climate,paris,optical,
           .5*(pos.y+abs(eye.y)),extinction);
 // Alpha above one marks reflective pixels in the floating-point scene.
 color=vec4(rgb,1.+(reflection==0 ? gloss : 0.));
#ifdef PARIS_IRON
 if(mat==24) color.a=arcTag==240?hallesGlass(n,d,dist):
    (arcTag==241 || arcTag==242)?beaubourgGlass(arcTag,n,d,dist):
    arcTag==243?netCoverage(uv,dist):ironCoverage(uv,dist);
#endif
}
)GL";
inline std::string urbanFragment(bool paris, bool supersampled) {
    std::string source(riverLight);
    if (supersampled)
        source += "\n#define QUAY_SUPER\n";
    if (paris)
        source += "#define PARIS_IRON\n";
    return source + quayLightFs + surfaceFS + parisFS + urbanFS;
}

struct PerthRenderer {
    bool paris = false;
    storefront::Groups shops;
    std::vector<panorama::Tile> skylineTiles;
    Shader urban, horizon, supersampled, shadow, leaves;
    F shadowFocus{1e8f};
    GLuint shadowFbo = 0, pendingDepth = 0;
    F pendingFocus{1e8f};
    M pendingLight{1};
    std::vector<unsigned> shadowBlocks;
    size_t nextCell = 0, nextBlock = 0;
    bool building = false;
    static constexpr int shadowSize = 3072;
    // Keep the light basis independent of world coordinates. Recomputing a
    // look-at from two moving points leaks rounding error into the rotation,
    // even when the translation is snapped to the shadow texel grid.
    static M shadowMatrix(F focus, F sun, float distance, float width, float height, float farZ, int size) {
        M light = glm::ortho(-width, width, -height, height, 1.f, farZ) *
                  glm::lookAt(sun * distance, F(0.f), U);
        light = glm::translate(light, -focus);
        for (int axis = 0; axis < 2; ++axis)
            light[3][axis] = std::round(light[3][axis] * (size / 2)) / (size / 2);
        return light;
    }
    MetroRenderer metro;
    F2 shelterOrigin{};
    CitySurfaces surfaces;
    GLuint central = 0, regional = 0, lamps = 0;
    QuayAA aa;
    Grove grove;
    Lawn lawn;
    GLuint vao = 0, vbo = 0, ebo = 0, atlas = 0, sky = 0, depth = 0;
    Buffer pier;
    M lightVP{1};
    std::vector<const void *> first;
    std::vector<GLsizei> count;
    Target lampTarget;
    Shader lampProgram;
    GLuint lampVao = 0, lampVbo = 0;
    F2 lampOrigin{184, -116};
    void parisLamps() {
        const auto &points = perthMap(true).metro.lampPositions;
        if (!lampVao) {
            lampProgram.make(lampVs, lampFs);
            lampTarget.resize(1024, 1024, GL_RG16F, GL_DEPTH_COMPONENT32F);
            lamps = lampTarget.tex;
            glGenVertexArrays(1, &lampVao);
            glBindVertexArray(lampVao);
            glGenBuffers(1, &lampVbo);
            glBindBuffer(GL_ARRAY_BUFFER, lampVbo);
            glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(F), points.data(), GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(F), nullptr);
            glVertexAttribDivisor(0, 1);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, lampTarget.fbo);
        glViewport(0, 0, lampTarget.w, lampTarget.h);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_GREATER);
        constexpr GLfloat zero[4]{};
        glClearBufferfv(GL_COLOR, 0, zero);
        glClearBufferfv(GL_DEPTH, 0, zero);
        lampProgram.use();
        lampProgram.set("origin", lampOrigin);
        glBindVertexArray(lampVao);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(points.size()));
        glDepthFunc(GL_LESS);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        bindTexture(lamps, 5);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    }
    // Perth's fixed field is generated only once. Paris retains the previous
    // origin and the same hysteresis when hovering at a grid boundary.
    bool illuminate(F eye) {
        F2 position(eye.x, eye.z);
        if (lamps && (!paris || glm::all(glm::lessThan(glm::abs(position - lampOrigin), F2(73.f)))))
            return false;
        if (paris) {
            lampOrigin = glm::round(position / 96.f) * 96.f;
            parisLamps();
            return true;
        }
        constexpr int size = 1024, radius = 24;
        std::vector<F2> field(size * size, F2(0));
        auto deposit = [&](F point) {
            F2 p = (F2(point.x, point.z) - lampOrigin) * 2.f + F2(size * .5f - .5f);
            if (p.x < -radius || p.y < -radius || p.x > size + radius || p.y > size + radius)
                return;
            for (int j = max(0, int(p.y) - radius); j <= min(size - 1, int(p.y) + radius); ++j)
                for (int i = max(0, int(p.x) - radius); i <= min(size - 1, int(p.x) + radius); ++i) {
                    F2 q = F2(i, j) - p;
                    float d2 = .25f * glm::dot(q, q);
                    float power = (1.f - d2 / 144.f) / (1.f + .29f * d2);
                    auto &v = field[j * size + i];
                    if (power > v.x)
                        v = F2(power, power * point.y);
                }
        };
        {
            const auto &v = perthMap(false).vertices;
            for (size_t i = 0; i + 2 < v.size(); i += 3) {
                if (v[i].id != 7 || v[i].rgb[0] != 255 || v[i].rgb[1] != 176 || v[i].rgb[2] != 92)
                    continue;
                for (int j = 0; j < 3; ++j) {
                    F a = v[i + j].p, b = v[i + (j + 1) % 3].p;
                    int n = clamp(int(ceilf(glm::distance(a, b) * 2.f)), 1, 96);
                    for (int k = 0; k < n; ++k)
                        deposit(glm::mix(a, b, float(k) / n));
                }
            }
        }
        if (!lamps)
            glGenTextures(1, &lamps);
        bindTexture(lamps, 5);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, size, size, 0, GL_RG, GL_FLOAT, field.data());
        sampling();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        return true;
    }
    static GLuint upload(int w, int h, const unsigned char *pixels, bool wrap = false) {
        GLuint id;
        glGenTextures(1, &id);
        bindTexture(id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        sampling();
        if (wrap)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        return id;
    }
    void loadCentral() {
        if (supersampled.id)
            return;
        supersampled.make(urbanVS, urbanFragment(paris, true));
        if (paris)
            return;
        std::unique_ptr<gzFile_s, decltype(&gzclose)> f(gzopen(resource("assets/perth/central.ikt").c_str(), "rb"), gzclose);
        char magic[4];
        std::vector<unsigned char> data(3072 * 3072 * 3);
        if (!f || gzread(f.get(), magic, 4) != 4 || memcmp(magic, "IKT1", 4) ||
            gzread(f.get(), data.data(), data.size()) != int(data.size()) || gzgetc(f.get()) != -1 ||
            !gzeof(f.get()))
            throw std::runtime_error("Perth • atlas de sol haute définition invalide");
        central = upload(3072, 3072, data.data());
        if (cityAnisotropy()) {
            GLfloat limit = 1.f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &limit);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(limit, 8.f));
        }
    }
    void prepare() {
        if (vao)
            return;
        const auto &map = perthMap(paris);
        urban.make(urbanVS, urbanFragment(paris, false));
        metro.paris = paris;
        if (!paris)
            lawn.init();
        horizon.make(screenVs, std::string(riverLight) + riverSkyFS);
        pier.init(course(true));
        regional = upload(4096, 4096, map.metro.atlas.data());
        atlas = paris ? regional : upload(3072, 3072, map.atlas.data());
        sky = upload(2048, 512, map.sky.data(), true);
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        // Merge identical vertices in a small working set, preserving seams and IKP offsets.
        {
            std::vector<unsigned> recent(32768, ~0u), indices;
            std::vector<QuayVertex> unique;
            indices.reserve(map.vertices.size() + storefront::capacity(paris));
            unique.reserve(map.vertices.size() * 3 / 4 + storefront::capacity(paris));
            for (const auto &v : map.vertices) {
                unsigned bits[3];
                std::memcpy(bits, &v.p, sizeof(bits));
                unsigned hash = bits[0] * 2654435761u ^ bits[1] * 2246822519u ^ bits[2] * 3266489917u;
                auto &slot = recent[hash >> 17];
                if (slot == ~0u || std::memcmp(&v, &unique[slot], sizeof(v))) {
                    slot = unique.size();
                    unique.push_back(v);
                }
                indices.push_back(slot);
            }
            unsigned start = unsigned(unique.size()), firstShop = unsigned(indices.size());
            storefront::paint(unique, shops, paris);
            for (auto &g : shops)
                g.first = firstShop + (g.first - start);
            for (unsigned i = start; i < unique.size(); ++i)
                indices.push_back(i);
            if (paris) {
                auto background = panorama::load();
                skylineTiles = std::move(background.tiles);
                for (auto &tile : skylineTiles)
                    tile.first += unsigned(indices.size());
                for (auto i : background.indices)
                    indices.push_back(unsigned(unique.size()) + i);
                unique.insert(unique.end(), background.vertices.begin(), background.vertices.end());
            }
            glBufferData(GL_ARRAY_BUFFER, unique.size() * sizeof(QuayVertex), unique.data(), GL_STATIC_DRAW);
            glGenBuffers(1, &ebo);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(),
                         GL_STATIC_DRAW);
            std::cout << (paris ? "Paris" : "Perth") << " • " << unique.size() << " sommets GPU pour "
                      << indices.size() << " indices\n";
        }
        auto attrib = [](GLuint slot, int size, GLenum type, bool norm, size_t start) {
            glEnableVertexAttribArray(slot);
            glVertexAttribPointer(slot, size, type, norm, sizeof(QuayVertex),
                                  reinterpret_cast<void *>(start));
        };
        attrib(0, 3, GL_FLOAT, false, 0);
        attrib(1, 3, GL_BYTE, true, 12);
        attrib(2, 4, GL_UNSIGNED_BYTE, true, 16);
        attrib(3, 2, GL_HALF_FLOAT, false, 20);
        attrib(4, 1, GL_UNSIGNED_BYTE, false, 15);
        first.reserve(map.cells.size());
        count.reserve(map.cells.size());
        // Cache a local shadow map, shared by the camera and its reflection.
        glGenFramebuffers(1, &shadowFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        for (auto *tex : {&depth, &pendingDepth}) {
            glGenTextures(1, tex);
            bindTexture(*tex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowSize, shadowSize, 0,
                         GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
            sampling();
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        }
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pendingDepth, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Perth • ombres indisponibles");
        shadow.make(urbanVS, paris ? "#version 330 core\nflat in int mat; in vec2 uv; void main(){ "
                                     "if(mat==30 || (mat==24 && uv.y<.94))discard; }"
                                   : "#version 330 core\nvoid main(){}");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    GLuint elevations = 0, monuments = 0, closeDepth = 0, closeFbo = 0;
    int elevationSide = 0;
    static constexpr int nearSize = 2048;
    F closeFocus{1e8f}, shadowSun{0.f};
    M closeVP{1};
    void bindMonuments(const Shader &program) {
        program.set("monumentMaps", 6);
        glActiveTexture(GL_TEXTURE6);
        if (monuments) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, monuments);
            return;
        }
        MonumentAtlas data;
        glGenTextures(1, &monuments);
        glBindTexture(GL_TEXTURE_2D_ARRAY, monuments);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, data.side, data.side, data.layers, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, data.rgba.data());
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }
    void bindElevations(const Shader &program, int quality) {
        // Keep the 24-byte city vertex. Its fourth tint byte indexes a wall
        // in this array, so all facades in a sector still share a draw call.
        int side = FacadeArchive::side >> (2 - quality);
        program.set("elevations", 7);
        glActiveTexture(GL_TEXTURE7);
        if (!elevations)
            glGenTextures(1, &elevations);
        glBindTexture(GL_TEXTURE_2D_ARRAY, elevations);
        if (elevationSide == side)
            return;
        ParisElevations archive;
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGB8, side, side, archive.count, 0, GL_RGB, GL_UNSIGNED_BYTE,
                     nullptr);
        for (unsigned i = 0; i < archive.count; i++) {
            const auto *pixels = archive.read(side);
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, side, side, 1, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        }
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        if (cityAnisotropy()) {
            GLfloat limit = 1;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &limit);
            glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(limit, 8.f));
        }
        elevationSide = side;
    }
    // A second light-space cascade resolves balconies, porticoes and trees.
    // Quantise the origin in texels to keep the stonework still in a hover.
    // Do not disturb the far cascade that is being refreshed incrementally.
    void closeShadows(F eye, F sun, bool invalidate) {
        if (!invalidate && glm::distance(eye, closeFocus) < 24.f)
            return;
        if (!closeFbo) {
            glGenFramebuffers(1, &closeFbo);
            glGenTextures(1, &closeDepth);
            bindTexture(closeDepth);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, nearSize, nearSize, 0, GL_DEPTH_COMPONENT,
                         GL_UNSIGNED_INT, nullptr);
            sampling();
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
            glBindFramebuffer(GL_FRAMEBUFFER, closeFbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, closeDepth, 0);
            glDrawBuffer(GL_NONE);
            glReadBuffer(GL_NONE);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Paris • ombres rapprochées indisponibles");
        }
        closeFocus = eye;
        closeVP = shadowMatrix(eye, sun, 800.f, 96.f, 96.f, 1600.f, nearSize);
        glBindFramebuffer(GL_FRAMEBUFFER, closeFbo);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.05f, 2.f);
        glViewport(0, 0, nearSize, nearSize);
        glClear(GL_DEPTH_BUFFER_BIT);
        drawLocalDepth(closeVP);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    void drawLocalDepth(const M &matrix) {
        shadow.use();
        shadow.set("vp", matrix);
        const auto &map = perthMap(true);
        M rows = glm::transpose(matrix);
        auto visible = [&](const Bounds &b) {
            F mid = .5f * (b.hi + b.lo), radius = .5f * (b.hi - b.lo);
            F p = F(matrix * glm::vec4(mid, 1));
            for (int j = 0; j < 3; j++)
                if (std::abs(p[j]) > 1.f + glm::dot(glm::abs(F(rows[j])), radius))
                    return false;
            return true;
        };
        glBindVertexArray(vao);
        for (const auto &cell : map.cells)
            if (visible(cell))
                glDrawElements(GL_TRIANGLES, cell.levels.back(), GL_UNSIGNED_INT,
                               reinterpret_cast<const void *>(sizeof(unsigned) * cell.first));
        for (unsigned i : metro.active) {
            const auto &batch = metro.buffers[i];
            if (!batch.vao || !visible(map.metro.blocks[i]))
                continue;
            glBindVertexArray(batch.vao);
            glDrawArrays(GL_TRIANGLES, 0, batch.size);
        }
    }
    void updateShadows(F eye, F sun, int quality) {
        F center = F(eye.x, 85.f, eye.z);
        // A full 3 km scene in one shadow pass stalls slow GPUs. Keep the
        // previous depth map until the next is complete, including reflections.
        bool relight = glm::distance(sun, shadowSun) > .001f;
        shadowSun = sun;
        if (paris && quality == 2)
            closeShadows(eye, sun, relight);
        else if (paris)
            closeFocus = F(1e8f);
        bool jump = relight || glm::length(center - shadowFocus) > 700.f;
        if (!building && !jump && glm::length(center - shadowFocus) < 380.f)
            return;
        const auto &map = perthMap(paris);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glViewport(0, 0, shadowSize, shadowSize);
        if (!building || jump) {
            building = true;
            pendingFocus = center;
            pendingLight = shadowMatrix(center, sun, 2100.f, 1140.f, 480.f, 4200.f, shadowSize);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pendingDepth, 0);
            glClear(GL_DEPTH_BUFFER_BIT);
            shadowBlocks = metro.active;
            nextBlock = 0;
            nextCell = !paris && horiz(V(center) - quay) > 4150. ? map.cells.size() : 0;
        }
        shadow.use();
        shadow.set("vp", pendingLight);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.2f, 2.f);
        glBindVertexArray(vao);
        first.clear();
        count.clear();
        int remaining = jump ? 100000000 : 100000;
        unsigned next = ~0u;
        while (nextCell < map.cells.size() && remaining > 0) {
            const auto &cell = map.cells[nextCell++];
            auto d = pendingFocus - glm::clamp(pendingFocus, cell.lo, cell.hi);
            if (glm::dot(d, d) > sq(1470.))
                continue;
            unsigned n = cell.levels.back();
            if (next == cell.first)
                count.back() += n;
            else {
                first.push_back(reinterpret_cast<const void *>(sizeof(unsigned) * cell.first));
                count.push_back(n);
            }
            next = cell.first + n;
            remaining -= int(n);
        }
        if (!first.empty())
            glMultiDrawElements(GL_TRIANGLES, count.data(), GL_UNSIGNED_INT, first.data(), first.size());
        while (nextBlock < shadowBlocks.size() && remaining > 0) {
            unsigned i = shadowBlocks[nextBlock++];
            if (map.metro.blocks[i].distance2(pendingFocus) > sq(1250.))
                continue;
            const auto &block = metro.buffers[i];
            if (!block.vao || block.standby)
                continue;
            glBindVertexArray(block.vao);
            glDrawArrays(GL_TRIANGLES, 0, block.size);
            remaining -= block.size;
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
        if (nextCell == map.cells.size() && nextBlock == shadowBlocks.size()) {
            std::swap(depth, pendingDepth);
            shadowFocus = pendingFocus;
            lightVP = pendingLight;
            building = false;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    int drawTransparent(bool mirror, int quality, float scale) {
        if (!paris || metro.transparent.empty())
            return 0;
        // Submit after the opaque scene and sky. The city program still owns
        // this pass's camera, texture units and shadow transforms.
        auto &program = quality == 2 && scale > 1.001f ? supersampled : urban;
        program.use();
        if (mirror)
            glEnable(GL_CLIP_DISTANCE0);
        glEnable(GL_BLEND);
        // Keep the receiver's gloss in alpha for screen-space reflections.
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
        glDepthMask(GL_FALSE);
        int submitted = 0;
        for (auto index : metro.transparent) {
            const auto &batch = metro.buffers[index];
            glBindVertexArray(batch.vao);
            glDrawArrays(GL_TRIANGLES, 0, batch.size);
            submitted += batch.size;
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        if (mirror)
            glDisable(GL_CLIP_DISTANCE0);
        return submitted / 3;
    }
    int draw(M vp, F eye, F sun, bool pass, int quality, float scale, float t, F aircraft, const vegetation::Flow &plants,
             V heading, double elapsed, int light, bool multisampled, F2 climate = F2(0)) {
        const auto &map = perthMap(paris);
        if (quality == 2)
            grove.init(map);
        bool fine = quality == 2 && scale > 1.001f;
        if (fine)
            loadCentral();
        Shader &city = fine ? supersampled : urban;
        const M rows = glm::transpose(vp);
        glm::vec4 planes[6];
        for (int i = 0; i < 6; i++)
            planes[i] = rows[3] + (i % 2 ? -1.f : 1.f) * rows[i / 2];
        first.clear();
        count.clear();
        int submitted = 0;
        unsigned next = ~0u;
        float detail = std::clamp(scale / .85f, .62f, 1.f);
        if (fine)
            detail *= pass ? 1.46f : 1.22f;
        float range = (quality == 0 ? .72f : quality == 1 ? 1.f : 1.4f) * (pass ? .45f : 1.f) * detail;
        // Limit small objects in the distant suburbs, retain tall silhouettes and land.
        float altitude = std::min(1.f, std::abs(eye.y) / 115.f);
        float reach =
            std::min(2500.f, (pass ? 575.f : 920.f) * range + 960.f * altitude + (pass ? 380.f : 170.f));
        float tall = pass ? 1650.f : 2300.f;
        float roads = pass ? 430.f : 680.f;
        float small = pass ? 290.f : 520.f;
        float limit = 2550.f;
        if (quality == 0) {
            // At a third of the internal resolution the reflection needs only the
            // waterfront, the nearby bridge and the silhouettes of the towers.
            limit = pass ? 940.f : 1520.f;
            reach = pass ? 220.f : std::min(reach, 860.f);
            tall = pass ? 940.f : 1460.f;
            roads = pass ? 180.f : 520.f;
        }
        for (auto &s : map.cells) {
            if (!paris && quality == 2 && s.first >= grove.first && s.first < grove.limit)
                continue;
            F q = eye - glm::clamp(eye, s.lo, s.hi);
            float dd = glm::dot(q, q);
            if (paris && dd > sq(parisSectorReach(s.hi.y, pass)))
                continue;
            if (!paris && dd > sq(s.surface ? std::min(5500.f, 3150.f + std::abs(eye.y) * 2) : limit))
                continue;
            bool surface = s.surface;
            if (!paris && quality == 0 && pass && dd > 220.f * 220.f && (surface || s.hi.y < 74.f))
                continue;
            if (!paris && !surface && (dd > tall * tall || (dd > reach * reach && s.hi.y < 52.f)))
                continue;
            if (!paris && !surface && dd > roads * roads && s.hi.y < 15.f && altitude < .45f)
                continue;
            if (s.levels[0] == 0 && dd > small * small * range * range)
                continue;
            unsigned level = dd < sq(42 * range)    ? 3
                             : dd < sq(142 * range) ? 2
                             : dd < sq(575 * range) ? 1
                                                    : 0;
            if (paris)
                level = dd < sq((pass ? 320.f : 640.f) * range) ? 1 : 0;
            unsigned offset = paris && !level ? s.proxy : s.first;
            int vertices = s.levels[level];
            if (!vertices)
                continue;
            bool visible = true;
            for (auto p : planes) {
                F corner = glm::mix(s.lo, s.hi, glm::greaterThan(F(p), F(0)));
                if (glm::dot(F(p), corner) + p.w < 0) {
                    visible = false;
                    break;
                }
            }
            if (!visible)
                continue;
            if (next == offset)
                count.back() += vertices;
            else {
                first.push_back(reinterpret_cast<const void *>(sizeof(unsigned) * offset));
                count.push_back(vertices);
            }
            next = offset + vertices;
            submitted += vertices;
        }
        for (const auto &g : shops) {
            const auto vertices = g.count(eye, pass);
            if (!vertices)
                continue;
            bool visible = true;
            for (auto p : planes) {
                F corner = glm::mix(g.lo, g.hi, glm::greaterThan(F(p), F(0)));
                if (glm::dot(F(p), corner) + p.w < 0.f) {
                    visible = false;
                    break;
                }
            }
            if (visible) {
                first.push_back(reinterpret_cast<const void *>(sizeof(unsigned) * g.first));
                count.push_back(vertices);
                submitted += vertices;
            }
        }
        const float reachBackground = metro.reach(1, std::abs(eye.y)) * (pass ? .62f : 1.f);
        for (const auto &tile : skylineTiles) {
            if (!tile.inRange(eye, reachBackground - 340.f))
                continue;
            bool visible = true;
            for (auto p : planes) {
                F corner = glm::mix(tile.lo, tile.hi, glm::greaterThan(F(p), F(0.f)));
                if (glm::dot(F(p), corner) + p.w < 0.f) {
                    visible = false;
                    break;
                }
            }
            if (visible) {
                first.push_back(reinterpret_cast<const void *>(sizeof(unsigned) * tile.first));
                count.push_back(tile.count);
                submitted += tile.count;
            }
        }
        bool finish = quality != 0 && (!pass || light) && surfaces.enabled;
        city.use();
        city.set("backgroundReach", reachBackground);
        surfaces.bind(city, finish);
        city.set("paris", int(paris));
        city.set("parisDetail", int(quality != 0 && surfaces.enabled));
        if (finish)
            surfaces.traffic(city, eye, elapsed, paris);
        city.set("vp", vp);
        city.set("eye", eye);
        city.set("solar", sun);
        city.set("reflection", int(pass));
        city.set("premium", int(quality == 2));
        city.set("lighting", light);
        city.set("climate", climate);
        city.set("shelter", 0);
        city.set("shelterOrigin", shelterOrigin);
        city.set("quayLights", 5);
        city.set("lampOrigin", lampOrigin);
        city.set("clouds", 11);
        city.set("time", t);
        city.set("aircraft", aircraft);
        plants.apply(city);
        city.set("heading", F2(heading.x, heading.z));
        city.set("instanced", 0);
        city.set("lightVP", lightVP);
        if (paris) {
            bindElevations(city, quality);
            bindMonuments(city);
            city.set("resident", 1);
            city.set("closeVP", closeVP);
            city.set("closeShade", 4);
            bindTexture(quality == 2 ? closeDepth : depth, 4);
        }
        if (fine && !paris) {
            bindTexture(central, 12);
            city.set("central", 12);
        }
        bindTexture(regional, 13);
        city.set("regional", 13);
        bindTexture(paris && finish ? surfaces.aerial : atlas, 9);
        city.set("land", 9);
        bindTexture(depth, 10);
        city.set("shade", 10);
        bindTexture(sky, 11);
        glBindVertexArray(vao);
        glEnable(GL_CLIP_DISTANCE0);
        glMultiDrawElements(GL_TRIANGLES, count.data(), GL_UNSIGNED_INT, first.data(), first.size());
        if (paris)
            city.set("resident", 0);
        // Include the leaf silhouettes on the Seine. The distance cap and
        // fade in the mirrored view keep distant branches out of the pass.
        bool foliage = finish && quality == 2;
        if (!paris && quality == 2)
            grove.begin();
        submitted += metro.draw(planes, eye, pass, foliage ? &grove : nullptr);
        if (!paris && quality == 2) {
            city.set("instanced", 1);
            submitted += 3 * grove.draw(planes, eye, pass, detail, foliage && !pass);
        }
        if (foliage) {
            if (!leaves.id)
                leaves.make(urbanVS, leafFS);
            leaves.use();
            leaves.set("materials", 14);
            leaves.set("shade", 10);
            leaves.set("vp", vp);
            leaves.set("lightVP", lightVP);
            leaves.set("eye", eye);
            leaves.set("solar", sun);
            leaves.set("lighting", light);
            leaves.set("mirror", pass ? (paris ? 2 : 1) : 0);
            leaves.set("instanced", 1);
            leaves.set("time", t);
            leaves.set("aircraft", aircraft);
            plants.apply(leaves);
            // Partially cover edge samples instead of switching an entire
            // distant leaf on and off. Alpha still carries opaque gloss.
            bool coverage = multisampled;
            leaves.set("sampleLeaves", int(coverage));
            if (coverage) {
                glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                glEnable(GL_SAMPLE_ALPHA_TO_ONE);
            }
            submitted += grove.drawLeaves();
            if (coverage) {
                glDisable(GL_SAMPLE_ALPHA_TO_ONE);
                glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            }
        }
        glDisable(GL_CLIP_DISTANCE0);
        if (!paris && quality == 2 && !pass)
            submitted += 3 * lawn.draw(vp, lightVP, aircraft, t, plants, planes, light);
        return submitted / 3;
    }
};
} // namespace ik
