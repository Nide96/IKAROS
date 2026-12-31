#pragma once
namespace ik {
// UVs are window bays and storeys for stone walls, dormer bays for mansards.
// Evaluate trim in screen space, then fade to a single colour per window
// before ironwork becomes narrower than one pixel.
constexpr char parisFS[] = R"GL(
uniform int parisDetail;
float parisNoise(vec2 p) {
 return fract(52.982 * fract(dot(p,vec2(.06711,.005837))));
}
// Opaline lantern with a flared bronze frame. Keep the lamp's old anchor;
// the bright part is the small mantle behind the glass. The seams converge
// to their mean coverage as a lantern becomes smaller than a few pixels.
vec3 parisLantern(vec2 uv,vec3 glass,vec3 n,vec3 ray,vec3 light,int hour,vec2 weather) {
    vec2 p=2.*uv-1.;
    vec2 footprint=fwidth(p);
    float aa=clamp(.53*max(footprint.x,footprint.y),.016,.31);
    float farMix=smoothstep(.22,.91,max(footprint.x,footprint.y));
    float side=1.-abs(n.y);
    float edge=max(abs(p.x)-.105*p.y*side,abs(p.y));
    float pane=1.-smoothstep(.824-aa,.824+aa,edge);
    float band=1.-smoothstep(.035,.035+aa,abs(p.y-.52));
    pane*=1.-.91*band*side;
    pane=mix(pane,.60,farMix);
    float storm=clamp(.53*weather.x+.33*weather.y,0.,1.);
    float power=hour==2?1.:storm+(hour==1?.18:0.);
    float rim=1.-abs(dot(n,ray));
    float sky=.5+.5*reflect(ray,n).y;
    vec3 paneTint=vec3(.236,.286,.31)+vec3(.19,.254,.308)*(sky+.31*rim*rim);
    vec3 bronze=vec3(.132,.162,.151)*light;
    float core=exp2(-dot(p*p,vec2(8.,4.)));
    core=mix(core,.18,farMix);
    vec3 glow=mix(vec3(1.,.565,.213),vec3(.909,.926,1.),step(.75,glass.b));
    vec3 lit=paneTint*(.57+.32*light)+glow*power*(.56+1.66*core);
    return mix(bronze,lit,pane);
}
// Uplight the ironwork from the successive platforms. The inside of
// the four legs catches more of the wash than the outward bracing.
// Evaluate the same static lighting for direct and reflected views.
vec3 ironFloodlight(vec3 p,vec3 n) {
 vec2 centre=vec2(337.05,-156.18)-p.xz;
 float inward=dot(n.xz,centre)*inversesqrt(1.+dot(centre,centre));
 float faces=clamp(.53+.37*inward-.45*n.y,.08,1.);
 float landings=exp2(-.28*abs(p.y-64.6))+exp2(-.32*abs(p.y-122.7))+
                exp2(-.23*abs(p.y-283.));
 float upper=smoothstep(104.,147.,p.y);
 float wash=.28+.73*faces+.40*landings+.17*upper;
 vec3 lamp=mix(vec3(.94,.449,.114),vec3(1.13,.731,.272),
               clamp(.46*faces+.31*upper+.42*landings,0.,1.));
 return lamp*wash;
}
// Warm the high end of dry flagstone and gravel. The curve is evaluated
// on the stone itself so shadow and light get the same material response.
// Leave dark joints, road paint, illuminated inlays and snow to their passes.
vec3 parisPavingTint(vec3 stone) {
 float high=clamp(dot(stone,vec3(.30,.59,.11))-.42,0.,.58);
 return vec3(1.)-vec3(.61,.68,.77)*(high*(1.-.78*high)*parisDryStone());
}
// Aerial photos carry baked highlights. Compress their bright, neutral
// tail before any of the road markings, authored plazas or weather layers.
// Use the same curve either side of the near / regional atlas transition.
vec3 parisGroundPalette(vec3 c, float lawn) {
 float y=dot(c,vec3(.30,.59,.11));
 float excess=max(y-.43,0.);
 float dry=parisDryStone()*(1.-lawn);
 return c*(vec3(1.)-vec3(.42,.49,.59)*(dry*excess));
}
#ifdef PARIS_IRON
uniform sampler2DArray monumentMaps;
uniform sampler2DArray elevations;
#ifndef IK_FACADE_PHOTOS
// OpenGL keeps photographs and monument maps in one array.
#define IK_FACADE_PHOTOS elevations
#endif
// Halles immediately before the Arc, Coeur before Beaubourg. R is local response,
// GB are slopes in the architectural plane. No extra texture binding.
void hallesSurvey(int mat,int tag,vec2 st,float dist,inout vec3 c,inout vec3 n) {
    int index=mat==38 ? tag : (mat==35 ? 2 : 3);
    vec2 p=st;
    if(index==2) p=vec2(st.x/4.33,1.-st.y/6.18);
    if(index==3) p=vec2(st.x/9.3,1.-st.y/8.47);
    vec2 dx=dFdx(p),dy=dFdy(p);
    vec2 q=index==3?abs(mod(p+1.,2.)-1.):clamp(p,vec2(.002),vec2(.998));
    // Tags 8..11 are the Cité, République and Bourse observations.
    // Each new group of four is inserted before the previous one.
    float layerId=float(textureSize(elevations,0).z-(index>=8?37:index>=4?29:17)+index);
    vec3 data=textureGrad(elevations,vec3(q,layerId),dx,dy).rgb;
    float weight=1.-smoothstep(102.,221.,dist);
    if(index!=3) {
        vec2 border=min(p,1.-p);
        weight*=smoothstep(0.,.024,min(border.x,border.y));
    }
    float strength=index==3?.88:index==2?1.14:1.55;
    c*=1.+(data.r-.5)*strength*weight;
    vec3 tangent=vec3(n.z,0.,-n.x);
    vec3 bump=(data.g-.5)*tangent-vec3(0.,data.b-.5,0.);
    n=normalize(n+bump*weight*(index==3?.28:.78));
}
// Halles and Saint-Eustache. Local metre UVs rotate with the surveyed
// panels. Average the lead, glass joints and tile pattern as soon as the
// footprint approaches a pixel, also in oblique FPV views.
float hallesJoint(vec2 p,vec2 widths) {
    vec2 d=abs(fract(p+.5)-.5);
    vec2 aa=max(fwidth(p),vec2(.0001));
    vec2 line=1.-smoothstep(widths-aa*.58,widths+aa*.58,d);
    line=mix(line,2.*widths,smoothstep(.19,.62,aa));
    return max(line.x,line.y);
}
// Ground projectors at the three new monuments. Keep the wash on stone,
// below the upper ledges, independent of eye direction or time of day.
vec3 coeurNight(vec3 p,vec3 n,vec3 c,vec3 rgb,vec3 outside) {
    vec2 d=p.xz-vec2(4329.704,-92.789);
    bool tower=dot(d,d)<132.;
    if(!tower){
        d=p.xz-vec2(4266.51,-386.809);
        if(dot(d,d)>73.) d=p.xz-vec2(4209.341,-38.203);
        if(dot(d,d)>62.) {
            vec2 chapel=p.xz-vec2(4043.484,196.969);
            vec2 statue=p.xz-vec2(5432.001,-1140.94);
            vec2 exchange=p.xz-vec2(3887.502,-632.115);
            if(dot(chapel,chapel)<538.) d=chapel;
            else if(dot(statue,statue)<112.) d=statue;
            else if(dot(exchange,exchange)<1521.) d=exchange;
            else {
                vec2 fountain=p.xz-vec2(3941.95,440.395);
                vec2 church=p.xz-vec2(3750.,-295.);
                vec2 gallery=p.xz-vec2(3478.,-758.);
                vec2 garden=p.xz-vec2(3459.55,1132.219);
                if(dot(fountain,fountain)<87.) d=fountain;
                else if(dot(church,church)<1580.) d=church;
                else if(dot(gallery,gallery)<1388.) d=gallery;
                else if(dot(garden,garden)<8.) d=garden;
                else return outside;
            }
        }
    }
    float h=max(p.y-10.,0.);
    float face=1.-.56*max(n.y,0.);
    float beam=.5+.5*cos(dot(d,vec2(1.43,.934)));
    float fade=tower?.64+.36*cos((h-7.)*.254):.91;
    return rgb+c*vec3(.453,.296,.147)*face*(.45+.55*beam*beam)*fade;
}
// Beaubourg. The four observation layers precede Halles and Arc. The
// window pattern stays in the facade frame, independent of camera tilt.
void beaubourgSurvey(int mat,int tag,vec2 st,float dist,inout vec3 c,inout vec3 n) {
    if(mat==41 && tag>=230 && tag<=232) return; // Tuileries, no plaza normal map
    int index=mat==39?0:mat==40?tag:3;
    vec2 p=mat==39?vec2(st.x/12.8,(16.28-st.y)/7.):mat==41?st*.53:st;
    vec2 dx=dFdx(p),dy=dFdy(p);
    vec2 q=mat==40?clamp(p,vec2(.002),vec2(.998)):
           mat==39?abs(mod(p+1.,2.)-1.):fract(p);
    float slot=float(textureSize(elevations,0).z-21+index);
    vec3 data=textureGrad(elevations,vec3(q,slot),dx,dy).rgb;
    float weight=1.-smoothstep(68.,185.,dist);
    if(mat==40) {
        vec2 edge=min(p,1.-p);
        weight*=smoothstep(0.,.019,min(edge.x,edge.y));
    }
    c*=1.+(data.r-.5)*weight*(mat==39?.77:mat==41?.65:1.55);
    vec3 t=mat==41?vec3(.938,0.,.346):vec3(n.z,0.,-n.x);
    vec3 b=mat==41?vec3(-.346,0.,.938):vec3(0.,-1.,0.);
    n=normalize(n+((data.g-.5)*t+(data.b-.5)*b)*weight*(mat==40?.74:.29));
}

float beaubourgGlass(int tag,vec3 n,vec3 ray,float dist) {
    float rim=1.-abs(dot(n,ray));
    float face=tag==241?.225:.16;
    return (face+.40*rim*rim)*(1.-smoothstep(290.,498.,dist));
}

vec3 beaubourgFinish(int mat,int tag,vec2 st,vec3 pos,vec3 c,vec3 rgb,vec3 n,vec3 ray,
                     float vis,float dist,inout float gloss) {
    float gain=1.-smoothstep(79.,174.,dist);
    float rim=pow(clamp(1.-abs(dot(ray,n)),0.,1.),3.);
    vec3 r=reflect(ray,n);
    if(mat==41) {
        // Original west murals. Two lamp tracks, one lit box in three
        // on the garden side. The painted relief uses independent UVs.
        if(tag==232) {
            vec2 q=pos.xz-vec2(2844.139,-485.577);
            float u=dot(q,vec2(.890446,.455105));
            bool river=dot(q,vec2(-.455105,.890446))>0.;
            float pitch=river?3.04:9.12;
            float dx=mod(u-35.11+.5*pitch,pitch)-.5*pitch;
            float top=smoothstep(3.,7.1,pos.y);
            float wash=exp2(-dx*dx*(.34+top*.71));
            vec3 lamp=river?vec3(1.,.809,.546):vec3(.68,.852,1.);
            return rgb+c*lamp*(.112+wash*(.18+.48*top))*gain;
        }
        // Beyond the first 52 m the two runs are continuous. UV.y is
        // chainage from the first print, UV.x is signed across the road.
        // Leave the central lane open and soften the wash at the exit.
        if(tag==230 || tag==231) {
            float side=st.x-(tag==231?4.35:0.);
            float u=mod(st.y+1.09,4.)-2.;
            float nearPool=1.-smoothstep(48.,94.,dist);
            vec3 strip=mix(vec3(.57,.806,1.),vec3(1.,.741,.427),smoothstep(-2.,2.,side));
            float dx=abs(side)-3.38;
            if(tag==231) {
                // Filtered concrete pores remain fixed to the soffit even
                // where the two strips overlap at grazing angles.
                float pores=layer(st*vec2(.51,.32),1.).a-.67;
                float glow=exp2(-2.2*u*u-3.8*dx*dx);
                vec3 ceiling=rgb+c*strip*(.061+.52*glow)*nearPool;
                return ceiling*(1.+.93*pores*nearPool);
            }
            // Overlapping wide beams on rough asphalt, with a tighter
            // core and a diffuse bounce along the foot of each wall.
            float base=exp2(-.28*dx*dx);
            float pool=exp2(-.81*u*u);
            float grain=layer(st*.39,1.).a-.66;
            float exitFade=1.-smoothstep(800.,808.,st.y);
            float light=base*(.14+.59*mix(.45,pool,nearPool));
            rgb=rgb*(1.-.19*base*exitFade)+c*strip*light*exitFade*gain;
            return rgb*(1.+.61*grain*gain);
        }
        // Tuileries. Keep the aggregate, omit the joints of the Carrousel
        // setts. st is measured along the ramp and across its two lanes.
        if(tag==2 && pos.x>2819. && pos.x<2926. && pos.z> -503. && pos.z< -438. && pos.y<6.4) {
            float grain=layer(st*.39,1.).a-.66;
            rgb*=1.+grain*.51*gain;
            float cover=smoothstep(33.8,36.1,st.x);
            if(cover>0.) {
                // A light pool below each lit box. Left run every third unit.
                float u=st.x-35.11;
                vec2 d=vec2(mod(u+1.52,3.04)-1.52,st.y-8.46);
                vec2 e=vec2(mod(u+4.56,9.12)-4.56,st.y-1.37);
                vec3 lamps=vec3(1.,.769,.471)*exp2(-.76*d.x*d.x-.32*d.y*d.y)
                          +vec3(.627,.831,1.)*exp2(-.48*e.x*e.x-.32*e.y*e.y);
                rgb+=c*lamps*.648*cover*gain;
            }
            return rgb;
        }
        if(tag==3 || tag==4) {
            // Palais-Royal. Local metres, aligned with the two guide ranks.
            vec2 grid=(st-vec2(-31.193,143.454))/3.19;
            vec2 aa=fwidth(grid);
            float lane=max(stripeCoverage(grid.x-.5,.03,aa.x),stripeCoverage(grid.y-.5,.03,aa.y));
            float joint=hallesJoint(grid*2.,vec2(.004));
            if(tag==3) {
                vec2 q=grid*18.;
                float tile=abs(stripeCoverage(q.x,.5,aa.x*18.)-stripeCoverage(q.y,.5,aa.y*18.));
                rgb*=1.-.24*joint+lane*mix(.28,1.63,tile);
            } else {
                vec2 q=st*vec2(16.2,22.);
                float grate=hallesJoint(q,vec2(.23,.18));
                rgb*=.51+.91*grate+.33*lane;
                if(lighting==2) rgb+=vec3(.13,.25,.18)*(.72-.56*grate);
            }
            gloss=max(gloss,.085*gain);
            return rgb;
        }
        // Granite setts down the slope. Wider slabs around Stravinsky.
        if(n.y>.55) rgb*=parisPavingTint(c);
        vec2 p=tag==1?st/vec2(1.38,.83):st/vec2(.248,.156);
        float shift=1.-smoothstep(.2,.52,fwidth(p.y));
        if(tag!=1) p.x+=.5*mod(floor(p.y),2.)*shift;
        float grain=(parisNoise(floor(p))-.5)*shift;
        float joint=hallesJoint(p,tag==1?vec2(.005,.007):vec2(.022,.023));
        float band=hallesJoint(st/vec2(3.2,6.4),vec2(.004,.003));
        if(tag==2) {
            // Place du Carrousel: setts without transverse concrete seams.
            float radius=length(st);
            float track=(1.-smoothstep(.0,1.2,abs(mod(radius+.2,3.8)-1.9)))*
                        (1.-smoothstep(36.,40.,radius));
            float stone=layer(st*.23,1.).a-.67;
            rgb*=1.+gain*(.163*grain-.34*joint+.71*stone-.076*track);
        } else rgb*=1.+gain*(.107*grain-.31*joint-.19*band);
        gloss=max(gloss,.045*gain);
    } else if(mat==42) {
        float grid=hallesJoint(st*23.,vec2(.092));
        rgb*=.52+.71*grid;
    } else if(mat==43 || mat==44) {
        float spec=pow(max(0.,dot(r,solar)),mat==44?47.:29.);
        if(tag==221) {
            // Gilt on the wreaths, palms and the Victory above Châtelet.
            vec3 sky=min(atmosphere(r),vec3(1.));
            float band=.5+.5*cos(r.y*8.6+r.x*2.7);
            rgb=rgb*.76+c*(.048+sky*(.16+.31*band)+.26*rim)+vec3(.98,.78,.39)*spec*vis;
            gloss=max(gloss,.11*gain);
            if(lighting==2) rgb+=c*vec3(.42,.29,.12);
        } else if(tag==222 || tag==226) {
            // Weathered bronze. The two groups face different directions.
            vec3 sky=min(atmosphere(r),vec3(.91,.97,.99));
            float high=smoothstep(-.4,.74,r.y);
            vec3 beam=tag==226?vec3(.544,-.24,-.802):vec3(-.663,-.24,.709);
            float front=max(0.,dot(n,beam));
            vec3 tint=mix(vec3(.82,.73,.60),vec3(.54,.84,.83),high);
            rgb=rgb*(.83+.18*high)+sky*tint*(.027+.072*high+.13*rim);
            if(tag==226) {
                // In the recess, keep the patina dark in the folds. A low
                // frequency variation is fixed to the casting in world space.
                vec2 bronzeUV=vec2(pos.x-.47*pos.z,pos.y+.21*pos.z+.08*pos.x);
                float patina=layer(bronzeUV*.417,1.).a-.69;
                rgb*=vec3(1.055,.978,.918)+vec3(.25,.42,.354)*patina*gain;
                // Broad reflected light from the pale facing of the niche.
                float bounce=max(0.,dot(n,vec3(-.233,.562,-.793)));
                rgb+=c*(vec3(.133,.096,.067)+.223*front+.186*rim+
                         vec3(.225,.216,.175)*bounce);
            }
            rgb+=vec3(.396,.371,.305)*spec*vis;
            if(lighting==2) rgb+=c*vec3(.64,.487,.337)*(.19+.87*front+.27*rim);
            gloss=max(gloss,.075*gain);
        } else if(tag==223) {
            // Eleven black/white pairs per cylinder. Integrate both materials
            // over a pixel before lighting the polished edge at grazing angles.
            float aa=fwidth(st.x);
            float white=mix(stripeCoverage(st.x,.5,aa),.5,smoothstep(.85,2.,aa));
            rgb*=mix(vec3(.124,.132,.146),vec3(1.,.992,.967),white);
            rgb+=vec3(.18,.17,.16)*(spec*vis+.18*rim);
            gloss=max(gloss,.078*gain);
        } else if(tag==224) {
            // Mirrored steel. The horizon moves continuously across the
            // spheres even in the preview pass without screen reflections.
            vec3 sky=min(atmosphere(r),vec3(1.));
            float band=smoothstep(-.13,.14,r.y);
            vec3 ground=vec3(.19,.168,.141)*(.8+.2*sin(12.*r.x+4.*r.z));
            rgb=.21*rgb+mix(ground,sky,.18+.66*band)+vec3(.62,.54,.42)*spec*vis;
            gloss=max(gloss,.38*gain);
        } else if(tag==225) {
            // Veins stay in the stone, including around the back of a shaft.
            vec2 d=pos.xz-vec2(3941.95,440.395);
            vec2 stone=vec2(dot(d,vec2(.83,.56)),pos.y+.23*d.x-.46*d.y);
            float grain=layer(stone*.649,1.).a-.69;
            float vein=layer(stone*vec2(.171,.41),2.).a-.42;
            rgb*=1.+gain*(.66*grain+.59*vein);
            rgb+=vec3(.24,.205,.181)*(.14*rim+spec*vis);
            if(lighting==2) rgb+=c*vec3(.285,.173,.11);
            gloss=max(gloss,.065*gain);
        } else if(tag==228) {
            // Oxidised bronze in the open squares. World-fixed tarnish and
            // warm skylight glints, independent of the survey tile origin.
            vec2 castUV=vec2(pos.x-.47*pos.z,pos.y+.21*pos.z+.08*pos.x);
            float facing=smoothstep(-.42,.62,r.y);
            float grain=layer(castUV*.73,1.).a-.69;
            float patina=layer(castUV*.16,2.).a-.46;
            float relief=1.-smoothstep(27.,93.,dist);
            rgb*=vec3(1.03,.96,.96)+relief*(vec3(.46,.29,.26)*grain+
                                           vec3(-.23,.29,.18)*patina);
            vec3 sky=min(atmosphere(r),vec3(1.));
            rgb+=sky*vec3(.89,.88,.81)*(.027+.12*facing+.17*rim);
            rgb+=vec3(.69,.61,.47)*spec*vis;
            if(lighting==2) rgb+=c*vec3(.49,.39,.27)*(.26+.78*max(0.,dot(n,vec3(-.58,.44,.67))));
            gloss=max(gloss,.11*gain);
        } else if(tag==227) {
            // Carved limestone. A broad diffuse highlight on the rounded
            // folds, with a fine, fixed grain that dies off in flight.
            vec2 cut=vec2(pos.x-.47*pos.z,pos.y+.21*pos.z+.08*pos.x);
            float grain=layer(cut*1.14,1.).a-.69;
            float detail=1.-smoothstep(5.,29.,dist);
            rgb=rgb*(.953+.16*grain*detail)+c*(.05+.037*rim);
            if(lighting==2) rgb+=c*vec3(.124,.093,.062);
        } else rgb=rgb*(.96+.04*gain)+vec3(.17,.18,.19)*(spec*vis+.28*rim);
        if(lighting==2) rgb+=c*(.062+.046*max(-n.y,0.));
    } else if(mat==39) {
        vec2 pane=(st-vec2(.86,9.28))/vec2(1.6,3.50);
        float bars=hallesJoint(pane,vec2(.026,.015));
        vec3 t=vec3(n.z,0.,-n.x);
        vec2 room=pane-.37*vec2(dot(ray,t),ray.y)/max(.29,abs(dot(ray,n)));
        float inner=hallesJoint(room*vec2(.33,.51),vec2(.031,.035));
        vec3 glass=rgb*(.74-.31*inner);
        vec3 sky=min(atmosphere(r),vec3(.91,.97,.99));
        glass=mix(glass,sky*vec3(.57,.72,.81),.14+.19*smoothstep(-.11,.41,r.y)+.22*rim);
        if(lighting==2) {
            float warm=parisNoise(floor(pane*vec2(.41,.5)));
            glass+=vec3(.48,.315,.16)*(.07+.49*warm*warm)*(1.-inner*.91);
        }
        rgb=mix(glass,rgb*.33,bars*.93);
        gloss=max(gloss,.084*(1.-bars));
    } else if(mat==24 && (tag==241 || tag==242)) {
        vec3 sky=min(atmosphere(r),vec3(1.));
        rgb=mix(rgb*.76,sky*vec3(.77,.91,.97),.26+.43*rim);
        rgb+=vec3(.28,.29,.26)*pow(max(0.,dot(r,solar)),44.)*vis;
        if(lighting==2)rgb+=vec3(.22,.19,.15);
    }
    return rgb;
}


float hallesGlass(vec3 n,vec3 ray,float dist) {
    float rim=1.-abs(dot(n,ray));
    return (.24+.5*rim*rim)*(1.-smoothstep(80.,160.,dist));
}
vec3 mandelaGrass(vec3 pos,vec3 base,vec3 light,float dist) {
    vec4 grass=layer(pos.xz*.31,2.);
    float colour=layer(pos.xz*.036,1.).a-.69;
    float tufts=layer(pos.xz*.064,2.).a-.42;
    float nearDetail=1.-smoothstep(66.,187.,dist);
    vec3 turf=mix(base,grass.rgb*light,.41*nearDetail);
    return turf*(1.+.82*colour+vec3(1.13,.77,.56)*tufts+.68*(grass.a-.42)*nearDetail);
}
vec3 clippedHedge(vec3 pos,vec3 base,vec3 n,float dist) {
    // Sample all faces of the low box hedges, including the vertical sides.
    vec2 p=pos.xz*(1.-abs(n.xz))+pos.y*n.xz;
    float grain=layer(p*1.916,2.).a-.42;
    float clump=layer(p*.591,2.).a-.42;
    return base*(1.+(.73*grain+.79*clump)*(1.-smoothstep(41.,112.,dist)));
}
vec3 parisHalles(int mat,int tag,vec2 st,vec3 c,vec3 rgb,vec3 light,vec3 n,vec3 view,float vis) {
    if(mat==36){
        if(tag==7) {
            // Montparnasse terrace boards in metres. Only resolve the
            // staggered ends where several pixels still cover one strip.
            vec2 p=st/vec2(2.94,.157);
            float weight=1.-smoothstep(.17,.61,max(fwidth(p.x),fwidth(p.y)));
            p.x+=.33333*mod(floor(p.y),3.)*weight;
            float tone=parisNoise(floor(p))-.5;
            float joint=hallesJoint(p,vec2(.0026,.020));
            return rgb*(1.+.129*tone*weight-.35*joint);
        }
        if(n.y>.55) rgb*=parisPavingTint(c);
        if(tag==6) {
            // Alternating granite setts on the Concorde island. Use the
            // undisturbed grid to fade subpixel offsets and colour changes.
            vec2 p=st/vec2(.266,.172);
            vec2 span=fwidth(p);
            float weight=1.-smoothstep(.17,.61,max(span.x,span.y));
            p.x+=.5*mod(floor(p.y),2.)*weight;
            float grain=layer(st*.72,1.).a-.69;
            float stone=parisNoise(floor(p))-.5;
            float joint=hallesJoint(p,vec2(.014,.019));
            return rgb*(1.+.62*grain+.149*stone*weight-.32*joint);
        }
        vec2 p=st*vec2(.78,1.58);
        float weight=1.-smoothstep(.19,.83,max(fwidth(p.x),fwidth(p.y)));
        float variation=parisNoise(floor(p))-.5;
        float mortar=hallesJoint(p,vec2(.006,.011));
        float undulation=layer(st*.029,1.).a-.69;
        float grain=layer(st*.575,1.).a-.69;
        if(tag==5) {
            // Light compacted gravel on the octagon and the garden paths.
            float grit=layer(st*1.263,1.).a-.69;
            return rgb*(1.+.39*undulation+.52*grain+.72*grit*weight);
        }
        return rgb*(1.+variation*.10*weight-.24*mortar+.54*undulation+.67*grain*weight);
    }
    vec3 r=reflect(view,n);
    vec3 sky=min(atmosphere(r),vec3(1.));
    float rim=pow(clamp(1.+dot(view,n),0.,1.),3.);
    float day=lighting==2?.27:1.;
    if(mat==34 && tag==2) {
        // Carrousel. st is in metres relative to the skylight. Refract the
        // view towards four sloping faces below the shallow weather cover.
        // The signed distances to their planes give a continuous inner seam.
        vec3 through=refract(view,n,.67);
        vec2 dir=mat2(.93210,-.36219,.36219,.93210)*through.xz;
        vec4 ray4=vec4(dir,-dir);
        vec4 t=(7.55-vec4(st,-st))/max(vec4(.001),ray4-through.y*1.52);
        vec2 inner=st+dir*min(min(t.x,t.y),min(t.z,t.w));
        vec2 grid=vec2(st.x+st.y,st.x-st.y)*.66667;
        float seam=abs(abs(st.x)-abs(st.y));
        float aa=max(.002,.58*length(fwidth(st)));
        float ridge=1.-smoothstep(.064-aa,.064+aa,seam);
        float cap=max(hallesJoint(grid,vec2(.014)),ridge*(1.-smoothstep(.06,.32,aa)));
        float steel=hallesJoint(vec2(inner.x+inner.y,inner.x-inner.y)*.585,vec2(.024));
        float diagonal=abs(abs(inner.x)-abs(inner.y));
        float bevel=1.-smoothstep(.0,.09+fwidth(diagonal),diagonal);
        vec3 hall=mix(vec3(.109,.192,.242),vec3(.29,.393,.427),smoothstep(-2.,5.,inner.x));
        if(lighting==2) hall=vec3(.91,.514,.185)*(.69+.26*cos(inner.y*.63));
        hall=mix(hall,vec3(.101,.144,.161),max(steel*.76,bevel*.54));
        vec3 glass=mix(hall,sky*vec3(.82,.93,.97),.24+.52*rim);
        glass+=vec3(.96,.80,.52)*pow(max(0.,dot(r,solar)),98.)*vis*day;
        return mix(glass,vec3(.47,.52,.52)*light,cap*.91);
    }
    if(mat==34 && tag==3) {
        // The circular glass roof has a continuous 68-sector grid. Filter
        // the secondary horizontal panes as they recede in oblique flight.
        float frame=hallesJoint(st*vec2(2.,3.),vec2(.035,.044));
        float pane=1.-smoothstep(.085,.56,max(fwidth(st.x),fwidth(st.y)));
        float tint=parisNoise(floor(st*vec2(2.,3.)))-.5;
        vec3 interior=lighting==2 ? vec3(.86,.548,.224) : vec3(.107,.176,.214)*(.67+.39*n.y);
        vec3 colour=mix(interior,sky*vec3(.872,.935,.966),.31+.46*rim);
        colour+=vec3(.91,.802,.655)*pow(max(0.,dot(r,solar)),113.)*vis*day;
        return mix(colour*(1.+pane*tint*.122),vec3(.51,.54,.56)*light,frame*.87);
    }
    if(mat==34 && tag==6) {
        // Montparnasse. The UV grid counts bays and floors on the curving
        // skin. Each suite shares its lights, even across a mesh boundary.
        vec2 span=max(fwidth(st),vec2(.0001));
        float resolved=1.-smoothstep(.28,.92,max(span.x,span.y));
        vec2 cell=floor(st);
        vec2 p=fract(st);
        float shift=3.*parisNoise(vec2(cell.y,.42));
        vec2 suite=vec2(floor((cell.x+shift)/3.),cell.y);
        float seed=parisNoise(suite);
        float tint=parisNoise(cell+vec2(.79,4.32));
        float bare=smoothstep(.04-.63*span.x,.04+.63*span.x,min(p.x,1.-p.x));
        float bay=smoothstep(.18-.6*span.y,.18+.6*span.y,p.y)*
                  (1.-smoothstep(.975-.6*span.y,.975+.6*span.y,p.y));
        float opening=mix(.72,bare*bay,resolved);
        vec3 reflection=mix(vec3(.135,.162,.188)*day,sky,smoothstep(-.16,.22,r.y));
        vec3 film=vec3(.48,.592,.694)*(.93+.185*tint*resolved);
        vec3 glass=reflection*film*(.52+.314*rim);
        float ceiling=1.-smoothstep(.038,.076+span.y,abs(p.y-.881));
        float shutter=smoothstep(.45,.96,tint);
        float blind=1.-.73*smoothstep(.83-.37*shutter,.92-.28*shutter,p.y);
        vec3 lamp=mix(vec3(.44,.55,.69),vec3(1.,.612,.304),parisNoise(suite+vec2(4.,11.)));
        float occupancy=smoothstep(.634,.792,seed);
        vec3 inside=lamp*occupancy*(.276+.298*ceiling)*blind*(.68+.54*tint);
        inside=mix(vec3(.053,.038,.024),inside,resolved)*(lighting==2?2.36:.211);
        glass+=inside*(1.-.74*rim)+vec3(.64,.595,.54)*pow(max(0.,dot(r,solar)),83.)*vis*day;
        return mix(rgb*.51,glass,opening);
    }
    if(mat==34 && (tag==4 || tag==5)){
        // Large clear panes. Their actual mullions are geometry. Let the
        // normal on each fold move the sky reflection across the curtain.
        vec2 uv=st*vec2(.342,.249);
        float nearPane=1.-smoothstep(.085,.49,max(fwidth(uv.x),fwidth(uv.y)));
        float shoulder=smoothstep(-.19,.37,r.y);
        float angle=sin(r.x*13.+r.z*9.);
        float tint=parisNoise(floor(uv+vec2(.13,.21)));
        vec3 groundTint=mix(vec3(.206,.249,.268),vec3(.373,.347,.296),.55+.28*angle);
        vec3 reflection=mix(groundTint*day,mix(sky,vec3(.412,.49,.52)*day,.243),
                            smoothstep(-.13,.14,r.y+.038*angle));
        float lit=smoothstep(.34,.79,tint)*nearPane;
        vec3 inside=mix(vec3(.108,.151,.169),vec3(.245,.264,.253),tint*nearPane);
        if(lighting==2) inside=mix(inside*.25,vec3(.71,.438,.219),.64*lit+.095);
        vec3 coating=clamp(.46+c,vec3(.71),vec3(1.));
        float reflectance=(tag==5?.61:.32)+.189*shoulder+.234*rim;
        vec3 glass=mix(inside,reflection,min(.951,reflectance))*coating;
        float shine=pow(max(0.,dot(r,solar)),83.);
        return glass+vec3(.77,.67,.511)*shine*vis*day;
    }
    if(mat==34){
        vec2 p=st*vec2(1.,.808);
        float joint=hallesJoint(p,vec2(.033,.022));
        float tone=(parisNoise(floor(p))-.5)*(1.-smoothstep(.2,.8,max(fwidth(p.x),fwidth(p.y))));
        vec3 steel=vec3(.86,.738,.495)*light;
        vec3 glass=mix(rgb*vec3(.98,.96,.78),sky*vec3(.92,.9,.81),.22+.32*rim);
        // The translucent concertina glows underneath the canopy. Use
        // an opaque, double-sided approximation in the existing depth pass.
        if(n.y<0.) glass=mix(glass,vec3(.93,.847,.663)*(lighting==2?.54:.91),.69);
        if(lighting==2) glass+=vec3(.201,.119,.043)*(.76+.24*abs(n.y));
        glass+=vec3(.86,.694,.418)*pow(max(0.,dot(r,solar)),72.)*vis*day;
        return mix(glass*(1.+.14*tone),steel*(n.y<0.?.72:1.),joint);
    }
    if(mat==35){
        vec2 p=st*vec2(3.55,3.98);
        float lead=hallesJoint(vec2(p.x+p.y,p.x-p.y)*.71,vec2(.039));
        float weight=1.-smoothstep(.31,.99,max(fwidth(p.x),fwidth(p.y)));
        vec2 cell=floor(p);
        float a=parisNoise(cell);
        vec3 dye=mix(vec3(.146,.236,.315),vec3(.324,.183,.143),smoothstep(.66,.93,a));
        dye=mix(dye,vec3(.63,.482,.207),smoothstep(.92,.99,a));
        if(tag==3) {
            // Small, alternating fragments of ruby and cobalt behind the
            // exterior tracery. Filter both the lead and the coloured tiles.
            vec2 uv=st*vec2(1.82,1.107);
            vec2 q=vec2(uv.x+uv.y,uv.x-uv.y);
            float ribs=hallesJoint(uv,vec2(.018,.013));
            vec2 detail=vec2(p.x*1.72,p.y*1.63);
            float nearGlass=1.-smoothstep(.21,.98,max(fwidth(detail.x),fwidth(detail.y)));
            float shard=parisNoise(floor(detail)*vec2(3.21,1.77));
            float group=parisNoise(floor(q)*vec2(3.57,2.39));
            float edge=hallesJoint(q,vec2(.045));
            vec3 glass=mix(vec3(.071,.117,.231),vec3(.26,.061,.058),
                           smoothstep(.49,.81,group*.56+shard*.44));
            glass=mix(glass,vec3(.446,.341,.185),smoothstep(.88,.994,shard)*.69);
            glass*=.65+.62*a;
            glass=mix(vec3(.109,.116,.169),glass,nearGlass);
            glass*=lighting==2 ? vec3(1.15,1.04,1.28) : .93*light;
            return mix(glass,sky,.105+.33*rim)*(1.-.39*lead-.34*ribs-.26*edge);
        }
        vec3 panel=mix(c*.68,dye,weight*.88);
        panel*=lighting==2?vec3(1.04,.91,.79):light*.72;
        return mix(panel,sky,.089+.19*rim)*(1.-.4*lead);
    }
    vec2 p=st*vec2(tag==0?.775:1.04,tag==0?.294:.217);
    float frame=hallesJoint(p,vec2(.031,.01));
    // Let the display and the backlit shop interior move behind the
    // exterior mullions. Filter both layers during passes at grazing angles.
    float facing=max(.23,-dot(view,n));
    vec2 slope=vec2(dot(view.xz,vec2(n.z,-n.x)),view.y)/facing;
    vec2 room=st+1.26*slope;
    float interior=hallesJoint(room*vec2(.41,.44),vec2(.042,.035));
    vec3 glass=mix(rgb*.66,sky*vec3(.76,.87,.94),.11+.31*smoothstep(-.2,.35,r.y)+.32*rim);
    vec2 bay=vec2(room.x*.162,(room.y+.5)*.24);
    float aa=max(fwidth(bay.x),fwidth(bay.y));
    float shopTint=parisNoise(floor(bay)+vec2(1.7,3.8));
    vec3 shop=mix(vec3(.22,.37,.45),vec3(1.,.693,.37),shopTint);
    shop=mix(shop,vec3(.58,.47,.35),smoothstep(.06,.3,aa));
    float reveal=smoothstep(.04,.18,fract(bay.y))*(1.-smoothstep(.8,.92,fract(bay.y)));
    float lamp=1.-smoothstep(.023,.037+aa,abs(fract(bay.y)-.813));
    float display=1.-hallesJoint((st+.27*slope)*vec2(.89,1.31),vec2(.12,.061));
    float trim=(.18+.63*reveal)*(1.-interior)*(.53+.47*display)+.97*lamp;
    trim=mix(trim,.4,smoothstep(.043,.21,aa));
    glass+=shop*(lighting==2?1.18:.57)*trim*(tag==0?1.:.52)*(1.-rim);
    vec3 metal=tag==0?vec3(.21,.22,.21):vec3(.675,.607,.464);
    return mix(glass,metal*light,frame);
}
// The last 13 layers are the Arc. R is local reflectance, GB store
// the two detail slopes in the rectified photograph (V points down).
// Apply them before lighting, in the actual frame of each facade.
void parisArc(vec3 p,vec2 uv,int index,float dist,inout vec3 c,inout vec3 n) {
 vec2 origin=p.xz-vec2(392.22036,-1881.3108);
 float face=dot(origin,vec2(.89985,.43620))>=0.?1.:-1.;
 vec3 tangent=face*vec3(.43620,0.,-.89985);
 float layerId=float(textureSize(elevations,0).z-13+index);
 vec3 sampleRGB;
 vec2 orientation=vec2(1.);
 float fade=1.-smoothstep(54.,208.,dist);
 if(index==12) {
    // Mirror at the physical edges of the limestone sample. Differentiate
    // the continuous coordinates so the mips stay stable at each fold.
    tangent=normalize(vec3(n.z,0.,-n.x));
    vec2 grid=vec2(dot(tangent.xz,origin)/5.65,(51.5-p.y)/5.2);
    vec2 tile=fract(grid*.5)*2.-1.;
    orientation=sign(tile);
    sampleRGB=textureGrad(elevations,vec3(abs(tile),layerId),
                          dFdx(grid)*orientation,dFdy(grid)*orientation).rgb;
    c*=1.+fade*.73*(sampleRGB.r*1.50-1.);
 } else {
    sampleRGB=texture(elevations,vec3(uv,layerId),.12).rgb;
    c*=mix(.96,clamp(sampleRGB.r*1.44,.19,1.32),.58+.42*fade);
 }
 vec2 slope=(sampleRGB.gb-vec2(128./255.))*orientation;
 vec3 bump=slope.x*tangent+vec3(0.,slope.y,0.);
 n=normalize(n+(bump-n*dot(n,bump))*fade*(index==12?.58:1.04));
}
// Beyond the 232 m mesh, retain the registered ornament on its backing
// wall. The close relief can occlude this projection as it streams in.
// The rectangles and strip order match tools/paris_arc.py.
float arcBacking(vec3 p,float dist) {
 vec2 origin=p.xz-vec2(392.22036,-1881.3108);
 float depth=dot(origin,vec2(.89985,.43620));
 float face=depth<0.?-1.:1.;
 float x=face*dot(origin,vec2(.43620,-.89985));
 vec2 q=vec2(x,-p.y);
 vec2 dx=dFdx(q),dy=dFdy(q);
 if(abs(abs(depth)-11.1)>.15) return 1.;
 float back=depth<0.?1.:0.,right=x>0.?1.:0.;
 float signX=2.*right-1.;
 float slot=2.*back+right;
 vec2 size,uv,offset=vec2(0.),scale=vec2(1.);
 if(p.y<53.) {
    size=vec2(12.,14.);
    uv=vec2(x-15.3*signX,51.65-p.y)/size+vec2(.5,0.);
 } else if(p.y>=65.94) {
    slot=10.+back;
    float part=(x+21.9)/10.95;
    size=vec2(10.95,1.91);
    uv=vec2(fract(part),(67.85-p.y)/size.y);
    scale.y=.244;
    offset.y=.25*floor(part)+.003;
    if(abs(x)>=21.9) return 1.;
 } else if(abs(x)<11.2) {
    slot+=4.;
    size=vec2(7.96,8.73);
    uv=vec2(x-6.98*signX,64.83-p.y)/size+vec2(.5,0.);
 } else {
    slot=8.+back;
    size=vec2(10.12,6.12);
    uv=vec2(x-16.48*signX,62.22-p.y)/size+vec2(.5,0.);
    scale.y=.496;
    offset.y=.5*right+.002;
 }
 if(any(greaterThan(abs(uv-.5),vec2(.5)))) return 1.;
 float slotId=float(textureSize(elevations,0).z-13)+slot;
 float tone=textureGrad(elevations,vec3(offset+uv*scale,slotId),dx*scale/size,dy*scale/size).r;
 return mix(1.,tone*(255./175.),smoothstep(165.,218.,dist)*(1.-smoothstep(520.,870.,dist)));
}
// Notre-Dame west front. Reuse the nave frame and the three door
// positions from paris_cathedrale.py. Keep the reveal anchored to each
// carved arch, including when the low-detail figures take over.
vec3 westPortal(vec3 rgb,vec3 p,vec3 n,int group,float dist) {
 vec2 q=p.xz-vec2(4399.9723,464.3668);
 vec2 across=vec2(-.454951,.890517), front=vec2(-.890517,-.454951);
 float depth=dot(q,front);
 if(depth<66.4 || depth>68.6 || p.y<7.7 || p.y>25.) return rgb;
 float x=dot(q,across), bay=round(x/14.), u=x-14.*bay;
 if(abs(bay)>1.) return rgb;
 float width=bay==0.?4.:3.5;
 float h=max(0.,p.y-14.4);
 float edge=abs(u)+h*h*(bay==0.?.044:.052);
 float mask=(1.-smoothstep(width+.96,width+2.55,edge))*(1.-smoothstep(91.,178.,dist));
 float recess=1.-smoothstep(66.72,67.49,depth);
 // Let the wall behind the pointed mouldings recover its ordinary
 // masonry shading before the tip of each arch.
 mask*=1.-smoothstep(19.65,22.55,p.y)*(.56+.44*recess);
 float pier=1.-smoothstep(width-.72,width+.39,edge);
 float contact=1.-smoothstep(0.,.71,abs(edge-width));
 float sill=1.-smoothstep(7.84,8.65,p.y);
 // Grazing light picks out opposite cheeks of the two outer arches.
 // The central beam sits higher, just below the carved registers.
 float focus=bay==0.?16.:bay<0.?13.65:14.81;
 vec2 lamp=vec2((u+.95*bay)*.278,(p.y-focus)*.143);
 float pool=exp2(-dot(lamp,lamp));
 float rake=max(0.,.66*dot(n.xz,front)-.46*n.y-(bay==0.?.23:.63*bay)*dot(n.xz,across));
 vec3 tint=bay<0.?vec3(.781,.839,.922):bay>0.?vec3(1.,.708,.408):vec3(1.,.834,.58);
 float ao=1.-.44*recess-.18*contact-.25*sill;
 vec3 result=rgb*ao;
 if(group==6) {
    // Oak leaves. The trumeau and lintel occlude the inner edges.
    float inside=min(abs(u)-.22,min(width*.92-abs(u),14.18-p.y));
    float bounce=smoothstep(-.02,.64,inside);
    vec3 oak=bay<0.?vec3(.84,.91,.98):bay>0.?vec3(1.05,.913,.808):vec3(1.07,1.,.909);
    result*=oak*(.47+.62*bounce);
    result+=tint*vec3(.145,.097,.059)*pool*bounce;
 } else {
    float cut=.33+.73*rake;
    float wash=lighting==2?.48:.175;
    result*=.78+.31*cut+.17*pool;
    result+=tint*(wash*cut*pool*(.41+.59*pier)*ao)*(group==3?.39:1.);
 }
 return mix(rgb,result,mask);
}
// Pont Neuf. The underside shares the deck's aerial UVs in IKP2. Unroll
// the two elliptical barrels in metres instead. The bearing and pier
// stations match seinePiers. Coordinates are independent of mesh normals,
// so courses join across facets, including in the reflected view.
vec3 neufVault(vec3 base,vec3 p,float dist) {
 bool south=p.z>15.;
 vec2 axis=south?vec2(.86317,.50491):vec2(.87676,.48092);
 vec2 d=p.xz-(south?vec2(3741.008,53.030):vec2(3839.810,-120.538));
 float pitch=south?13.525:21.188;
 float along=dot(d,axis), station=dot(d,vec2(-axis.y,axis.x));
 float bay=floor(station/pitch);
 // The end ramps replace the elliptical profile at the outer abutments.
 if(south ? (bay< -1. || bay>2.) : (bay<0. || bay>5.)) return base;
 float x=station-(bay+.5)*pitch;
 float radius=south?4.963:8.794;
 // First two terms of the elliptic arc length, measured from the crown.
 // Keep the extension at the springing finite on skew abutments.
 float theta=atan(x*(4.7/radius),max(.04,p.y-2.3));
 float arc=.5*(radius+4.7)*theta+.25*(radius-4.7)*sin(2.*theta);
 vec2 uv=vec2(along,arc);
 vec2 block=uv/vec2(.94,.39)+vec2(.0,.5);
 vec2 aa=max(vec2(.0001),fwidth(block));
 // Stagger the short joints only after measuring the continuous footprint.
 block.x+=.5*mod(floor(block.y),2.);
 float seam=max(stripeCoverage(block.x,.014,aa.x),stripeCoverage(block.y,.032,aa.y));
 vec2 edge=(.5-abs(fract(block)-.5))/aa;
 float resolved=1.-smoothstep(.19,.86,max(aa.x,aa.y));
 float grain=(noise21(floor(block)+bay*vec2(5.,29.))-.5)*
             smoothstep(0.,.77,min(edge.x,edge.y))*resolved;
 vec2 tile=uv+vec2(3.21,1.77)*bay;
 float pores=layer(tile*.41,1.).a-.67;
 float wash=layer(tile*vec2(.116,.17),1.).a-.67;
 float mouth=smoothstep(5.1,9.42,abs(along)+2.*wash);
 float stain=smoothstep(.055,.34,-wash-.16*pores-.078*grain);
 float finish=1.+.57*pores+.43*wash+.122*grain-.196*seam-(.084+.21*mouth)*stain;
 vec3 stone=base*vec3(.97,1.065,1.20)*(1.-.10*mouth);
 // A narrow diffuser under the crown, with the spill broader than
 // the source. Suppress the fitting entirely in unlit daylight views.
 if(lighting==2) {
    float strip=1.-smoothstep(8.67,9.68,abs(along));
    float spill=exp2(-.24*arc*arc)*(.91+.09*wash)*strip;
    stone+=vec3(.37,.267,.153)*spill;
    float lens=band(arc,.054,.5*aa.y*.39)*strip;
    stone=mix(stone,vec3(1.04,.82,.52),lens);
 }
 // Do not carry the strip onto the hidden underside of the deck or
 // the bottom faces of the projecting cutwaters that share this tag.
 float weight=(1.-smoothstep(82.,182.,dist))*smoothstep(2.31,3.54,p.y)*
              (1.-smoothstep(8.07,8.24,p.y))*(1.-smoothstep(9.96,10.05,abs(along)))*
              (1.-smoothstep(radius,radius+.13,abs(x)));
 return mix(base,stone*finish,weight);
}
// One material tag per triangle. See tools/paris_monuments.py. The regular
// city batches use the same byte for other purposes and bypass this path.
vec3 monumentFinish(vec3 rgb,vec3 p,vec3 n,vec3 ray,vec2 st,int tag,
                    float dist,float shadow,inout float gloss) {
 int group=(tag-1)/33;
 int site=tag-1-33*group;
 float close=1.-smoothstep(68.,233.,dist);
 vec2 grad=max(fwidth(st),vec2(.0001));
 float rim=1.-clamp(-dot(n,ray),0.,1.);
 if(group==1) {
    // De-lit roof detail is premultiplied about neutral. Ignore any
    // horizontal projection on a fascia or the underside of a bridge.
    if(site==25 && n.y<-.32 && dist<185.) return neufVault(rgb,p,dist);
    vec4 delta=texture(monumentMaps,vec3(st,float(site)));
    float cover=smoothstep(.22,.62,n.y);
    rgb*=1.+(delta.rgb*1.9921875-1.)*cover*.92;
    if(site==5 && abs(p.y-34.10)<.12 && n.y>.93) {
       // The flat Trocadéro esplanade has no usable ortho detail at drone height.
       vec2 q=mat2(.705593,.708617,-.708617,.705593)*(p.xz-vec2(-127.662,-616.82));
       vec2 grid=q/vec2(1.19,.79);
       vec2 aa=max(vec2(.001),fwidth(grid));
       float seam=max(stripeCoverage(grid.x,.012,aa.x),stripeCoverage(grid.y,.016,aa.y));
       float accent=max(stripeCoverage(grid.x*.125,.024,aa.x*.125),stripeCoverage(grid.y*.125,.024,aa.y*.125));
       float grit=layer(q*.37,1.).a-.67;
       float tone=(parisNoise(floor(grid))-.5)*(1.-smoothstep(.13,.5,max(aa.x,aa.y)));
       rgb*=vec3(.864,.826,.805)*(1.+close*(grit*.43+.061*tone-.30*seam-.119*accent));
       gloss=max(gloss,.053*close);
    }
    if(site==10||site==20||site==16) {
       vec2 grid=p.xz*vec2(.75,.59);
       vec2 aa=fwidth(grid);
       float bar=max(stripeCoverage(grid.x,.054,aa.x),stripeCoverage(grid.y,.047,aa.y));
       rgb*=1.-bar*.46*cover*close;
    }
 } else if(group==2) {
    // Glazing bars are evaluated in the local plane. Abandon them smoothly
    // when the camera can no longer resolve even one complete bay.
    vec2 spacing=site==32?vec2(1.46,3.54):site==0?vec2(1.60,3.2):
                 site==16?vec2(.70,1.3):site==3?vec2(1.44,2.1):vec2(.57,.91);
    vec2 uv=st/spacing, aa=grad/spacing;
    float bars=max(stripeCoverage(uv.x,.044,aa.x),stripeCoverage(uv.y,.048,aa.y));
    float resolve=1.-smoothstep(.15,.83,max(aa.x,aa.y));
    float panes=parisNoise(floor(uv))-.5;
    float dark=(site==17||site==1||site==26)?.49:site==32?.68:.88;
    rgb*=dark*(1.+resolve*(.20*panes-.53*bars));
    gloss*=.66*resolve*(1.-bars*.72);
    if(lighting==2 && (site==32||site==3||site==6||site==0)){
       float office=smoothstep(.78,.89,parisNoise(floor(uv*vec2(.45,1.))));
       rgb+=vec3(.45,.288,.139)*office*(1.-bars)*resolve;
    }
 } else if(group==3 || group==4) {
    float patina=layer(st*.29,1.).a-.67;
    float oxide=layer(st*.115,0.).a-.31;
    vec3 shine=group==4?vec3(.63,.39,.11):vec3(.21,.22,.21);
    float spec=pow(max(0.,dot(reflect(ray,n),solar)),group==4?62.:37.)*shadow;
    rgb*=1.+close*(patina*.89+oxide*.54);
    rgb+=shine*(spec*.84+rim*rim*.155);
    if(group==4&&lighting==2)rgb+=vec3(.175,.099,.022);
    if(site==13&&group==4){
       // Engraved bands between the gilded ribs on the Dôme des Invalides.
       vec2 dome=p.xz-vec2(1657.61,215.43);
       float angle=(atan(dome.x,dome.y)+.08847)*1.90986;
       float cell=fract(angle+.5)-.5;
       float aa=clamp(length(fwidth(dome))/max(.05,length(dome))*1.91,.001,.7);
       float trim=band(abs(cell)-.15,.016,aa)+band(cell,.026,aa);
       float scale=stripeCoverage(p.y*1.41,.054,fwidth(p.y)*1.41);
       float belt=smoothstep(65.,66.,p.y)*(1.-smoothstep(82.,83.45,p.y));
       rgb*=1.+belt*close*(.19*trim-.28*scale-.14*abs(cell));
    }
 } else {
    // Project the bond along the plane of the actual wall. Width, wear
    // and tooling vary with stone and carved trim.
    float unit=group==5?.36:site==26?.32:site==8?.67:site>=21?.55:.49;
    vec2 block=st/vec2(unit*2.15,unit);
    vec2 aa=grad/vec2(unit*2.15,unit);
    block.x+=.5*mod(floor(block.y),2.);
    float seam=max(stripeCoverage(block.x,.012,aa.x),stripeCoverage(block.y,.028,aa.y));
    float wear=layer(st*vec2(.34,.062),0.).a-.31;
    float pores=layer(st*.45,1.).a-.67;
    // A block edge can still be well resolved along the wall, yet
    // narrower than a pixel across it. Fade the per-block tint at both
    // ends of each course to avoid a hard switch during slow orbits.
    vec2 within=.5-abs(fract(block)-.5);
    float weight=smoothstep(.0,.68,min(within.x/aa.x,within.y/aa.y));
    float grain=(parisNoise(floor(block))-.5)*weight;
    float resolve=1.-smoothstep(.24,1.,max(aa.x,aa.y));
    float wet=1.-smoothstep(.55,1.74,p.y+.8*wear);
    // Registered stone already contains joints on the faces of the Arc.
    if(tag==9 && abs(n.y)<.52) {
       rgb*=1.+close*(.18*pores+.38*wear);
       if(dist>165. && dist<870.) rgb*=arcBacking(p,dist);
    } else rgb*=1.+close*(.75*pores+.57*wear+resolve*(grain*.102-.28*seam));
    rgb*=mix(vec3(1.),vec3(.52,.61,.52),wet);
    if(site==8 && p.y>51.5 && p.y<62.6 && n.y<-.05) {
       vec2 q=p.xz-vec2(392.22,-1881.311);
       vec2 arch=vec2(dot(q,vec2(.43620,-.89985)),dot(q,vec2(.89985,.43620)));
       float theta=atan(arch.x,p.y-52.9);
       // Coffers follow the curved intrados. Leave the stone edge visible.
       vec2 coffer=vec2(theta*6.0479,arch.y*.63636);
       vec2 f=fwidth(coffer);
       vec2 b=fract(coffer+.5)-.5;
       float d=max(abs(b.x),abs(b.y));
       float a=clamp(max(f.x,f.y),.004,.32);
       float border=band(d-.397,.043,a);
       float petals=.21+.05*cos(8.*atan(b.y,b.x));
       float leaf=band(length(b)-petals,.055,a);
       float shade=1.-smoothstep(.255-a,.358+a,d);
       float trim=(1.-smoothstep(10.3,11.,abs(arch.y)))*(1.-smoothstep(8.7,9.3,abs(arch.x)));
       rgb*=1.+trim*close*(.23*border-.43*shade+.29*leaf)*(1.-smoothstep(.07,.31,a));
    }
    if(lighting==2)rgb+=vec3(.21,.117,.052)*(.4+.6*abs(1.-n.y))*
          (.54+.46*cos(dot(p.xz,vec2(.59,.43))))*(1.-smoothstep(50.,110.,p.y));
 }
 if(site==17 && dist<178.) rgb=westPortal(rgb,p,n,group,dist);
 return rgb;
}
uniform sampler2DShadow closeShade;
uniform mat4 closeVP;
uniform float time;
// UVs are fitted to each surveyed wall. Integrate both families of mullions
// independently so a receding row of windows never turns into a sky mirror.
vec3 parisTower(vec2 st,int style,vec3 tint,vec3 pos,vec3 view,vec3 n,vec3 light,
                float shadow,float dist,out float gloss) {
 if(style==172) { st/=vec2(1.8,3.2); style=0; } // 0.11.0 archive
 vec2 size=vec2(.80,.57);
 vec3 panel=mix(vec3(.74,.714,.651),tint,.29);
 vec3 filterColor=vec3(.62,.79,.87);
 float paneWeight=.24;
 if(style==1) { // concrete piers and recessed window rows
   size=vec2(.71,.71); panel=vec3(.713,.697,.657);
 }else if(style==2) {
   size=vec2(.914,.67); panel=vec3(.183,.209,.229);
   filterColor=vec3(.62,.72,.735);
 }else if(style==3) { // Nikko: red aluminium panels and rounded black reveals
   size=vec2(.688,.584); panel=vec3(.765,.091,.064);
   filterColor=vec3(.57,.631,.692);
   paneWeight=.16;
 }else if(style==4) { // Totem: staggered groups of bronze panes
   size=vec2(.925,.807); panel=vec3(.269,.233,.195);
   filterColor=vec3(.966,.789,.59);
 }else if(style==5) { // Cristal
   size=vec2(.94,.858); panel=vec3(.151,.326,.383);
   filterColor=vec3(.37,.742,.851);
   paneWeight=.36;
 }else if(style==6) { // Perspective: white balcony fronts
   size=vec2(.91,.646); panel=vec3(.849,.836,.781);
 }else if(style==7) { // fritted glass of the shopping centre
   size=vec2(.952,.945); panel=vec3(.68,.763,.751);
   filterColor=vec3(.67,.896,.969);
 }else if(style==8) { // deck
   size=vec2(.848,.55); panel=vec3(.552,.546,.509);
 }else if(style==9) {
   size=vec2(.633,.643); panel=vec3(.824,.73,.583);
 }
 vec2 footprint=max(fwidth(st),vec2(.0001));
 vec2 p=fract(st)-.5;
 float pixel=max(footprint.x,footprint.y);
 float detail=1.-smoothstep(.18,.86,pixel);
 vec2 seed=floor(tint.rb*123.)+floor(n.xz*4.);
 float room=parisNoise(floor(st)+seed);
 float storey=parisNoise(vec2(floor(st.y),seed.x));
 float pane=stripeCoverage(st.x-.5,size.x,footprint.x)*stripeCoverage(st.y-.5,size.y,footprint.y);
 float reveal=0.;
 if(style==3) {
    vec2 k=abs(p)-size*.5+.108;
    float sd=length(max(k,vec2(0)))+min(max(k.x,k.y),0.)-.108;
    float aa=max(.001,pixel*.55);
    pane=mix(pane,1.-smoothstep(-aa,aa,sd),detail);
    reveal=band(sd-.016,.028,aa)*detail;
 }
 float seam=max(stripeCoverage(st.y,.037,footprint.y),stripeCoverage(st.x,.021,footprint.x));
 float sill=stripeCoverage(st.y+.5*size.y,.058,footprint.y);
 float recess=stripeCoverage(st.y-.5*size.y,.114,footprint.y);
 panel*=1.-.43*seam-.25*recess+.19*sill;
 if(parisDetail==1 && dist<160.) {
    vec2 s=vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y);
    float grit=layer(s*.27,0.).a-.31;
    panel*=1.+.47*grit*(1.-smoothstep(80.,160.,dist));
 }
 vec3 ray=reflect(view,n);
 float sky=smoothstep(-.075,.38,ray.y);
 float edge=pow(1.-clamp(-dot(view,n),0.,1.),3.);
 float daylight=lighting==2?.29:1.;
 vec3 reflected=mix(vec3(.106,.144,.182)*daylight,min(atmosphere(ray),vec3(.98)),.24+.76*sky);
 float curtain=detail*smoothstep(.43,.88,room)*(1.-smoothstep(.018,.064,abs(p.x)-.27));
 float shade=detail*step(.61,room)*smoothstep(.31-room*.52,.39-room*.52,p.y);
 vec3 interior=vec3(.081,.099,.12)*daylight;
 interior+=light*(curtain*.066+shade*.23)*vec3(.97,.89,.76);
 vec3 glass=mix(interior,filterColor*reflected,paneWeight+.218*edge+.065*sky);
 glass*=1.+detail*(room-.5)*.51-.22*recess;
 if(lighting==1)glass+=vec3(.529,.326,.188)*pow(max(0.,dot(ray,solar)),143.)*shadow;
 if(lighting==2) {
    float on=step(style==7?.46:.721,room);
    vec3 lamp=mix(vec3(.96,.55,.219),vec3(.53,.711,.884),smoothstep(.61,.97,storey));
    glass+=lamp*mix(.113,on*(.56-.27*shade-.19*curtain),detail);
 }
 float mullion=stripeCoverage(st.x-.5,.031,footprint.x);
 if(style!=3 && style!=5 && style!=7)glass*=1.-.53*mullion;
 if(style==4) {
    vec2 group=st/vec2(4.,2.);
    float row=stripeCoverage(group.y,.087,footprint.y*.5);
    float offset=.5*mod(floor(group.y),2.);
    float pier=stripeCoverage(group.x+offset,.063,footprint.x*.25);
    float joint=max(row,mix(.063,pier,detail));
    panel=mix(panel,vec3(.722,.68,.614),joint);
    pane*=1.-joint;
    glass*=.89+.19*mix(.5,parisNoise(floor(group+vec2(offset,0.))),detail);
 }
 if(style==7) {
    float vertical=stripeCoverage(st.x*5.,.31,footprint.x*5.);
    float silk=.38+.21*vertical+.077*cos(pos.y*1.41);
    glass=mix(glass,vec3(.662,.746,.742)*light,silk*smoothstep(.72,1.3,st.y));
 }
 vec3 wall=panel*light;
 if(style==6 || style==1) {
    float balcony=stripeCoverage(st.y-.075,.147,footprint.y);
    wall*=1.+.19*balcony-.43*stripeCoverage(st.y+.086,.085,footprint.y);
    glass*=.78;
 }
 vec3 result=mix(wall,glass,pane);
 result=mix(result,vec3(.041,.045,.052)*light,reveal);
 gloss=pane*(1.-reveal)*(.082+.156*edge)*detail*(1.-smoothstep(55.,143.,dist));
 return result;
}

// Charlemagne ball-stop net. Integrate wire area over the pixel footprint
// so the grid fades into a light haze during oblique FPV passes.
float netCoverage(vec2 cells,float dist) {
 vec2 footprint=fwidth(cells);
 float a=stripeCoverage(cells.x,.047,footprint.x);
 float b=stripeCoverage(cells.y,.047,footprint.y);
 return (a+b-a*b)*(1.-smoothstep(74.,132.,dist));
}
float ironCoverage(vec2 st,float dist) {
 vec2 dx=max(fwidth(st),vec2(.0001));
 float y=abs(st.y-.5);
 float post=stripeCoverage(st.x*5.7-.5,.176,dx.x*5.7);
 float rail=max(band(y-.187,.017,.54*dx.y),smoothstep(.449-.5*dx.y,.449+.5*dx.y,y));
 vec2 cell=vec2(fract(st.x*2.85)-.5,(st.y-.54)*2.65);
 float curve=band(length(cell)-.37,.041,1.43*max(dx.x,dx.y));
 // Average coverage of the scrolls when the motif becomes subpixel.
 curve=mix(curve,.071, smoothstep(.081,.32,max(dx.x,dx.y)));
 float opacity=1.-(1.-post)*(1.-rail)*(1.-curve);
 return opacity*(1.-smoothstep(235.,347.,dist));
}

// Continuous, mip-independent noise for the mist and aerated water. Limit
// high frequencies to pixels large enough to resolve them.
float mistNoise(vec2 p) {
 vec2 i=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(noise21(i),noise21(i+vec2(1,0)),f.x),
            mix(noise21(i+vec2(0,1)),noise21(i+vec2(1)),f.x),f.y);
}
// The fountain surfaces sit at several heights above the river. Use local wave
// normals for the sky, keeping screen-space geometry reflections in the main pass.
vec3 poolSurface(vec3 p,vec3 d,vec2 impact,int tag,float dist,float shade,out float gloss) {
 vec2 q=p.xz;
 float width=max(length(dFdx(q)),length(dFdy(q)));
 float small=1.-smoothstep(.06,.42,width);
 float wide=1.-smoothstep(.51,2.1,width);
 vec2 basin=q-vec2(-127.66195,-616.82026);
 vec2 axis=vec2(dot(basin,vec2(.70559337,-.70861696)),dot(basin,vec2(.70861696,.70559337)));
 float swell=mistNoise(q*.78-time*vec2(.12,.25));
 vec2 flow=vec2(sin(dot(q,vec2(2.41,1.72))+time*2.06+5.*swell),
                cos(dot(q,vec2(-1.04,3.8))+time*2.83+4.*swell));
 vec2 wave=.024*wide*flow;
 if(materialPass==1 && small>.001) {
   wave+=.16*small*slope(q*.47+vec2(.022,-.078)*time,2.);
   wave+=.13*small*slope(q.yx*.88+vec2(.045,.033)*time,0.);
 }
 vec3 n=normalize(vec3(wave.x,1.,wave.y));
 vec3 ray=reflect(d,n);
 float edge=pow(1.-clamp(-dot(d,n),0.,1.),4.);
 float ripple=dot(wave,vec2(.7,.5));
 float sparkle=pow(max(0.,dot(ray,solar)),86.)*shade;
 vec3 tint=lighting==2?vec3(.024,.121,.156):vec3(.071,.33,.324)*(.68+.32*shade);
 if(lighting!=2 && (tag==2 || tag==3)){
    vec3 floorColour=p.x<3000.?vec3(.246,.364,.326):vec3(.146,.331,.313);
    if(p.z>1070.) floorColour=vec3(.218,.306,.183); // Grand bassin, Luxembourg
    tint=floorColour*(.71+.29*shade);
 }
 vec3 water=mix(tint*(1.+ripple),atmosphere(ray),.14+.62*edge);
 if(tag==4) {
    // The port is above Seine level. Project the reflected ray onto the
    // glazed line 1 viaduct locally, without another scene rendering pass.
    mat2 local=mat2(.95533649,-.29552021,.29552021,.95533649);
    vec2 uv=local*(q-vec2(5808.974,456.467)), look=local*ray.xz;
    float side=uv.y>141.11?1.:-1.;
    float depth=side>0.?141.11:125.63;
    float travel=max(0.,side*(uv.y-depth))/max(.001,-side*look.y);
    float u=uv.x+look.x*travel, y=2.598+ray.y*travel;
    float occlusion=(1.-smoothstep(11.45,12.25,y))*(1.-smoothstep(33.,36.,abs(u)))*
        smoothstep(.015,.16,-side*look.y)*(1.-smoothstep(79.,145.,travel));
    float tunnel=(1.-smoothstep(5.3,6.3,abs(u-.76)))*(1.-smoothstep(6.53,7.14,y));
    float glazing=smoothstep(8.48,8.94,y)*(1.-smoothstep(10.98,11.67,y));
    float uprights=smoothstep(.33,.48,abs(fract(u*.478)-.5));
    vec3 stone=lighting==2?vec3(.11,.105,.085):vec3(.42,.358,.282);
    vec3 windows=lighting==2?vec3(.84,.59,.22):vec3(.36,.455,.472);
    vec3 bridge=mix(stone,windows,glazing*(1.-uprights))*(1.-tunnel*.9);
    float roof=1.-smoothstep(7.5,9.,abs(uv.y-133.36));
    vec3 sky=mix(atmosphere(ray),bridge,occlusion);
    vec3 basin=lighting==2?vec3(.013,.05,.058):vec3(.078,.209,.18)*(.69+.32*shade);
    water=mix(basin*(1.+ripple+.28*(swell-.5)),sky,.165+.49*edge+.09*occlusion);
    water*=1.-.78*roof;
    water+=vec3(.77,.57,.36)*sparkle*(1.-roof);
 } else if(lighting==2) {
   float pool=pow(.5+.5*cos(axis.y*.76+wave.y*4.),3.);
   water+=vec3(.09,.31,.38)*pool*(.48+.52*wide);
 } else water+=vec3(.77,.57,.36)*sparkle;
 float froth=0.;
 if(tag==2 || (tag==1 && p.x>4490. && p.x<4550.)) {
    // The shortest jet-to-pixel vector is baked in metres.
    // Fade by projected width instead of switching on a distance boundary.
    float radius=length(impact);
    float foam=mix(.5,mistNoise(q*8.4+flow*.78-time*.51),small);
    float radial=radius+.092*swell+.07*foam;
    froth=(1.-smoothstep(.15,.55,radial))*(.33+.63*foam);
    float wavelet=.5+.5*cos(24.*radial-7.3*time);
    froth+=.19*pow(wavelet,3.)*small*(1.-smoothstep(.28,1.56,radius));
    water*=vec3(.87,.86,.92);
    water=mix(water,lighting==2?vec3(.48,.79,.92):vec3(.82,.93,.95),froth);
 } else if(abs(axis.x)<21. && axis.y>140. && axis.y<243.) {
    // Both rows of vertical jets and the five groups of four 50 m throws.
    float u=abs(axis.x);
    vec2 sep=vec2(15.8,79./27.);
    vec2 dv=(axis.y-156.)-sep*clamp(round((axis.y-156.)/sep),vec2(0),vec2(5,27));
    float r=min(length(vec2(u-8.35,dv.x)),length(vec2(u-10.58,dv.y))*1.6);
    float group=u-4.45*min(2.,round(u/4.45));
    float splash=length(vec2(max(0.,abs(group)-1.21),axis.y-184.));
    r=min(r,splash*.57);
    float foam=mix(.5,mistNoise(q*4.8+flow*.47-time*.31),small);
    float spread=r+.32*swell+.38*foam;
    froth=(1.-smoothstep(.48,1.64,spread))*(.21+.53*foam);
    froth+=.11*(1.-smoothstep(1.,3.,r))*small*(.5+.5*cos(17.*spread-6.*time));
    water=mix(water,lighting==2?vec3(.397,.79,.92):vec3(.77,.9,.91),froth);
 }
 gloss=(.11+.28*edge)*(1.-smoothstep(56.,153.,dist))*(1.-froth);
 return water;
}

// Non-solid jets are rendered over opaque stone and water. Fade the foam detail
// according to its projected size. All animation is continuous in simulation time.
vec4 fountainSpray(vec2 st,vec3 pos,vec3 dir,vec3 normal,float dist,int kind,float shadow) {
 float age=clamp(st.y,0.,1.);
 float vertical=kind==1?0.:1.;
 float rate=kind==1?8.:kind==4?5.:3.5;
 float phase=age*rate-time*(kind==1?2.36:3.1);
 float width=max(fwidth(st.y)*rate,1.7*fwidth(st.x));
 float stripe=sin(6.28318*(phase+.23*sin(12.566*st.x+age*7.)));
 float fine=1.-smoothstep(.035,.22,width);
 float pulse=(.096*stripe+.052*cos(phase*14.+st.x*18.85))*fine;
 float radial=abs(dot(dir,normal));
 vec2 local=pos.xz-vec2(-127.66195,-616.82026);
 float salt=floor(dot(local,vec2(.70559337,-.70861696))*1.25+.5);
 if(kind==2||kind==3)salt=floor(dot(local,vec2(.70861696,.70559337))*.38);
 // World position avoids the seam between the first and last side of a jet.
 vec2 field=vec2(dot(pos.xz,vec2(4.5,-4.48))+salt*2.7,phase*1.72+salt);
 float breaks=mistNoise(field);
 float fineMist=mix(.5,mistNoise(field*3.3+phase*.49),fine);
 float foam=smoothstep(.22,.96,age);
 vec3 fill=lighting==2?vec3(.38,.72,.95):mix(vec3(.58,.705,.77),vec3(.92,.958,.947),shadow);
 float back=pow(max(dot(dir,solar),0.),6.);
 fill+=(lighting==2?vec3(.29,.194,.073)*(.75+.25*cos(pos.x*1.38+pos.z*.44)):
                      vec3(.344,.201,.081)*back);
 float density=(kind==4?.47:mix(.59,.245,foam))*(.16+.84*radial);
 if(kind!=4)density*=1.-vertical*.95*smoothstep(.58,1.,age);
 float textureWeight=(1.-smoothstep(.15,.55,width))*(.44+.56*foam);
 density*=mix(1.,smoothstep(.10,.86,breaks*.68+fineMist*.32)*1.68,textureWeight);
 if(kind==1)density*=.84+.16*smoothstep(.86,1.,age);
 float fade=1.-smoothstep(260.,360.,dist);
 return vec4(fill*(1.+pulse),fade*density*(1.+pulse));
}


float streetShadow(float wide,vec3 p,vec3 n,float dist) {
 // The 96 m half-width can move up to 24 m before the cache refreshes.
 // Finish the blend inside both footprints so recentering cannot reveal a seam.
 if(dist>=71.)return wide;
 float weight=1.-smoothstep(49.,71.,dist);
 // Orthographic closeVP covers 192 m in XY and depths from 1 to 1600 m.
 // Project the receiver plane into the light frame. Each comparison then
 // follows the slope instead of pushing all contacts away from the caster.
 float texel=1./float(textureSize(closeShade,0).x);
 float facing=dot(n,solar);
 vec3 toward=facing<0.?-n:n;
 vec3 axis=mat3(closeVP)*toward;
 vec2 lateral=axis.xy*96.;
 float bias=.010+192.*texel*min(abs(lateral.x),abs(lateral.y));
 vec3 q=((closeVP*vec4(p,1.)).xyz+axis*bias)*.5+.5;
 q.z-=.014/1599.;
 vec2 slope=lateral*(192./1599.)/max(.18,abs(facing));
 // Four bilinear comparisons in a fixed, rotated pattern. Broaden the
 // filter continuously with range, independently of camera roll and time.
 vec2 u=vec2(.64,.24)*texel*(1.+.45*smoothstep(9.,52.,dist));
 vec2 v=vec2(-u.y,u.x);
 vec3 a=vec3(u,dot(u,slope)),b=vec3(v,dot(v,slope));
 float local=(texture(closeShade,q+a)+texture(closeShade,q-a)+
              texture(closeShade,q+b)+texture(closeShade,q-b))*.25;
 return mix(wide,local,weight);
}
// The source elevations were taken in diffuse and direct light. Bring both
// to the same stone white point locally without baking a fixed sky into glass.
vec3 surveyedWall(vec2 coord,float layerIndex,vec3 pos,vec3 view,vec3 n,
                  vec3 light,float shadow,float dist,out float gloss){
 vec3 uvw=vec3(coord,layerIndex);
 // At grazing angles a pixel sweeps across several balcony bars. A
 // gradual mip bias suppresses their aliasing without softening a frontal
 // inspection of the same elevation. Apply it to the glass mask as well.
 float grazing=smoothstep(.55,.93,1.-abs(dot(view,n)));
 float bias=.12+.48*grazing;
 vec3 albedo=texture(IK_FACADE_PHOTOS,uvw,bias).rgb;
 vec3 meanColor=textureLod(IK_FACADE_PHOTOS,uvw,10.).rgb;
 // Use a wider, anisotropic footprint for the *classification* only.
 // A single iron bar must not flip the reflection of a whole window.
 vec3 diffuse=texture(IK_FACADE_PHOTOS,uvw,1.+bias).rgb;
 // On the arcades the photograph also contains the two railings. Keep
 // its broad tones behind the new geometry, then return to the original
 // exposure when the fine bars give way to the distant photograph.
 if(pos.x<3300. && dist<67.) {
   float rail=max(1.-smoothstep(.143,.205,coord.y),smoothstep(.827,.887,coord.y));
   float fade=rail*(1.-smoothstep(37.,67.,dist));
   vec3 backing=textureLod(IK_FACADE_PHOTOS,uvw,4.2).rgb;
   albedo=mix(albedo,backing,.91*fade);
   diffuse=mix(diffuse,backing,fade);
 }
 vec3 pane=mix(albedo,diffuse,.71);
 float luma=dot(pane,vec3(.26,.64,.1));
 float level=dot(meanColor,vec3(.26,.64,.1));
 float exposure=clamp(.524/max(.21,level),.74,1.32);
 // Dampen the colour cast between panoramas without bleaching local stone.
 vec3 balance=clamp(vec3(level)/max(meanColor,vec3(.18)),vec3(.82),vec3(1.18));
 vec3 stone=albedo*exposure*mix(vec3(1.),balance,.32)*light;
 // Reflections are restricted to relatively dark, neutral or blue panes.
 // A low frequency mask excludes most isolated iron bars and mortar joints.
 float glass=smoothstep(-.044,.035,pane.b-pane.r)*
    smoothstep(.1,.24,luma)*(1.-smoothstep(.36,.60,luma));
#ifdef IK_RIVOLI
 if(dist<55.)stone=rvElevation(stone,pos,n,glass,dist);
#endif
 float reflection=pow(1.-clamp(-dot(view,n),0.,1.),3.);
 vec3 ray=reflect(view,n);
 float sky=smoothstep(.02,.4,ray.y);
 vec2 bay=vec2(dot(pos.xz,vec2(n.z,-n.x))/3.65,pos.y/4.5);
 vec2 footprint=fwidth(bay);
 float near=(1.-smoothstep(95.,360.,dist))*
            (1.-smoothstep(.15,.83,max(footprint.x,footprint.y)));
 gloss=glass*near*(.18+.48*reflection);
 if(dist<360.) {
   float sparkle=pow(max(0.,dot(ray,solar)),174.)*shadow;
   // The photographed pane already contains a reflection. Replace part
   // of it with the moving sky, keeping the ironwork and curtains visible.
   float reflectance=near*glass*(.12+.31*reflection)*(.28+.72*sky);
   stone=mix(stone,atmosphere(ray),reflectance);
   stone+=near*glass*vec3(.97,.67,.34)*sparkle*.47;
   if(lighting==2){
      float shade=parisNoise(floor(bay));
      float balcony=1.;
      if(pos.x<3300.) {
         float y=coord.y;
         balcony=smoothstep(.108,.204,y)*(1.-smoothstep(.77,.902,y))*
            smoothstep(.015,.071,abs(y-.491));
      }
      stone+=vec3(1.,.559,.215)*glass*smoothstep(.53,.76,shade)*.71*balcony*near;
   }
 }
 return stone;
}
#endif

// The road raster gives two carriageways. Reconstruct the lower edge of
// the colonnade, joints and lane separators in its own continuous metre frame.
vec3 rivoliStreet(vec3 original,vec2 p,float dist,inout float gloss) {
 vec2 delta=p-vec2(2911.326,-841.765);
 vec2 s=vec2(dot(delta,vec2(.893963,.44814)),dot(delta,vec2(.44814,-.893963)));
 vec2 footprint=max(fwidth(s),vec2(.001));
 float fade=1.-smoothstep(318.,409.,dist);
 // Pale compacted gravel between the two tree lines. The summer
 // orthophoto includes temporary pavilions that are absent in the mesh.
 if(s.y< -16. && s.y> -54. && s.x> -406. && s.x< 273.) {
   float reach=smoothstep(-406.,-371.,s.x)*(1.-smoothstep(205.,273.,s.x));
   float promenade=smoothstep(-52.,-44.,s.y)*(1.-smoothstep(-24.,-17.,s.y));
   float stone=layer(s*.93,1.).a-.67;
   float wear=layer(s*.124,0.).a-.31;
   float sand=.952+.85*stone+.54*wear;
   vec3 gravel=vec3(.69,.627,.526)*sand;
   vec3 path=mix(original,gravel*parisPavingTint(gravel),.91);
   original=mix(original,path,reach*promenade*fade);
 }
 float mask=smoothstep(-446.,-418.,s.x)*(1.-smoothstep(363.,406.,s.x))*
            smoothstep(-18.,-13.,s.y)*(1.-smoothstep(9.5,11.,s.y))*fade;
 if(mask<.001)return original;
 float aa=clamp(.62*footprint.y,.01,1.8);
 float near=1.-smoothstep(84.,198.,dist);
 float grain=layer(s*.54,1.).a-.67;
 float patina=layer(s*.123,1.).a-.67;
 float grit=layer(s*.52,0.).a-.31;
 float wet=layer(s*.074,0.).a-.31;
 vec2 tiles=s-vec2(0.,2.);
 tiles.x+=mod(floor(tiles.y/.64),2.)*.47;
 float join=max(stripeCoverage(tiles.x/.94,.019,footprint.x/.94),
                stripeCoverage(tiles.y/.64,.028,footprint.y/.64));
 float stone=parisNoise(floor(tiles/vec2(.94,.64)))-.5;
 vec3 pavement=vec3(.516,.493,.456)*(1.+near*(grain+patina*.64+stone*.064-.33*join));
 float covered=smoothstep(5.85,7.3,s.y);
 pavement*=1.-.19*covered-.27*smoothstep(8.65,9.42,s.y);
 // Honed flagstones in the gallery, with a darker double border and wear
 // along the walking line. Distances are in the frame of the real street.
 float border=abs(s.y-7.91);
 float inlay=band(border-.97,.073,aa)+band(border-.825,.016,aa);
 pavement*=1.+near*(.12*covered*exp(-2.*border*border)-.41*inlay);
 // Paris PVP, in the same frame as the arcades. The two carriageways
 // converge slightly towards the Louvre. The garden kerb moves by 66 cm.
 float kerb=4.59;
 float garden=-11.91+.00089*s.x;
 float divider=garden+4.09;
 pavement+=(.108-.044*parisDryStone())*band(s.y-kerb-.15,.15,aa);
 pavement*=1.-.37*band(s.y-kerb-.025,.034,aa);
 vec3 road=vec3(.257,.26,.267)*(1.+near*(grit+wet*.63+patina*.57));
 // Centres of paired PVP pedestrian polygons, not the junction centres.
 vec4 west=abs(s.x-vec4(-356.16,-274.58,-165.35,-7.30));
 vec4 east=abs(s.x-vec4(60.56,142.0,188.78,236.43));
 vec4 pairs=min(west,east);
 vec2 closest=min(pairs.xy,pairs.zw);
 float crossing=min(min(closest.x,closest.y),abs(s.x-360.5));
 vec4 gaps=abs(s.x-vec4(-362.9,-283.6,-179.,-14.9))-vec4(3.9,5.1,10.6,4.2);
 gaps=min(gaps,abs(s.x-vec4(51.7,145.5,220.3,350.9))-vec4(3.8,5.2,9.5,7.2));
 vec2 side=min(gaps.xy,gaps.zw);
 float street=1.-smoothstep(-.4,.95,min(side.x,side.y));
 float dash=stripeCoverage(s.x/6.,.285,footprint.x/6.);
 float island=band(s.y-divider,.17,aa)*(1.-street)*smoothstep(3.,4.,crossing);
 float marks=dash*band(s.y+1.54-.00047*s.x,.08,aa)+
             band(s.y-kerb+.32,.065,aa)+band(s.y-garden-.25,.065,aa);
 float split=1.-band(s.y-divider,.99,aa);
 float zebra=band(crossing,3.,.61*footprint.x)*stripeCoverage(s.y-garden-.48,.49,footprint.y)*split;
 float paint=marks*(1.-street)*smoothstep(3.,3.45,crossing)+zebra;
 road=mix(road,vec3(.781,.765,.69)*(1.+grit+wet),min(1.,paint)*.87);
 if(dist<75.) streetFinish(road,pavement,min(kerb-s.y,s.y-garden),aa,grit,grain,
                           wet,patina,min(1.,paint),dist,max(footprint.x,footprint.y));
#ifdef IK_RIVOLI
 if(dist<55. && s.y>kerb) {
   float weight=rvMask(s,dist)*(1.-street)*smoothstep(kerb,kerb+.36,s.y);
   rvPaving(pavement,s,tiles,footprint,weight,join,stone,inlay,border,covered);
 }
#endif
 pavement*=parisPavingTint(pavement);
 road=mix(road,pavement*.96,island);
 float puddle=smoothstep(-.032,.053,wet+.31*grit);
 float sheen=(lighting==2?.54:.042)*puddle*near;
 road*=1.-.27*sheen;
 float tar=(1.-smoothstep(kerb-aa,kerb+aa,s.y))*smoothstep(garden-aa,garden+aa,s.y);
 float polish=near*covered*(.061+.028*patina)*(1.-join);
 float wetGloss=sheen*(.54-.25*min(1.,paint))*(1.-smoothstep(.21,1.1,footprint.x));
 gloss=mix(gloss,(lighting==2?.033:.014)+tar*wetGloss+polish,mask);
 if(lighting==2){
    float pool=exp(-.39*abs(s.y-5.7))*(.77+.23*cos(1.72*s.x));
    pavement+=vec3(.63,.286,.067)*pool;
 }
 return mix(original,mix(pavement,road,tar),mask*(1.-street*smoothstep(kerb-.68,kerb+.86,s.y)));
}

// East-west courses on the Louvre and Petit-Pont retaining walls. The
// bevel and the wall share a single vertical projection even on a ramp
// whose normal crosses the horizontal or dominant-axis thresholds.
bool quayCourses(vec3 p) {
    if(p.x> -78. && p.x<346.) {
        vec2 d=p.xz-vec2(106.34782,-385.68108);
        float s=dot(d,vec2(.703092,.711099));
        return s> -36. && s<171. && abs(dot(d,vec2(.711099,-.703092)))<151.;
    }
    // Both sides of the short arm, and the south wall of Vert-Galant.
    // Avoid flipping from XY to ZY on every other survey triangle.
    if(p.x>3992. && p.x<4205. && abs(p.z-429.-.5*(p.x-4181.))<43.) return true;
    if(p.x>3625. && p.x<3724. && abs(p.z+16.-.8*(p.x-3700.))<15.) return true;
    if(p.x>3678. && p.x<3715.)
        return abs(p.z+188.-.32*(p.x-3690.))<6.5;
    if(p.x>4193. && p.x<4226. && abs(p.z-422.-.55*(p.x-4204.))<7.) return true;
    return p.x>4220. && p.x<4277. && abs(p.z-428.256-.714*(p.x-4210.))<3.6 && p.y<4.2;
}
vec2 quayUV(vec3 p) {
    // At Iéna the river runs diagonally. Use the same chainage as
    // the apron, so neither axis dominates when the normal rotates.
    if(p.x<346.) return vec2(dot(p.xz-vec2(106.34782,-385.68108),vec2(.711099,-.703092)),p.y);
    // Flat caps and short perpendicular returns are part of the survey
    // mesh. Do not collapse their second coordinate onto a vertical wall.
    // The geometric plane is constant over a triangle, unlike the blended
    // shading normals on the shoulders. Keep courses level across corners.
    vec3 plane=abs(cross(dFdx(p),dFdy(p)));
    if(plane.y>1.55*max(plane.x,plane.z)) {
        vec2 axis=p.x>3900.?vec2(.894427,.447214):vec2(.780869,.624695);
        return vec2(dot(p.xz,axis),dot(p.xz,vec2(-axis.y,axis.x)));
    }
    return vec2(plane.x>1.65*plane.z?p.z:p.x,p.y);
}
// Cut stone on the river walls only. Work in metres up to the last step:
// continuous derivatives for the staggered joints, mipmapped scan for
// the chips and streaks, no dependence on the camera or water animation.
vec3 quayStone(vec3 base,vec3 p,float dist) {
    vec2 uv=quayUV(p);
    vec2 fw=max(fwidth(uv),vec2(.0005));
    float pores=layer(uv*.327,1.).a-.67;
    float stain=layer(uv*vec2(.064,.091),1.).a-.67;
    float run=layer(uv*vec2(.092,.012),0.).a-.32;
    // Each course has its own pitch. Dampen the short joints as a pixel
    // starts to straddle two courses, preserving the long horizontal bed.
    float row=floor(uv.y/.436);
    float pitch=1.03+.29*noise21(vec2(row,3.8));
    vec2 scale=vec2(pitch,.436);
    vec2 tile=uv/scale;
    vec2 aa=fw/scale;
    tile.x+=.5*mod(row,2.);
    vec2 edge=(.5-abs(fract(tile)-.5))/aa;
    float resolved=1.-smoothstep(.20,.79,max(aa.x,aa.y));
    float tone=(noise21(floor(tile))-.5)*smoothstep(.0,.71,min(edge.x,edge.y))*resolved;
    float erosion=smoothstep(.04,.19,-pores-.53*stain);
    float width=.016+.017*erosion;
    float bed=stripeCoverage(tile.y,width/scale.y,aa.y);
    float end=stripeCoverage(tile.x,width/pitch,aa.x)*smoothstep(0.,.61,edge.y);
    float joint=max(bed,end);
    // A brighter worn upper arris, shadow immediately below the next
    // projecting stone. Both converge to the same mean at grazing angles.
    float lip=stripeCoverage(tile.y+.062,.069,aa.y)-stripeCoverage(tile.y-.062,.069,aa.y);
    float wash=smoothstep(.044,.193,-run-.54*stain);
    float stone=1.027+.76*pores+.51*stain+.138*tone-.34*joint-.094*lip-.131*wash;
    // Capillary wetting is wider than the green growth. Salt dries just
    // above it. The joint stays damp longer than the cut face.
    float rise=p.y+1.46*stain+.76*pores-.27*wash-.06*joint;
    float damp=1.-smoothstep(.18,1.42,rise);
    float moss=(1.-smoothstep(.28,.92,rise))*smoothstep(-.093,.083,-run-.69*pores+.04*joint);
    // Moss remains in shaded, damp mortar well above the water mark.
    float growth=joint*smoothstep(.03,.24,-stain-.52*pores+.12*wash);
    moss=max(moss,.78*growth*resolved);
    float salt=band(rise-1.09,.076,.085+.56*fw.y)*(1.-wash);
    vec3 tint=vec3(1.)+vec3(.04,.016,-.05)*tone+vec3(.079,.074,.054)*salt;
    tint*=mix(vec3(1.),vec3(.52,.564,.539),damp);
    tint*=mix(vec3(1.),vec3(.687,.818,.572),moss);
    return base*mix(vec3(1.),tint*max(.34,stone),1.-smoothstep(80.,220.,dist));
}
// Long courses of limestone follow the piers down to the wet line.
// Project downwards-facing vaults on the deck plane to avoid stretched joints.
vec3 limestone(vec3 base, vec3 pos, vec2 plane, float dist) {
 vec2 st = plane/vec2(1.07,.463);
 vec2 grad = fwidth(st);
 st.x+=mod(floor(st.y),2.)*.5;
 float grit=layer(plane*.327,1.).a-.67;
 float patina=layer(plane*.079,1.).a-.67;
 float speck=(parisNoise(floor(st))-.5)*(1.-smoothstep(.17,.75,max(grad.x,grad.y)));
 float seam=max(stripeCoverage(st.x,.018,grad.x),stripeCoverage(st.y,.042,grad.y));
 float grain=1.+.82*grit+.51*patina+.091*speck-.27*seam;
 float splash=1.-smoothstep(.06,.94,pos.y+grit*.64+patina);
 return base*mix(1.,grain,1.-smoothstep(66.,220.,dist))*mix(vec3(1.),vec3(.46,.51,.42),splash);
}
vec3 parisStone(vec3 base,vec3 p,vec3 n,float dist,bool bank) {
    vec2 axis=abs(n.x)>abs(n.z)?p.zy:p.xy;
    if(bank && quayCourses(p)) return quayStone(base,p,dist);
    vec2 plane=abs(n.y)>.69?p.xz:axis;
    return limestone(base,p,plane,dist);
}
vec3 parisStone(vec3 base,vec3 p,vec3 n,float dist) {
    return parisStone(base,p,n,dist,false);
}
// Rough painted iron. As the 3 cm uprights shrink, approach the
// integrated colour of the photographed stone behind the railing.
vec3 parisRailing(vec3 metal,vec3 light,vec3 view,float dist) {
 float grazing=1.-abs(dot(view.xz,vec2(-.44814,.89396)));
 float weight=smoothstep(7.,38.,dist*(1.+grazing));
 vec3 paint=metal*light+vec3(.02,.023,.026)*grazing*(lighting==2?.25:1.);
 return mix(paint,vec3(.395,.355,.304)*light,.82*weight);
}
vec3 parisGable(vec3 base,vec3 pos,vec3 n,float dist) {
 vec2 st=vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y);
 float weather=layer(st*.09,1.).a-.67;
 float runoff=layer(st*vec2(.14,.013),0.).a-.31;
 return parisStone(base,pos,n,dist)*(1.+(.68*weather+.39*runoff-.13)*(1.-smoothstep(100.,185.,dist)));
}
// Closed soffits and the dressed bases of the Rue de Rivoli colonnade.
// The mouldings are modelled; these small bevels disappear at grazing angles.
vec3 galleryStone(vec3 rgb,vec3 pos,vec3 n,float dist) {
 vec2 delta=pos.xz-vec2(2911.326,-841.765);
 vec2 p=vec2(dot(delta,vec2(.893963,.44814)),dot(delta,vec2(.44814,-.893963)));
 float weight=(1.-smoothstep(36.,85.,dist))*smoothstep(5.15,5.75,p.y)*
              (1.-smoothstep(9.43,9.8,p.y))*(1.-smoothstep(13.78,14.1,pos.y));
 if(weight<=.001 || p.x< -419. || p.x>346.)return rgb;
 float lift=smoothstep(6.46,7.15,pos.y);
#ifdef IK_RIVOLI
 // Retain a narrow contact line when the local sky field shades the base.
 lift=mix(lift,smoothstep(6.38,6.54,pos.y),localCoverage);
#endif
 vec3 finish=rgb*mix(vec3(.64,.613,.568),vec3(1.),lift);
 if(n.y<-.95 && pos.y>12.85){
    vec2 cell=vec2(p.x/1.82,(p.y-7.91)/2.46);
    vec2 footprint=fwidth(cell);
    vec2 edge=abs(fract(cell+.5)-.5);
    float radius=max(edge.x,edge.y);
    float aa=max(.0006,.67*max(footprint.x,footprint.y));
    float rim=band(radius-.41,.027,aa)+.56*band(radius-.34,.009,aa);
    float cut=band(radius-.373,.014,aa)+.51*band(radius-.458,.023,aa);
    float ao=smoothstep(.29,.50,radius);
    finish=mix(finish,vec3(.414,.348,.258)*(.75+.25*rgb),.36);
    finish*=1.+(.52*rim-.41*cut-.21*ao)*(1.-smoothstep(.17,.56,aa));
    if(lighting==2)finish*=vec3(1.,.75,.52);
 }
 return mix(rgb,finish,weight);
}
// The old orthophoto contains temporary structures. Fit the exterior paving
// to the octagon through the eight pavilions, before applying the road atlas.
vec2 concordeAxes(vec2 p) {
 return mat2(.89734,.44134,.44134,-.89734)*(p-vec2(2297.91,-941.40));
}
vec3 concordeGround(vec3 base,vec2 p,float dist) {
 vec2 s=concordeAxes(p), k=abs(s);
 float border=max(max(k.x-86.,k.y-122.),dot(k,vec2(.883,.469))-116.8);
 if(border>6.)return base;
 float aa=max(.012,.62*length(fwidth(s)));
 float grain=(layer(s*.12,1.).a-.67)*.57;
 float tile=slab(s,vec2(1.05,.65),.011,aa);
 float seam=slab(s,vec2(6.3,6.5),.084,aa);
 float detail=1.-smoothstep(69.,185.,dist);
 float shade=.976+grain-(.21*tile+.16*seam)*detail;
 shade-=.19*band(border+4.,.23,aa);
 vec3 stone=vec3(.596,.558,.496)*shade;
 return mix(base,stone*parisPavingTint(stone),
            (1.-smoothstep(-2.,6.,border))*(1.-smoothstep(345.,474.,dist)));
}
// The road atlas stops at the quays. Markings on the 20 m lane strip
// belong to the deck, never to the embankment or to the river below.
vec3 alexandreDeck(vec3 rgb,vec3 p,vec3 illumination,float dist,inout float gloss) {
    vec2 s=mat2(.996118,-.088029,.088029,.996118)*(p.xz-vec2(1740.044,-743.116));
    s.x+=.385-.00044*s.y;
    if(abs(s.x)>10.05 || abs(s.y-.89)>74.65 || p.y<6.35 || p.y>8.34)return rgb;
    float weight=(1.-smoothstep(58.,72.,abs(s.y-.89)))*(1.-smoothstep(93.,144.,dist));
    vec2 aa=max(vec2(.006),fwidth(s)*.59);
    float dash=band(mod(s.y+4.,8.)-4.,1.43,aa.y);
    float u=abs(s.x);
    float marks=max(band(u,.064,aa.x),band(u-8.713,.093,aa.x));
    marks=max(marks,dash*max(band(u-3.177,.074,aa.x),band(u-6.281,.074,aa.x)));
    float wear=band(abs(mod(u,3.126)-1.563)-.741,.179,aa.x);
    float textureGain=layer(s*.291,1.).a-.67;
    vec3 surface=rgb*vec3(1.087,1.015,.959)*(1.+.69*textureGain-.093*wear);
    gloss*=1.-.86*weight;
    return mix(rgb,mix(surface,illumination*vec3(.817,.786,.701),marks*.86),weight);
}
// Stone aprons at the two Grand-Cerf doors and the facing Bourg-l'Abbé.
// The inlaid gallery floor and Dussoubs setts have their own mesh IDs.
vec3 galleryAprons(vec3 base, vec2 p, float dist, inout float gloss) {
    vec2 d=p-vec2(4305.3,-867.5);
    bool west=p.x<4320., palestro=p.x>4470.;
    vec2 axis=west?vec2(.956,.294):palestro?vec2(.935,.354):vec2(.992,.125);
    vec2 v=west?d:p-(palestro?vec2(4489.8,-813.5):vec2(4430.2,-831.6));
    vec2 q=vec2(dot(v,axis),dot(v,vec2(-axis.y,axis.x)));
    float side=abs(q.x);
    float mask=west ? min(7.7-side,4.4-abs(q.y)) :
                      min(7.9-side,8.35-abs(q.y-2.5));
    float aa=max(.002,.56*length(fwidth(q)));
    float extent=smoothstep(.0,.68,mask);
    if(palestro) {
        extent=smoothstep(.0,.68,min(8.3+q.x,4.35-abs(q.y)))*smoothstep(1.98,2.14,-q.x);
    } else if(!west) {
        float kerb=abs(v.x+.155*min(v.y,0.)+.10*clamp(v.y,0.,5.)+.1254*max(0.,v.y-5.))*.992;
        extent*=smoothstep(2.68,2.85,kerb);
    }
    extent*=1.-smoothstep(155.,255.,dist);
    if(extent<=.001) return base;
    vec2 unit=west?vec2(.211,.137):vec2(.79,.48);
    vec2 uv=q;
    if(west) uv.x+=.5*unit.x*mod(floor(uv.y/unit.y),2.);
    float stone=parisNoise(floor(uv/unit))-.5;
    float fine=1.-smoothstep(.055,.185,aa);
    float seam=slab(uv,unit,west?.0035:.007,aa);
    vec3 neutral=west?vec3(.526,.490,.459):vec3(.54,.518,.489);
    vec3 pavement=neutral*(1.+.61*(layer(q*.65,1.).a-.69)+fine*(.114*stone-.29*seam));
    gloss*=1.-.94*extent;
    return mix(base,pavement*parisPavingTint(pavement),extent);
}

// Rue Rambuteau. Follow the actual two kerbs of Sébastopol and extend
// the pedestrian surface into Saint-Martin beside the Pompidou forecourt.
vec3 rambuteauPaving(vec3 base, vec3 point, float dist, inout float gloss) {
    if(point.y<6.65 || point.y>9.75 || point.x<3979. || point.x>4669. || dist>312.) return base;
    if(point.z< -701.) {
        if((abs(point.x-4308.)<10. && abs(point.z+867.)<7.) ||
           (abs(point.x-4486.)<7. && abs(point.z+815.)<7.) ||
           (abs(point.x-4430.)<10. && abs(point.z+829.)<11.))
            return galleryAprons(base,point.xz,dist,gloss);
        return base;
    }
    if(point.z> -420.) return base;
    vec2 p=point.xz-vec2(4296.80,-579.97);
    vec2 q=vec2(dot(p,vec2(.943858,.330350)),dot(p,vec2(-.330350,.943858)));
    float x=point.x;
    float offset=mix(-1.3,1.9,smoothstep(3993.,4054.,x))
                -5.9*smoothstep(4054.,4106.,x)+3.6*smoothstep(4106.,4159.,x);
    float y=q.y-offset;
    float across=abs(y);
    float endcap=min(q.x+332.,392.-q.x);
    vec2 bd=point.xz-vec2(4424.6,-535.3);
    float east=dot(bd,vec2(.934,.358))-4.5;
    float west=-dot(bd+vec2(5.8,2.1),vec2(.938,.347))-2.5;
    float crossing=max(east,west);
    float mask=(1.-smoothstep(6.10,7.62,across))*smoothstep(-.15,1.15,endcap);
    mask*=smoothstep(.28,.65,crossing);
    // Across the boulevard use the original asphalt and a worn, filtered
    // pedestrian crossing. Leave the gutter and both kerbs uncovered.
    float fade=1.-smoothstep(188.,312.,dist);
    if(crossing<0. && crossing> -8. && across<2.6) {
        vec2 stepUV=vec2(east+.04,y);
        vec2 span=max(fwidth(stepUV),vec2(.001));
        float bars=stripeCoverage(stepUV.x,.49,span.x)*band(y,1.95,span.y*.57);
        float ink=bars*smoothstep(.29,.50,-crossing)*fade;
        float wear=layer(q*.72,0.).a-.31;
        gloss*=1.-.74*ink;
        return mix(base,vec3(.807,.793,.736)*(.94+.47*wear),.85*ink);
    }
    if(x>4503. && x<4568. && point.z> -563. && point.z< -423.) {
        vec2 sm=point.xz-vec2(4533.4,-496.3);
        float south=sm.y;
        vec2 r=south<0. ? vec2(dot(sm,vec2(-.361,.933)),dot(sm,vec2(.933,.361))) :
                     vec2(dot(sm-vec2(-.7,6.),vec2(-.325,.946))+6.04,
                          dot(sm-vec2(-.7,6.),vec2(.946,.325)));
        float apron=(1.-smoothstep(3.92,5.04,abs(r.y))) *
                    smoothstep(-66.,-63.,r.x)*(1.-smoothstep(69.,71.,r.x));
        if(apron>0.) {
            mask=max(mask,apron);
            if(across>5.85) {
                q=r;
                y=r.y;
                across=abs(y);
            }
        }
    }
    mask*=fade;
    if(mask<=.001) return base;
    float aa=max(.002,.56*length(fwidth(q)));
    float fine=1.-smoothstep(.017,.115,aa);
    float body=1.-smoothstep(.065,.245,aa);
    vec2 course=vec2(.468,.236);
    vec2 uv=q;
    uv.x+=.234*mod(floor(uv.y/course.y),2.);
    float stone=parisNoise(floor(uv/course))-.5;
    float joint=slab(uv,course,.0068,aa);
    float grain=layer(q*.39,1.).a-.66;
    float shade=layer(q*.081,1.).a-.65;
    vec3 neutral=mix(vec3(.501,.489,.469),vec3(.554,.538,.502),smoothstep(2.4,2.85,across));
    vec3 paving=neutral*(1.+body*(stone*.166-.32*joint));
    float border=abs(across-2.67);
    float bandStone=band(border-.17,.17,aa);
    vec3 side=vec3(.461,.455,.442)*(1.-.33*slab(vec2(q.x,y),vec2(.83,80.),.009,aa)*body);
    paving=mix(paving,side,bandStone);
    float slots=band(across-2.67,.022,aa)+.74*band(across-3.015,.014,aa);
    paving*=1.+grain*.73+shade*.23-.31*slots*fine;
    gloss*=1.-.90*mask;
    return mix(base,paving*parisPavingTint(paving),mask);
}

// The smooth terrain normal on an ID 5 bevel is more upright than the
// adjoining wall normal. Give both the same small catchment for flakes,
// fading into the full weather overlay at the edge of the flat path.
float quaisWeight(float tag) {
    return smoothstep(.0,.68,tag*(255./192.));
}
float quaisExposure(float tag,float exposure) {
    return mix(exposure,min(exposure,.105),quaisWeight(tag));
}
// Match the adjacent ID 20 limestone on the sloping shoulders. Continue
// its vertical courses over the bevel instead of switching to horizontal
// UVs at each vertex-normal threshold. The saturated side shares the
// retaining wall's diffuse attenuation and the dry stone relief finish.
float quaisShoulder(inout vec3 c,vec3 p,vec3 n,float dist,float tag,inout float gloss) {
    float w=quaisWeight(tag);
    vec3 face=vec3(.575,.539,.478);
    bool aligned=quayCourses(p);
    if(materialPass==1 && dist<220.) face=parisStone(face,p,vec3(n.x,0.,n.z),dist,true);
    // Occluded strip at the concave foot of the wall. Use the surveyed
    // rise and elevation, not screen depth, so the strip stays put in FPV.
    float foot=smoothstep(.44,.80,n.y)*(1.-smoothstep(3.12,4.78,p.y));
    if(!aligned) face*=vec3(1.)-vec3(.189,.173,.154)*foot;
    gloss*=1.-w;
#ifdef IK_PBR
    if(dist<75. && options.y<.5)
        surfaceDetail=mix(surfaceDetail,layer((aligned?quayUV(p):p.xz)*vec2(.276,-.29),9.),w);
#endif
    c=mix(c,face,w);
    return w;
}

// At the head of the Petit-Pont ramp, the two stone returns share
// vertices with the walk. The interpolated walk normal can face away
// even on a front-facing stone triangle. Ease it towards the outward
// direction of the bank before the two-sided lighting test.
vec3 petitPontReturn(vec3 p,vec3 n) {
    if(p.x<4205. || p.x>4209. || n.y<=.54) return n;
    float r=p.z-428.156-.714*(p.x-4210.);
    float weight=smoothstep(-1.25,-.36,r)*(1.-smoothstep(.48,1.,r))
                 *smoothstep(4205.,4205.9,p.x)*(1.-smoothstep(4207.2,4209.,p.x))
                 *smoothstep(.54,.91,n.y);
    return normalize(mix(n,vec3(-.442,.535,.72),weight));
}

// Petit-Pont. Tag 210 is the walkable top of the rebuilt lower bank.
// Block joints line up with the coping, even where the path climbs.
// Both axes are in metres. Avoid deriving them from face normals.
// A triangle at the foot of the wall can touch both flat paving and
// sloping masonry. Resolve that transition by distance from the coping.
// Its inner edge must not inherit the outlines of the tagged triangles.
bool petitPontApron(vec3 p) {
    if(p.x<4205. || p.x>4277. || p.y<2.6 || p.y>6.35) return false;
    float side=p.z-428.256-.714*(p.x-4210.);
    return side> -4.85 && side<.4;
}
vec3 petitPontPaving(vec3 p,vec3 n,float dist,inout float gloss,out float wall) {
    vec2 d=p.xz-vec2(4210.,428.256);
    vec2 uv=vec2(dot(d,vec2(.81385,.58109)),dot(d,vec2(.58109,-.81385)));
    vec2 fw=max(fwidth(uv),vec2(.002));
    float line=smoothstep(.43-.56*fw.y,.43+.56*fw.y,uv.y);
    vec2 r=uv/vec2(.518,.287);
    r.x+=.5*mod(floor(r.y),2.);
    float face=parisNoise(floor(r))-.5;
    float seam=max(stripeCoverage(r.x,.016,fw.x/.518),stripeCoverage(r.y,.029,fw.y/.287));
    float block=stripeCoverage(uv.x/1.14,.013,fw.x/1.14);
    float inner=band(uv.y-.43,.013,clamp(fw.y*.56,.002,.25));
    float fade=1.-smoothstep(.06,.32,max(fw.x,fw.y));
    float grit=layer(uv*.38,1.).a-.67;
    float patina=layer(uv*.093,1.).a-.67;
    vec3 slabs=vec3(.474,.452,.417)*(1.+fade*(.135*face-.26*seam));
    vec3 coping=vec3(.554,.521,.466)*(1.-.33*block);
    // A continuous final course against the retaining wall, with a
    // narrow joint. Fade the slabs into the sloped stone behind it.
    float back=band(uv.y-2.37,.013,clamp(fw.y*.56,.002,.25));
    float innerRow=smoothstep(2.37-.56*fw.y,2.37+.56*fw.y,uv.y);
    line*=1.-innerRow;
    wall=max(smoothstep(2.53,3.43,uv.y),1.-smoothstep(.72,.925,n.y));
    gloss=0.;
#ifdef IK_PBR
    if(dist<75. && options.y<.5) surfaceDetail=layer(uv*vec2(.276,-.29),9.);
#endif
    vec3 walk=mix(coping,slabs,line)*(1.+.84*grit+.50*patina-.35*(inner+back)*fade);
    if(wall>0.) {
        vec3 face=vec3(.575,.539,.478);
        if(dist<220.) face=quayStone(face,p,dist);
        walk=mix(walk,face,wall);
    }
    return walk;
}

// Pedestrian lower banks. The centre lines are those used to lay out the
// walking circuits. Gate on elevation to leave the bridge decks and high
// quays untouched. Transverse curb, warm setts and finer central aggregate.
vec3 quaisWalk(vec3 base, vec3 point, float dist, inout float gloss) {
    if(point.y>4.0 || point.y<.56 || point.x< -138. || point.x>5190. || dist>240.)return base;
    vec2 p=point.xz;
    float x=p.x, side=1., width=10., edge=0.;
    vec2 dir=vec2(1.,0.), centre=vec2(0.);
    // Iéna. Project the low banks onto longitudinal and transverse axes.
    // The promenade bends around the abutments. Keep the longitudinal
    // coordinate continuous so joints do not restart at a change of heading.
    float bend=0., lowEdge=1.08;
    if(x<425.) {
        if(p.y< -648. || p.y> -31. || point.y>=4.)return base;
        centre=vec2(106.34782,-385.68108);
        dir=vec2(.711099,-.703092);
        vec2 delta=p-centre;
        float t=dot(delta,dir), r=dot(delta,vec2(-dir.y,dir.x));
        // The Eiffel-side towpath continues under the end arch. The
        // road markings belong to the deck, five metres above this pass.
        edge=min(t+315.,309.-t);
        if(r<=104.) edge=min(edge,abs(t)-19.);
        edge=min(edge,425.-x);
        if(edge<=0. || (r>46. && r<104.))return base;
        if(r>104.) {
            // Eiffel bank, broad apron narrowing around the stairs.
            lowEdge=mix(.90,1.08,smoothstep(26.,38.,abs(t)));
            bend=129.-.020*t+5.*smoothstep(20.,180.,-t)+9.*smoothstep(224.,320.,-t)
                 +9.*(1.-smoothstep(27.,82.,abs(t)))+5.*smoothstep(222.,319.,t);
            // The broad terrace reaches the toe of the wall 27 to 30 m
            // inland. Keep the existing water-side edge at the pontoon.
            width=mix(16.,30.,smoothstep(0.,14.,r-bend));
        } else {
            // Trocadéro bank, narrow shelf widening at the landing stage.
            side=-1.;
            float landing=smoothstep(85.,121.,t)*(1.-smoothstep(166.,205.,t));
            bend=3.1-.104*min(t,0.)-.086*max(t,0.)+5.*landing;
            width=6.2+3.4*landing;
        }
    } else if(x>1502. && x<2050. && p.y< -648.) {
        dir=vec2(.999515,-.03114); centre=vec2(1640.,-681.84);
        width=13.; edge=min(x-1502.,2050.-x);
    } else if(x>2073. && x<2732. && p.y< -360.) {
        if(x<2423.) {dir=vec2(.9013,.4332);centre=vec2(2223.,-612.);}
        else {dir=vec2(.9167,.3996);centre=vec2(2423.,-520.48);}
        edge=min(x-2073.,2732.-x); width=16.5;
    } else if(x>2926. && x<3565.) {
        if(x<3005.) {dir=vec2(.89,.456);centre=vec2(2951.,-405.);}
        else if(x<3156.) {dir=vec2(.948,.318);centre=vec2(3091.,-346.);}
        else if(x<3259.) {dir=vec2(.93906,.34375);centre=vec2(3168.38,-320.99);}
        else {dir=vec2(.967,.255);centre=vec2(3516.,-222.04);}
        side=-1.;width=8.;edge=min(x-2926.,3565.-x);
    } else if(x>5010. && x<5170.) {
        dir=vec2(.87267,.48831); centre=vec2(5020.,488.4);
        side=-1.; edge=min(x-5010.,5170.-x);
    } else if(x>425. && x<534.) {
        dir=vec2(.844,-.536);centre=vec2(483.,-558.);
        edge=min(x-425.,534.-x);
    } else return base;
    vec2 q=vec2(dot(p-centre,dir),(dot(p-centre,vec2(-dir.y,dir.x))-bend)*side);
    if(abs(q.y)>width)return base;
    float weight=smoothstep(.0,4.,edge)*(1.-smoothstep(width-2.,width,abs(q.y)));
    weight*=smoothstep(.56,lowEdge,point.y)*(1.-smoothstep(3.13,4.,point.y))*(1.-smoothstep(150.,240.,dist));
    float aa=max(.003,.55*length(fwidth(q)));
    float grain=layer(q*.39,1.).a-.66;
    float farfade=1.-smoothstep(.075,.35,aa);
    float fade=1.-smoothstep(.014,.116,aa);
    vec2 r=q;
    r.x+=mod(floor(r.y/.38+.5),2.)*.337;
    float stone=parisNoise(floor(r/vec2(.674,.38)+.5))-.5;
    float seam=slab(r,vec2(.674,.38),.009,aa);
    vec3 setts=vec3(.503,.472,.420)*(1.+(.135*stone-.262*seam)*farfade);
    float across=abs(q.y+.21)-2.36;
    float curb=band(across,.16,aa);
    vec3 path=vec3(.391,.379,.355)*(1.+.15*grain);
    vec3 paving=mix(path,setts,smoothstep(-aa,aa,across));
    vec3 curbColor=mix(vec3(.621,.585,.524),vec3(.546,.507,.439),parisDryStone());
    paving=mix(paving,curbColor*(1.-fade*.34*slab(q,vec2(.935,6.),.012,aa)),curb);
    float drain=band(across-.22,.028,aa);
    paving*=1.+grain*.73-.38*drain*farfade;
    gloss*=1.-.86*weight;
    return mix(base,paving,weight);
}

// Small open tree pits in the paving. Match the actual trunk centres,
// including the uneven gaps in the row on the upper Petit-Pont walk.
// Evaluate on the ground itself so the dirt and contact shade cannot float.
vec3 quaisPaving(vec3 base, vec3 p, float dist, inout float gloss) {
    base=quaisWalk(base,p,dist,gloss);
    if(dist>112.) return base;
    vec2 root;
    float radius;
    if(p.x>4044. && p.x<4115. && p.y>7.5 && p.y<8.7 &&
       abs(p.z-347.66-.566*(p.x-4088.656))<2.) {
        if(p.x<4079.9) {
            if(p.x<4061.3)
                root=p.x<4049.3?vec2(4046.229,323.652):p.x<4055.3?vec2(4052.396,327.032):vec2(4058.277,330.323);
            else
                root=p.x<4067.3?vec2(4064.288,333.848):p.x<4073.5?vec2(4070.425,337.342):vec2(4076.53,340.841);
        } else {
            if(p.x<4097.7)
                root=p.x<4086.?vec2(4083.291,344.472):p.x<4091.7?vec2(4088.656,347.66):vec2(4094.687,350.912);
            else
                root=p.x<4103.8?vec2(4100.795,354.503):p.x<4110.?vec2(4106.862,357.915):vec2(4112.9,361.4);
        }
        radius=1.07;
    } else if(p.x>78. && p.x<100. && p.z> -161. && p.z< -136. && p.y>2.2 && p.y<2.9) {
        root=p.x<85.?vec2(79.0125,-137.344):p.x<95.?vec2(91.625,-151.66):vec2(99.0125,-159.344);
        radius=.54;
    } else return base;
    vec2 q=(p.xz-root)/radius;
    float reach=length(q);
    if(reach>1.45) return base;
    float fade=1.-smoothstep(68.,112.,dist);
    float grain=layer(p.xz*.87,1.).a-.67;
    float wear=layer(p.xz*.32,1.).a-.67;
    // Let the exposed soil follow individual roots. Vary the width
    // and angle per tree and keep a soft grassy edge in the distance.
    float seed=parisNoise(floor(root*8.));
    vec2 axis=vec2(sin(6.283*seed),cos(6.283*seed));
    vec2 along=vec2(dot(axis,q),dot(vec2(-axis.y,axis.x),q));
    float hollow=length(along*vec2(.93,1.14)+vec2(.086,-.043));
    float furrows=dot(sin(along*vec2(8.7,11.3)+6.28*seed),vec2(.064,.046));
    float lip=hollow+.81*wear+.35*grain+furrows+.14*(seed-.5);
    float dirt=(1.-smoothstep(.67,1.09,lip))*(1.-smoothstep(1.09,1.36,reach));
    float moss=smoothstep(.43,.88,lip)*smoothstep(-.14,.085,wear-.28*grain+.42*furrows);
    vec3 earth=mix(vec3(.286,.226,.173),vec3(.238,.288,.137),moss)*(1.+1.33*grain+.77*wear);
    float contact=1.-smoothstep(.24,1.13,reach+.48*furrows);
    gloss*=1.-dirt*fade;
    return mix(base,mix(base,earth,dirt)*(1.-.53*contact),fade);
}

// A small palette of cut limestone, laid at the angle of the palace or
// cathedral. Replace temporary work sites baked into the aerial imagery.
vec3 parisPaving(vec3 base, vec2 p,float dist,inout float gloss) {
 // The river shares a tile with the Palmier. Keep the surveyed slope
 // and the shoreline and replace only the baked image of the square.
 vec2 local=p-vec2(4209.341,-38.203);
 if(dot(local,local)<376.) {
    vec2 q=mat2(.994281,-.106796,.106796,.994281)*local;
    float edge=max(abs(q.x),abs(q.y)*.87);
    float aa=max(.008,.58*length(fwidth(q)));
    float mortar=slab(q,vec2(1.055,.648),.009,aa);
    float trim=band(length(q)-8.66,.196,aa);
    float grain=layer(q*.45,1.).a-.66;
    vec3 stone=vec3(.584,.535,.487)*(1.+.67*grain-.276*mortar-.27*trim);
    return mix(base,stone*parisPavingTint(stone),(1.-smoothstep(12.42,14.95,edge))*(1.-smoothstep(17.,19.3,length(q))));
 }
 // Place Vendôme. Cover the photographed shadow beneath the solid column.
 vec2 plaza=mat2(.834,-.5518,.5518,.834)*(p-vec2(2908.925,-1158.165));
 float radiusV=length(plaza);
 if(radiusV<15.) {
    float aa=max(.009,.55*length(fwidth(plaza)));
    vec2 blocks=plaza;
    blocks.x+=.165*mod(floor(blocks.y/.19),2.);
    float joints=slab(blocks,vec2(.33,.19),.008,aa);
    float grain=layer(plaza*.33,1.).a-.67;
    float rim=band(radiusV-10.4,.22,aa)+band(max(abs(plaza.x),abs(plaza.y))-5.5,.18,aa);
    float shade=1.-.24*(1.-smoothstep(4.5,6.1,max(abs(plaza.x),abs(plaza.y))));
    vec3 pavement=vec3(.516,.487,.455)*(1.+grain-.26*joints-.34*rim)*shade;
    float weight=(1.-smoothstep(11.,15.,radiusV))*(1.-smoothstep(260.,401.,dist));
    gloss=mix(gloss,.024,weight);
    return mix(base,pavement*parisPavingTint(pavement),weight);
 }
 vec2 axis=concordeAxes(p);
 float radius=length(vec2(axis.x,max(abs(axis.y)-63.8,0.)));
 if(radius<15.) {
    float aa=max(.013,.58*length(fwidth(axis)));
    float ring=length(vec2(axis.x,abs(axis.y)-63.8));
    float stone=layer(axis*.18,1.).a-.67;
    float seams=slab(axis,vec2(.96,.64),.012,aa);
    vec3 pavement=vec3(.675,.634,.565)*(1.+stone*.9-.32*seams);
    float trim=max(band(ring-9.2,.23,aa),band(radius-12.65,.21,aa));
    trim=max(trim,band(max(abs(axis.x),abs(axis.y))-6.8,.26,aa));
    pavement*=1.-.39*trim;
    float useStone=(1.-smoothstep(13.45,14.4,radius))*(1.-smoothstep(298.,402.,dist));
    gloss=mix(gloss,.021,useStone);
    return mix(base,pavement*parisPavingTint(pavement),useStone);
 }
 if(radius<53.) {
    // The promenade is actual geometry. Extend its granite colour only
    // over the approach, preserving lane markings, tyres and cast shadows.
    float falloff=(1.-smoothstep(36.,53.,radius))*(1.-smoothstep(300.,408.,dist));
    float aa=max(.009,.52*length(fwidth(axis)));
    vec2 blocks=axis;
    blocks.x+=.143*mod(floor(axis.y/.182),2.)*(1.-smoothstep(.022,.11,aa));
    float joints=slab(blocks,vec2(.286,.182),.009,aa);
    float grain=layer(axis*.41,1.).a-.67;
    float asphalt=1.-smoothstep(.264,.51,dot(base,vec3(.29,.59,.12)));
    vec3 pavement=(base*vec3(1.11,1.055,1.)+vec3(.093,.082,.067))*
                  (1.+.52*grain-.23*joints);
    return mix(base,pavement,asphalt*falloff);
 }
 vec2 q=mat2(.93666,-.35021,.35021,.93666)*(p-vec2(3373.7,-436.));
 vec2 church=mat2(.894,-.448,.448,.894)*(p-vec2(4282.,418.));
 // Stop the court at the eastern pavement of the Place du Carrousel.
 // Extending it another 58 m used to erase the eastern half of the road.
 float court=1.-smoothstep(-2.,1.,max(max(q.x-94.,-93.-q.x),abs(q.y)-68.));
 float square=1.-smoothstep(-2.,1.,max(abs(church.x)-60.,abs(church.y)-36.));
 if(max(court,square)<.001)return base;
 // Coordinates must stay affine right up to the edge of each square.
 // Only fade the finished colour. Blending origins more than a kilometre
 // apart bent the joints and made them crawl along the outer three metres.
 // The centre and the two side portals sit on 0 and +/-14 m in this frame.
 // Keep the frame selector constant across derivative quads at the edge.
 bool parvis=dot(church,church)<dot(q,q);
 vec2 nave=mat2(.89051660,-.45495074,.45495074,.89051660)*(p-vec2(4340.3076,433.8851));
 vec2 plane=parvis?nave:q;
 vec2 size=parvis?vec2(.80,.50):vec2(.82,.56);
 vec2 tile=plane/size;
 float aa=max(.008,.53*length(fwidth(plane)));
 float grain=layer(plane*.34,1.).a-.67;
 float relief=1.+grain*1.72+(parisNoise(floor(tile))-.5)*.11;
 vec3 paving=vec3(.62,.583,.521)*mix(1.,relief,1.-smoothstep(70.,170.,dist));
 paving*=parisPavingTint(paving);
 paving*=1.-.44*slab(plane,size,.009,aa);
 if(parvis) {
    // Narrow granite fillets sit on the slab seams. Reduce the contrast
    // in the distance as a fillet becomes smaller than a screen pixel.
    paving*=1.-.195*slab(plane,vec2(8.,7.),.065,aa)*(1.-smoothstep(.08,.38,aa));
 } else {
    paving*=1.-.36*slab(plane,vec2(8.2,5.6),.105,aa);
 }
 if(court>0.) {
    // Radial paths around the pyramid and shallow reflecting pools.
    float paths=abs(abs(q.x)-abs(q.y));
    paving*=1.-.26*band(paths-2.1,.19,aa);
    vec2 k=abs(q);
    float rim=max(max(k.x,k.y)-40.,max(25.-max(k.x,k.y),min(k.x,k.y)-12.5));
    float pool=1.-smoothstep(-.4-aa,aa,rim);
    paving*=1.-.46*band(rim,.36,aa);
    vec3 surface=lighting==2?vec3(.04,.081,.17):vec3(.127,.278,.297);
    paving=mix(paving,surface, pool);
    gloss=max(gloss,.76*pool);
 }
 return mix(base,paving,max(court,square)*(1.-smoothstep(331.,408.,dist)));
}
// A geometric diamond grid makes both LODs agree. Shape the evening
// light from inside the lobby, independently from the external sky.
vec3 glassPyramid(vec3 pos,vec3 n,vec3 view,float shadow,out float shine) {
 vec2 q=mat2(.93666,-.35021,.35021,.93666)*(pos.xz-vec2(3373.7,-436.));
 // Recentre each skylight so it has its own diagonal panes.
 bool small=max(abs(q.x),abs(q.y))>28.;
 if(small) q-=round(q/46.)*46.;
 float u=abs(q.x)>abs(q.y)?q.y:q.x;
 vec2 cell=vec2(u+pos.y*1.04,u-pos.y*1.04)*(small?.79:.35);
 vec2 delta=abs(fract(cell)-.5);
 vec2 dx=.55*fwidth(cell);
 float bar=max(band(delta.x-.5,.013,dx.x),band(delta.y-.5,.013,dx.y));
 float pane=parisNoise(floor(cell));
 vec3 reflection=reflect(view,n);
 float edge=pow(1.-clamp(-dot(view,n),0.,1.),2.);
 vec3 sky=atmosphere(reflection);
 float level=smoothstep(.02,.36,reflection.y);
 vec3 tint=mix(vec3(.092,.161,.195),vec3(.27,.46,.51),level);
 vec3 glass=mix(tint,sky,.18+.48*edge);
 if(lighting==2) {
   float lit=1.-smoothstep(6.7,30.,pos.y);
   glass=glass*.51+vec3(1.,.51,.144)*(.26+.82*lit+.27*pane);
 }else{
   glass+=vec3(.95,.794,.39)*shadow*pow(max(dot(solar,reflection),0.),150.);
 }
 shine=.22+.36*edge;
 return mix(glass*(.94+.14*pane),vec3(.082,.116,.122),bar);
}
vec3 parisRoof(vec3 base,vec3 pos,vec3 n,vec3 view,float dist,float shadow,int finish,vec2 pitchUV) {
 bool surveyed=(finish&128)!=0;
 bool mansard=surveyed && (finish&8)!=0;
 // Three free bits bound the row to the usable part of a surveyed
 // polygon. Zero retains the earlier Rivoli mansards.
 int lights=surveyed?(finish>>4)&7:0;
 finish&=7;
 vec2 st=surveyed?pitchUV:(abs(n.y)>.73?pos.xz:vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y));
#ifdef PARIS_IRON
 if(finish==6) {
   vec2 path=mat2(.782,-.623,.623,.782)*st;
   vec2 f=fwidth(path);
   float joint=slab(path,vec2(1.16),.017,max(f.x,f.y));
   vec2 block=path/vec2(6.96);
   float banding=stripeCoverage(block.x,.16,f.x/6.96)+stripeCoverage(block.y,.16,f.y/6.96);
   float grain=layer(path*.238,1.).a-.67;
   return base*(1.+.47*grain-.26*joint-.119*banding)*vec3(1.,.952,.9);
 }
 if(finish==5) {
   // Planted roofs with oval skylights on opposite sides of rue Linois.
   float vegetation=layer(st*.058,2.).a;
   vec3 planted=base*vec3(.407,.606,.295)*(.75+.46*vegetation);
   float r=min(length((st-vec2(-536.,850.))/vec2(8.,13.)),
               length((st-vec2(-546.5,945.))/vec2(11.,19.)));
   float aa=max(.002,.56*fwidth(r));
   vec3 window=base*vec3(.311,.514,.654)*(1.+.81*slab(st,vec2(1.32),.041,aa*12.));
   vec3 roof=mix(window,planted,smoothstep(.94-aa,1.+aa,r));
   return mix(roof,base*1.28,band(r-1.,.049,aa));
 }
#endif
 bool scaleRoof=finish==1||finish==2;
 vec2 module=scaleRoof?(finish==1?vec2(.24,.347):vec2(.222,.167)):
             finish==4?vec2(2.67,2.67):vec2(.61,2.25);
 vec2 uv=st/module;
 vec2 dx=fwidth(uv);
 if(scaleRoof)uv.x+=mod(floor(uv.y),2.)*.5;
 float seam=band(fract(uv.x)-.5,.024,dx.x)+band(fract(uv.y)-.5,.006,dx.y);
 if(scaleRoof){
   float edge=band(fract(uv.y)-.5,.053,dx.y);
   seam=.73*edge+.41*band(fract(uv.x)-.5,.026,dx.x);
   if(finish==1)seam+=.14*cos(uv.x*6.283)*(1.-smoothstep(.21,.87,dx.x));
 }
 float weather=layer(st*.18,0.).a-.31;
 float resolve=1.-smoothstep(.24,.81,max(dx.x,dx.y));
 seam*=resolve;
 float patch=(parisNoise(floor(uv))-.5)*resolve;
 float near=1.-smoothstep(55.,204.,dist);
 vec3 result=base*(1.+near*(weather*.57+patch*.086-.35*seam));
 if(surveyed && finish==0 && dist<204.){
   // Raised standing seams follow each zinc pitch in metres, not world XZ.
   float seamEdge=stripeCoverage(uv.x-.466,.038,dx.x);
   float fold=stripeCoverage(uv.x-.51,.045,dx.x);
   float sheet=parisNoise(vec2(floor(uv.x+.5),0.))-.5;
   result*=1.+near*(.25*seamEdge-.24*fold+.096*sheet*resolve);
 }
 float sun=pow(max(0.,dot(reflect(view,n),solar)),40.)*shadow;
#ifdef IK_PBR
 // The close view already includes the GGX highlight on these pitches.
 if(surveyed || (kind&63)==16 || ((kind&63)==10 && finish<=4)) sun*=legacyWeight(dist);
#endif
 result+=vec3(.142,.157,.18)*sun*(finish==0?1.:.26)*(lighting==2?.09:1.);
 if((mansard || lights>0) && dist<204.){
   // Tall attic windows on the brisis, smaller flush rooflights on the
   // terrasson. Keep the flashing clear of hips and internal courtyards.
   float spacing=mansard?3.26:5.06;
   float index=floor(st.x/spacing);
   vec2 aa=clamp(.57*fwidth(st),vec2(.003),vec2(.63));
   vec2 q=vec2(st.x-(index+.5)*spacing,st.y-1.76);
   vec2 ext=mansard?vec2(.566,.874):vec2(.515,.637);
   float rim=band(q.x,ext.x,aa.x)*band(q.y,ext.y,aa.y);
   float glass=band(q.x,ext.x-.102,aa.x)*band(q.y,ext.y-.119,aa.y);
   float bars=mansard?max(band(q.x,.026,aa.x),band(q.y-.24,.024,aa.y)):0.;
   float sill=band(q.y+ext.y-.055,.043,aa.y);
   float lit=step(.73,parisNoise(vec2(index,floor(n.x*8.))));
   vec3 sky=vec3(.135,.198,.26)+vec3(.49,.465,.396)*sun;
   if(lighting==2)sky=mix(sky*.48,vec3(.92,.54,.236),lit);
   vec3 frame=base*(.67+.94*sill);
   float activePane=lights==0 || (index>=0. && index<float(lights))?1.:0.;
   result=mix(result,mix(frame,sky,glass*(1.-bars)),near*rim*activePane);
 }
 return result;
}
vec3 parisWall(vec3 base,vec3 tint,vec3 pos,vec3 n,vec3 view,vec2 st,int kind,int pattern,
               float dist,float shadow,out float shine) {
 bool zinc=kind==16;
 vec2 id=floor(st), p=fract(st)-.5, ap=abs(p);
 vec2 footprint=fwidth(st);
 vec2 aa=clamp(.56*footprint,vec2(.001),vec2(.46));
 float near=(1.-smoothstep(.064,.27,max(aa.x,aa.y)))*float(parisDetail);
 float resolved=1.-smoothstep(.10,.62,max(footprint.x,footprint.y));
 vec2 tag=floor(tint.rg*127.)+floor(n.xz*4.+.001);
 float random=parisNoise(id+tag);
 float block=parisNoise(tag);
 float floorRand=parisNoise(vec2(id.y,tag.y));
 int style=zinc?0:(pattern&15);
 bool shop=!zinc && id.y==0. && (pattern&16)!=0;
 bool plaster=(style==2);
 bool brick=(style==3||style==8);
 bool modern=style>=4&&style<=6;
 bool stonework=style==1 || style==8;
 bool door=!zinc&&!shop&&id.y==0.&&id.x==0.;
 // Only terrain-fitted walls use bit 5. Their uphill and downhill
 // foundation depths differ. Do not repeat lit windows below the sill.
 if(!zinc && (pattern&32)!=0 && st.y<0.) {
   shine=0.;
   float joint=band(p.y+.46,.015,aa.y);
   return base*(.735+.07*joint*near+.09*smoothstep(-.8,0.,st.y));
 }

 vec2 size=zinc?vec2(.159,.216):shop?vec2(.397,.389):vec2(.204+.028*block,.339);
 if(modern && !shop)size=style==6?vec2(.385,.353):vec2(.315,.272);
 if(plaster && !shop)size=vec2(.197,.308);
 if(brick && !shop)size=vec2(.221,.302);
 if(door)size=vec2(.294,.423);
 vec2 frame=1.-smoothstep(size+.044-aa,size+.044+aa,ap);
 vec2 pane=1.-smoothstep(size-aa,size+aa,ap);
 // A nearly edge-on storey can span several bays per pixel. Average the
 // windows along that axis only, keeping the other axis in focus.
 pane=mix(pane,2.*size,smoothstep(vec2(.26),vec2(.93),footprint));
 float mask=pane.x*pane.y;
#ifdef IK_RIVOLI
 float showcase=0.;
 vec3 arcade=vec3(0.);
 float shopGloss=0.;
 if(shop && pattern==17 && dist<55.) {
   showcase=rvMask(rvLocal(pos.xz),dist)*near;
   if(showcase>.001) {
     arcade=rvShop(p,id,aa,footprint,pos,n,view,mask,base,shopGloss);
     rvTravel*=showcase;
     if(showcase>.999) {
         shine=shopGloss;
         return arcade;
     }
   }
 }
#endif
 float cornice=band(p.y+.466,.024,aa.y);
 float ledge=band(p.y-size.y-.048,.014,aa.y);
 float sash=band(p.x,.012,aa.x);
 float transom=band(p.y-.127,.011,aa.y);
 if(zinc) {
   if(near>.01)base=parisRoof(base,pos,n,view,dist,shadow,pattern,st);
   float cap=band(p.y-size.y-.067,.019,aa.y)*frame.x;
   base*=1.+cap*near*.55;
 }else if(near>.01) {
   // Stagger the joints, darken runoff under the mouldings, brighten
   // bevels facing the sun. The noise stays fixed in building space.
   vec2 period=brick?vec2(10.,31.):modern?vec2(2.,2.):vec2(2.5,6.);
   vec2 cut=st*period;
   if(!modern)cut.x+=.5*mod(floor(cut.y),2.);
   // Centre mortar on the edges used for the block tint. Average the
   // staggered vertical joints when a pixel covers several brick courses.
   vec2 span=period*footprint;
   float width=brick?.08:.028;
   float upright=stripeCoverage(cut.x,width,span.x);
   if(!modern)upright=mix(upright,width,smoothstep(.28,.92,span.y));
   float joint=max(upright,stripeCoverage(cut.y,brick?.104:.044,span.y));
   if(plaster)joint=0.;
   if(style==7)joint*=.38;
   if(brick){
     float close=1.-smoothstep(.018,.049,aa.y);
     if(style==8)base=mix(base,base*vec3(.81,.496,.395),
                   smoothstep(.25,.36,ap.x)*(1.-smoothstep(.36,.44,ap.y)));
     base+=vec3(.12,.124,.111)*joint*close;
     joint*=.14*close;
   }
   if(style==9)joint=stripeCoverage(st.y*14.-.5,.048,footprint.y*14.);
   if(modern)joint*=.53;
   vec2 stoneUV=st*vec2(.76,.87);
   float grit=layer(stoneUV,1.).a-.671;
   float stain=layer(st*vec2(.38,.095),0.).a-.31;
   float sideSun=dot(vec2(n.z,-n.x),solar.xz);
   float sunlight=lighting==2?0.:shadow*smoothstep(-.05,.24,dot(n,solar));
   float bevel=(.5-smoothstep(-aa.x,aa.x,p.x))*sideSun*sunlight*frame.y*frame.x;
   float relief=0.;
   if(!modern && dist<48. && lighting!=2) {
     relief=dot(slope(stoneUV,1.),vec2(sideSun,solar.y))*sunlight*
            (1.-smoothstep(12.,48.,dist))*.17;
   }
   float variation=(parisNoise(floor(cut))-.5)*(1.-smoothstep(.17,.75,max(span.x,span.y)));
   float recess=1.-smoothstep(.0,.097,abs(p.y-.433));
   base*=1.+near*(.148*cornice+.25*ledge*frame.x-.17*recess-.154*joint+
                 .056*variation+.68*grit+.49*stain+bevel*.35+relief);
   // Sills, drip mouldings and a pronounced lintel on dressed stone.
   if(stonework&&!shop){
      float over=1.-smoothstep(size.x+.078-aa.x,size.x+.078+aa.x,ap.x);
      float cap=band(p.y-size.y-.065,.031,aa.y);
      base*=1.+over*near*(.29*cap-.28*band(p.y-size.y-.024,.022,aa.y));
   }
   base*=mix(1.,.64+.36*smoothstep(-.3,1.51,st.y),near);
 }
 vec3 trim=mix(base*1.19,base*.57,smoothstep(.24,.35,p.y));
 vec3 stone=mix(base,trim,frame.x*frame.y*near);
 if(!zinc&&!shop&&!door&&near>.01&&(plaster||style==1||style==7)) {
   float shutter=step(plaster?.19:.68,random)*step(.5,id.y)*
     band(ap.x-size.x-.124,.086,aa.x)*(1.-smoothstep(size.y-aa.y,size.y+aa.y,ap.y));
   vec3 paint=mix(vec3(.245,.342,.305),vec3(.86,.848,.79),step(.28,block));
   float slats=1.-.33*stripeCoverage(st.y*41.-.5,.18,footprint.y*41.);
   stone=mix(stone,paint*base*slats,shutter*near);
 }
 if(shop) {
   float frontage=parisNoise(floor(id*.5)+vec2(tag.y,tag.x));
   vec3 lacquer=frontage>.80 ? vec3(.258,.071,.044):
                frontage>.6 ? vec3(.049,.147,.125):
                frontage>.36 ? vec3(.048,.078,.108):vec3(.143,.104,.071);
   stone=mix(stone,base*.18+lacquer*(lighting==2?.33:.79),near*.86);
   stone+=vec3(.49,.324,.136)*band(p.y-.445,.015,aa.y)*near;
   trim=stone*.71;
 }
 vec3 ray=reflect(view,n);
 float sky=smoothstep(.032,.38,ray.y);
 float fresnel=pow(1.-clamp(dot(-view,n),0.,1.),3.);
 float other=.42+.16*resolved*cos(ray.x*21.+ray.z*27.+.34*id.x)+.31*smoothstep(-.22,.14,ray.y);
 vec3 window=mix(vec3(.043,.058,.081)+other*.066,vec3(.326,.481,.64),sky)*(.81+.44*(random-.5)*resolved);
 if(lighting==2)window*=.28;
 if(near>.01){
   vec3 environ=atmosphere(ray);
   window=mix(window,environ*vec3(.58,.68,.76),near*(.16+.48*fresnel)*(.19+.81*sky));
   window+=near*vec3(.83,.561,.31)*pow(max(0.,dot(ray,solar)),143.)*shadow*(lighting==2?.04:1.);
 }
 // Offset interior blinds and curtains behind the sash instead of
 // painting them on the glass. Oblique views reveal the stone jamb.
 float inset=max(.193,dot(-view,n));
 vec2 back=p+.061*vec2(dot(view.xz,vec2(n.z,-n.x)),view.y)/inset;
 vec2 reveal=smoothstep(size-vec2(.023,.016)-aa,size+aa,abs(back));
 float jamb=max(reveal.x,reveal.y);
 float blind=smoothstep(.42-random*.29-aa.y,.44-random*.29+aa.y,back.y);
 float fold=.5+.5*sin(back.x*118.)*(1.-smoothstep(.012,.065,footprint.x));
 float drape=smoothstep(.078+.09*random,.178+.04*random,abs(back.x));
 if(lighting>0 && !shop) {
    // Keep the average glow once individual rooms are subpixel.
    vec3 emission=vec3(0.);
    float threshold=lighting==2?.65:.94;
    vec3 mean=vec3(1.065,.621,.289)*(lighting==2?.289:.022);
    vec3 warmth=vec3(1.);
#ifdef PARIS_NOEL
    // At blue hour a few more flats are occupied. Use the existing room
    // lighting and the same bay mask for curtains, sash and stone reveals.
    bool festive=festiveFacade() && !zinc && !modern && id.y>0.;
    if(festive) {
       threshold=.56;
       warmth=mix(vec3(1.13,.91,.76),vec3(1.,1.04,.98),block);
       mean*=warmth*1.22;
    }
#endif
    if(random>threshold){
       vec3 lamp=mix(vec3(1.13,.478,.103),vec3(1.,.763,.475),fract(random*27.+floorRand));
       float pool=.46+.64*smoothstep(-.32,.37,back.y);
       emission=lamp*warmth*pool*(lighting==2?1.13:.47)*(.63+.39*random);
    }
#ifdef PARIS_NOEL
    // Seven points of light hanging inside some dark windows. Fixed to
    // the recessed plane, with a soft fade before the spacing is subpixel.
    float span=max(footprint.x,footprint.y);
    if(festive && random>.43 && random<.56 && span<.041) {
       float u=back.x/size.x;
       vec2 led=vec2(fract(3.5*u+.5)-.5, (back.y-.172-.072*u*u)*15.);
       float d=length(led);
       float blur=clamp(9.*span,.023,.34);
       float bead=1.-smoothstep(.15-blur,.15+blur,d);
       float halo=1.-smoothstep(.0,.48,d);
       float weight=(1.-smoothstep(.009,.041,span))*(1.-smoothstep(.89,1.,abs(u)));
       emission+=mix(vec3(1.,.47,.10),vec3(1.,.83,.48),floorRand)
                *(bead+.26*halo)*weight;
    }
#endif
    window+=mix(mean,emission,resolved);
 }
 float cloth=shop?0.:step(.51,fract(random*17.))*drape*(.32+.25*fold);
 window=mix(window,trim*.85,near*max(.18*blind,cloth));
 window=mix(window,trim*.56,near*jamb*.76);
 if(shop && near>.005) {
   // Intersect the ray with a closed display bay. Stopping at the reveal
   // prevents the next shop's lights from sliding through a side wall.
   vec2 parallax=vec2(dot(view.xz,vec2(n.z,-n.x)),view.y)/inset;
   vec2 path=parallax*vec2(.42,.31);
   vec2 travel=(size-sign(path)*p)/max(abs(path),vec2(.0001));
   float hit=clamp(min(travel.x,travel.y),0.,1.);
   vec2 store=p+path*hit;
   vec2 display=p+path*min(hit,.27);
   float rear=smoothstep(.90,1.,hit);
   float sideWall=1.-smoothstep(-.05,.05,travel.x-travel.y);
   float aisle=fract(store.x+.5);
   float brass=band(abs(p.x)-.383,.006,aa.x)+band(p.y-.271,.005,aa.y);
   float crown=band(p.y-.306,.015,aa.y);
   float post=band(ap.x-.241,.009,aa.x);
   float rack=band(fract(store.y*5.)-.5,.034,aa.y*5.)*step(store.y,.16);
   vec2 lights=vec2(fract(aisle*3.)-.5,(store.y-.202)*7.);
   float bulb=1.-smoothstep(.043,.21+aa.x*3.,length(lights));
   float halo=exp(-3.7*length(lights))+.3*exp(-9.*abs(store.y-.176));
   float shelf=rear*(1.-smoothstep(.38-aa.x,.38+aa.x,abs(store.x)))*
               (1.-smoothstep(.345-aa.y,.345+aa.y,abs(store.y)));
   float baseboard=1.-smoothstep(-.244-aa.y,-.224+aa.y,display.y);
   float bay=parisNoise(vec2(floor(st.x*.5),tag.y));
   vec3 timber=mix(vec3(.12,.078,.054),vec3(.067,.093,.125),bay);
   vec3 lamp=mix(vec3(.92,.55,.26),vec3(1.,.823,.58),bay);
   vec3 room=timber*(.61+.62*shelf+.32*rack);
   room+=lamp*(.96*bulb+.58*halo+.14*rack)*shelf;
   room=mix(room,timber*1.14,baseboard);
   room+=lamp*band(display.y+.228,.011,aa.y)*.33;
   // Offset the lit display cases from the back wall. A brass kick plate,
   // door pulls and pitched spotlights give pilots a scale cue at 1-3 m.
   float plinth=band(display.y+.183,.043,aa.y)*band(display.x,.343,aa.x);
   float lip=band(display.y+.139,.004,aa.y)*band(display.x,.344,aa.x);
   float cone=1.-smoothstep(.0,.34,length(vec2(aisle-.5,(store.y+.078)*1.5)));
   room=mix(room,timber*1.78,plinth);
   room+=lamp*(.57*lip+.23*cone*shelf);
   float revealLight=band(store.y-.235,.008,aa.y)+.4*band(store.y+.24,.011,aa.y);
   vec3 sidePanel=timber*(.75+.76*hit)+lamp*.33*revealLight;
   vec3 horizontal=mix(timber*.66,lamp*.29,smoothstep(-.05,.05,store.y));
   vec3 lining=mix(horizontal,sidePanel,sideWall);
   room=mix(lining*(.58+.42*smoothstep(0.,.31,hit)),room,rear);
   // Limited to the near display. Filter the spines and visible shelf lip
   // before a row becomes subpixel in a grazing FPV view.
   float local=(1.-smoothstep(.014,.049,max(footprint.x,footprint.y)))*smoothstep(.27,.34,hit);
   float key=floor((display.x+.37)*18.);
   float book=parisNoise(vec2(key,floor(st.x)));
   float cover=band(fract((display.x+.37)*18.)-.5,.398,aa.x*18.);
   cover*=band(display.y+.079,.041+.016*book,aa.y)*band(display.x,.32,aa.x);
   room=mix(room,mix(vec3(.32,.08,.04),vec3(.09,.24,.21),book),cover*local*.83);
   float interior=lighting==2?1.64:.77;
   window=mix(window,room*interior+window*.35,near*(.81-.48*fresnel));
   window=mix(window,stone*.72,max(crown,post)*near);
   window+=vec3(.45,.32,.13)*brass*.85*near;
   float grip=band(ap.x-.036,.005,aa.x)*band(p.y+.194,.064,aa.y);
   window+=vec3(.86,.61,.255)*grip*near;
 }
 window=mix(window,trim*.78,near*max(sash,transom));
 vec3 wall=mix(stone,window,mask);
 // Reserve the screen-space reflection pass for exposed glass.
 shine=(.21+.53*fresnel)*mask*near*(1.-.87*max(jamb,max(sash,transom)));
 if(door){
    vec3 paint=base*(block>.5?vec3(.286,.147,.076):vec3(.106,.21,.206));
    vec2 inset=abs(fract((p+size)/size*vec2(1.,1.5))-.5);
    float relief=band(max(inset.x,inset.y)-.35,.043,aa.y*4.);
    vec3 wood=paint*(1.+relief*.52+step(.32,inset.y)*.14);
    float handle=band(ap.x-.056,.012,aa.x)*band(p.y+.06,.036,aa.y);
    wood+=vec3(.81,.55,.189)*handle;
    float panel=near*mask*(1.-smoothstep(.209-aa.y,.209+aa.y,p.y));
    wall=mix(wall,wood,panel);
    shine*=1.-panel;
 }
 if(!zinc && id.y>0. && !modern) {
   float rail=band(p.y+.159,.014,aa.y);
   float bars=stripeCoverage(p.x*13.-.5,.204,footprint.x*13.);
   // The sill is at -size.y. Stop the painted pickets there too, including
   // plaster and brick, whose windows are shorter than the stone ones.
   rail=max(rail,bars*band(p.y+.5*(size.y+.158),.5*(size.y-.158),aa.y));
   // Anchor the painted grille inside the opening. The wider stone frame
   // extends behind the raised jambs and left isolated black ends outside.
   float iron=rail*near*pane.x*.8;
   wall=mix(wall,vec3(.061,.061,.071),iron);
   shine*=1.-iron;
 }
 // Grazing views down a street can span several windows per pixel.
#ifdef IK_RIVOLI
 wall=mix(wall,arcade,showcase);
 shine=mix(shine,shopGloss,showcase);
#endif
 float unresolved=smoothstep(.37,1.12,max(footprint.x,footprint.y));
 return mix(wall,base*.833,max(unresolved,smoothstep(296.,910.,dist)));
}
)GL";
} // namespace ik
