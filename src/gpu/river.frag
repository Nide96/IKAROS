#version 450
#extension GL_GOOGLE_include_directive : require
#include "water.glsl"
#include "water_pixel.glsl"
#include "airlight.glsl"
struct WakePath {
    vec4 bend;
    vec4 cruise;
};
layout(std140,set=3,binding=0) uniform River {
    mat4 vp; vec4 eyeTime; vec4 sunLight; vec4 options; mat4 sunVP; vec4 tiles;
    vec4 effects;
    vec4 wakes[4];
    vec4 jet;
    vec4 motion;
    vec4 velocityViewport; // horizontal travel velocity, scene width and height
    vec4 exposure; // shutter duration, cinematic filter enabled, internal scale, rotor arm
    WakePath wakePaths[4];
    vec4 loads; // relative motor thrust, in Flight mixer order
};
layout(set=2,binding=0) uniform sampler2D reflected;
layout(set=2,binding=1) uniform sampler2DShadow shade;
layout(location=0) in vec2 relativeXZ;
layout(location=0) out vec4 color;

// Each raindrop dies inside its cell. A changing seed moves the next
// impact only when the old ring has faded completely.
vec2 rainRing(vec2 p,float t) {
    vec2 grid=p*1.35;
    vec2 cell=floor(grid);
    float clock=t*1.43+fract(dot(cell,vec2(.763,.417)));
    vec3 hash=fract(vec3(cell,floor(clock))*vec3(.1031,.103,.0973));
    hash+=dot(hash,hash.yzx+33.33);
    vec2 center=fract((hash.xx+hash.yz)*hash.zy);
    vec2 q=fract(grid)-.5-.26*(center-.5);
    float age=fract(clock);
    float r=length(q);
    float crest=r-.29*age;
    float envelope=smoothstep(.0,.14,age)*(1.-smoothstep(.42,1.,age));
    float ring=(1.-smoothstep(.015,.078,abs(crest)))*sin(crest*56.);
    return q*(ring*envelope/max(.028,r));
}

// Staggered short gravity waves on the Seine. The existing long waves
// steer and bunch the fronts. Nothing is sampled in screen coordinates.
vec2 riverShortWaves(vec2 p,float t,float footprint,vec2 drift,vec2 fronts) {
    if(footprint>=.40) return vec2(0.);
    const vec2 a=vec2(4.31,-5.24), b=vec2(9.78,-1.92);
    const vec2 c=vec2(-3.76,-13.21), d=vec2(12.04,-15.58);
    const vec4 omega=vec4(8.16,9.89,11.61,13.90);
    vec2 speed=velocityViewport.xy;
    vec4 travel=(vec4(dot(a,speed),dot(b,speed),dot(c,speed),dot(d,speed))-omega)*exposure.x;
    vec4 passBand=vec4(riverBand(6.78,footprint,travel.x),riverBand(9.97,footprint,travel.y),
                       riverBand(13.74,footprint,travel.z),riverBand(19.69,footprint,travel.w));
    vec4 phase=vec4(dot(a,p),dot(b,p),dot(c,p),dot(d,p))-omega*t;
    phase+=drift.xyyx+fronts.xyxy*vec4(.74,-.89,1.19,1.46)+.51*fronts.yxxy;
    return mat4x2(.021,-.026, .027,-.005, -.006,-.022, .011,-.014)*(sin(phase)*passBand);
}

void main(){
    vec3 v=vec3(-relativeXZ.x,eyeTime.y,-relativeXZ.y);
    float distanceToEye=length(v);
    v/=max(distanceToEye,.01);
    float t=eyeTime.w;
    vec2 p=eyeTime.xz+relativeXZ;
    vec3 pos=vec3(p.x,0.,p.y);
    // The projected output pixel still spans the same water surface at
    // higher internal resolutions. Preserve wave bandwidth while supersampling.
    float pixelSpan=max(1.,exposure.z);
    mat3 rows=transpose(mat3(vp));
    vec3 right=normalize(rows[0]), up=normalize(rows[1]);
    float metres=pixelSpan*2./(velocityViewport.w*length(rows[1])*gl_FragCoord.w);
    float footprint=waterFootprint(right,up,v,metres);
    bool lake=options.x>1.5;
    bool seine=options.x==1.;
    bool dynamicWater=effects.x>.5;
    float storm=clamp(options.z+options.w,0.,1.);
    // Long waves and wind patches in world space, independent of the camera.
    vec2 swell=sin(vec2(dot(p,vec2(.22,-.38)),dot(p,vec2(.61,.14)))-vec2(.92,.78)*t);
    // Let the long waves compress the shorter trains into patches. The
    // pattern follows the river in world space, including during a roll.
    vec2 drift=seine?swell.yx+.78*swell:swell.yx;
    vec2 noise=sin(vec2(dot(p,vec2(2.68,.54)),dot(p,vec2(-.88,3.05)))
                   -vec2(4.93,5.21)*t+drift);
    // A wave can be resolved within one frame yet alias badly when the
    // aircraft crosses several crests per second. The rotor follows the
    // aircraft, so only filter free waves by the travel distance over the exposure.
    float span=max(footprint,length(velocityViewport.xy)*(.55*exposure.x));
    float middle=1.-smoothstep(.26,.82,span);
    float broad=1.-smoothstep(.75,3.6,footprint);
    vec2 wave=(.40*swell+.17*swell.yx)*broad;
    vec2 windRipple=(.22+.26*options.z)*noise*middle;
    vec2 crossing=vec2(0.);
    float gustPatch=0.;
    float foam=0.;
    if(seine) {
        gustPatch=seineGust(swell,eyeTime.y,footprint);
        float chopStrength=.33+.26*options.z+.062*swell.x-.052*swell.y+.14*gustPatch;
        // The two slopes point along their respective wave vectors.
        windRipple=mat2(.98,.20,-.28,.96)*noise*(chopStrength*middle);
        vec3 pier=seinePierFlow(p,t,span,swell);
        windRipple+=pier.xy;
        foam=pier.z;
        // A longer oblique pair remains visible in grazing reflections
        // when individual capillary crests are already smaller than a pixel.
        vec2 phase=vec2(dot(p,vec2(1.37,1.22)),dot(p,vec2(1.09,-1.92)));
        vec2 train=sin(phase-vec2(4.24,4.65)*t+1.24*drift-.51*swell);
        crossing=mat2(.75,.67,.49,-.87)*train*
                 ((.013+.011*gustPatch)*(1.-smoothstep(.23,1.04,span)));
    }
    wave+=windRipple;
    if(lake) wave*=.55;
    if(dynamicWater) {
        float gust=sin(dot(p,vec2(.159,.042))-1.61*t);
        float breeze=.11+.18*options.z+.07*options.w;
        wave+=vec2(1.,.26)*breeze*gust*(1.-smoothstep(2.,9.,footprint));
        float rain=options.z*(1.-smoothstep(.012,.05,span));
        if(rain>0.) wave+=.39*rain*rainRing(p,t);
    }
    // Sample all wakes against the same waves even when boats swap slots.
    vec2 background=wave;
    float wakePixel=footprint*(lake?5.8:1.);
    for(int i=0;i<4;i++){
        vec2 axis=wakes[i].zw;
        if(dot(axis,axis)<.01) break;
        vec2 delta=p-wakes[i].xy;
        if(seine) {
            if(dot(delta,delta)>=64.*64. || wakePixel>=1.8) continue;
            vec4 bend=wakePaths[i].bend, cruise=wakePaths[i].cruise;
            vec4 track=riverTrack(delta,axis,p-bend.xy,bend.zw,cruise.x,cruise.y);
            vec3 wake=riverBarge(track,cruise.z,t,span,wakePixel,background);
            wave+=wake.xy;
            foam+=wake.z;
            continue;
        }
        float back=-dot(axis,delta);
        if(lake) back*=4.5;
        // Both the crest and foam are exactly zero outside these bounds.
        // Skip their two exponentials before computing the lateral profile.
        if(back<=7. || back>=61. || wakePixel>=1.8) continue;
        vec2 across=vec2(axis.y,-axis.x);
        float lateral=dot(across,delta);
        // Same wake profile, scaled to the length and beam of a kayak.
        float side=abs(lateral)*(lake?5.8:1.);
        float line=side-(2.3+.205*(back-9.));
        float trail=smoothstep(7.,12.,back)*(1.-smoothstep(13.,61.,back));
        foam+=trail*(.66*exp(-abs(line+.35*background.x)*1.95)+.16*exp(-.15*side))
                    *(1.-smoothstep(.36,1.8,wakePixel));
        if(dynamicWater && trail>0. && abs(line)<3.) {
            float ripple=sin(5.4*line-.83*t+.31*background.y);
            float crest=trail*(1.-smoothstep(.25,3.,abs(line)))*(1.-smoothstep(.12,.45,wakePixel));
            wave+=.43*crest*ripple*(clamp(2.*lateral,-1.,1.)*across+.205*axis);
            foam+=crest*(.085+.075*ripple);
        }
    }
    foam*=1.-.28*options.z-.09*options.w;
    if(lake) foam*=.42;
    vec4 rotor=vec4(0.);
    if(!seine) {
        rotor=vec4(rotorRipples(p,t,footprint,jet,motion),0.);
    } else if(jet.w>0. && footprint<.14) {
        // Clipping the 5.4 km water triangle can perturb its interpolated
        // position by centimetres along the clip diagonal. Reconstruct the
        // jet from a ray through the jittered pixel, relative to the lens.
        vec2 screen=gl_FragCoord.xy/velocityViewport.zw*vec2(2.,-2.)+vec2(-1.,1.);
        vec3 depthAxis=vec3(vp[0].w,vp[1].w,vp[2].w);
        vec3 ray=cross(rows[0]-screen.x*depthAxis,rows[1]-screen.y*depthAxis);
        vec2 local=ray.xz*(-eyeTime.y/ray.y)+(eyeTime.xz-jet.xy);
        rotor=riverJet(local,t,footprint,exposure.x,jet.z,jet.w,motion.xy,motion.zw,exposure.w,loads);
    }
    vec2 chop=waterChop(p,t,span)*((lake?.76:1.)+.38*options.z);
    // Fine ripples still affect lighting. Their displacement of the reflected
    // skyline is smaller, particularly at grazing angles and in the far field.
    float fine=1.-smoothstep(.003,.084,footprint);
    vec2 ruffles=vec2(0.);
    if(seine) {
        float strength=.80+.55*gustPatch+.17*noise.x-.12*noise.y;
        ruffles=(strength*(riverShortWaves(p,t,footprint,drift,noise)+1.18*chop)+crossing)
                *(1.-.52*rotor.w);
    }
    vec2 slope=.066*wave+chop*(.42+.37*fine)+rotor.xy+ruffles;
    vec3 n=normalize(vec3(slope.x,1.,slope.y));
    vec2 extent=vec2(textureSize(reflected,0));
    vec2 uv=gl_FragCoord.xy/velocityViewport.zw;
    float fade=1.-smoothstep(35.,440.,distanceToEye);

    // Reflected rays move in screen space as the drone banks. Project the
    // change in direction onto the camera axes instead of warping fixed UVs.
    vec2 mirrorSlope=.061*wave+chop*(.13+.25*fine)+.68*rotor.xy;
    float scatter=0.;
    if(seine) {
        vec3 keep=riverCoherence(.55*footprint*velocityViewport.w/pixelSpan);
        // Swell, small wind waves and capillaries carry different amounts
        // of coherent displacement. Keep the full signal in the lighting
        // normal above, as well as local boat and rotor wakes here.
        vec2 surface=(background-windRipple)*keep.x+windRipple*(.54+.46*keep.y);
        // Keep distant masonry quiet, but let resolved wavelets break
        // vertical highlights on the boats before they reach the horizon.
        float close=1.-smoothstep(8.,45.,distanceToEye);
        mirrorSlope=(.062+.014*close)*surface+.061*(wave-background)
                    +chop*(.35+.40*fine)*keep.z+(.32+.16*fine)*rotor.xy
                    +ruffles*(.58+.46*keep.y+.14*keep.z);
        // Transfer lost wind waves and capillaries into the existing mip
        // chain. Keep a crisp contact at the quay via the shore mask below.
        scatter=riverScatter(keep,gustPatch)*fade*(extent.y/1200.);
    }
    vec3 mirrorNormal=normalize(vec3(mirrorSlope.x,1.,mirrorSlope.y));
    vec3 bend=reflect(-v,mirrorNormal)-vec3(-v.x,v.y,-v.z);
    bend.y=-bend.y; // reflection.vp mirrors world Y before projecting.
    vec2 offset=vec2(dot(right,bend),-dot(up,bend));
    offset*=vec2(.125,.20)*fade*smoothstep(0.,seine?.067:.09,abs(v.y));
    vec2 edge=min(uv,1.-uv);
    offset*=smoothstep(vec2(0.),vec2(.046),edge);
    vec2 bendX=dFdx(offset), bendY=dFdy(offset);
    // At a quay the virtual ray barely clears the water. Going beyond
    // the projected height samples sky behind the clipped bank. Read
    // this height from the undistorted mirror before filtering its colour.
    float gap=textureLod(reflected,uv,0.).a;
    // At a silhouette a single texel can alternate between a low beam
    // and the sky. Tighten the allowed displacement on both sides.
    gap=max(0.,gap-.46*min(1.,fwidth(gap)));
    float limit=max(.00001,.031*gap);
    float damping=inversesqrt(1.+dot(offset,offset)/(limit*limit));
    offset*=damping;
    vec2 center=uv+offset;
    // A flat crest can have zero displacement but span many mirror texels.
    // Filter its projected footprint instead of blurring along the offset.
    vec2 axis=offset/limit;
    vec2 dx=(vec2(1./velocityViewport.z,0.)+bendGradient(bendX,axis,damping))*extent*pixelSpan;
    vec2 dy=(vec2(0.,1./velocityViewport.w)+bendGradient(bendY,axis,damping))*extent*pixelSpan;
    float shore=smoothstep(.0,.08,gap);
    bool ellipse=seine && exposure.y>.5;
    vec3 kernel=ellipse ? riverEllipse(dx,dy) : vec3(0.,0.,majorSpan2(dx,dy));
    float span2=kernel.z;
    float lod=clamp(.5*log2(max(1.,span2+scatter*scatter))+.20+.24*(1.-smoothstep(.02,.17,abs(v.y))),.0,3.)*shore;
    vec3 reflectedLight=textureLod(reflected,center,lod).rgb;
    // Split only the excess stretch along a crest across the two outer
    // taps. The shared mip handles the short axis and unresolved waves.
    // Keep the old 1/3 central weight, excluding taps across the bank.
    if(ellipse) {
        float tapLod=min(3.,max(lod+.28*shore,1.03*shore));
        vec2 radius=kernel.xy*shore/extent;
        vec4 a=textureLod(reflected,center-radius,tapLod);
        vec4 b=textureLod(reflected,center+radius,tapLod);
        vec2 w=1.-smoothstep(vec2(.028),vec2(.16),abs(vec2(a.a,b.a)-gap));
        reflectedLight=(reflectedLight+w.x*a.rgb+w.y*b.rgb)/(1.+w.x+w.y);
    } else if(exposure.y>.5) {
        float tapLod=min(3.,max(lod+.28*shore,1.03*shore));
        float scale=.43*shore*inversesqrt(1.+span2*.014);
        vec3 sum=2.*reflectedLight;
        float weight=2.;
        for(int i=0;i<4;i++){
            vec2 axis=(i<2?dx:dy)*(i%2==0?1.:-1.);
            vec4 value=textureLod(reflected,center+axis*scale/extent,tapLod);
            float confidence=1.-smoothstep(.028,.16,abs(value.a-gap));
            weight+=confidence;
            sum+=confidence*value.rgb;
        }
        reflectedLight=sum/weight;
    }

    float facing=clamp(dot(v,n),0.,1.);
    float grazing=pow(1.-facing,4.);
    vec3 water=lake?vec3(.039,.281,.247):options.x>.5?vec3(.091,.211,.211):vec3(.044,.246,.314);
    // Muted green silt in daylight, cool sky fill beneath the hulls at dusk.
    // Only the body colour changes. The reflected lights keep their own hue.
    if(seine) water=sunLight.w==2.?vec3(.138,.292,.355):vec3(.134,.222,.190);
    float body=.84+.12*broad*swell.x*swell.y+.08*wave.x;
    vec3 shadowPt=(sunVP*vec4(pos,1.)).xyz;
    float lit=1.;
    if(max(abs(shadowPt.x),abs(shadowPt.y))<1.)
        lit=texture(shade,vec3(shadowPt.xy*vec2(.5,-.5)+.5,shadowPt.z-.0004));
    float light=sunLight.w==2.?.31:1.;
    float sun=max(dot(reflect(-sunLight.xyz,n),v),0.);
    // Broaden the solar lobe where normals vary inside one pixel. Dim its
    // peak by the reciprocal factor so a wider highlight adds no energy.
    vec2 sx=dFdx(slope), sy=dFdy(slope);
    float variance=(dot(sx,sx)+dot(sy,sy))*pixelSpan*pixelSpan;
    float sharpness=1./(1.+640.*variance);
    float sparkle=(1.-smoothstep(.012,.14,footprint))*sharpness;
    float diffuse=clamp(dot(n,sunLight.xyz),0.,1.);
    vec3 deep=water*body*(.50+lit*(.24+.52*diffuse))*light;
    float fresnel=.115+.16*(1.-facing)+.66*grazing;
    vec3 c=mix(deep,reflectedLight,fresnel);
    c+=light*(1.-storm)*lit*(.15*pow(sun,75.)+.64*sparkle*pow(sun,840.*sharpness))*vec3(1.,.80,.55);
    if(seine) {
        // Entrain patches of air along boat wakes. The same filtered
        // wave field controls the gaps and the specular response.
        float bubbles=dot(ruffles,vec2(9.,-7.))+.42*middle*noise.x;
        foam*=.72+.51*smoothstep(-.55,.65,bubbles);
    }
    float white=min(1.,foam*fade)*(.58+.23*middle*noise.y)+(seine?.32:.34)*rotor.z;
    c+=white*vec3(.78,.932,.943)*light*(.6+.4*lit);
    c=mix(c,reflectedLight,1.-exp(-distanceToEye*(.00068+.002*storm)));
    if(seine) {
        // The reflection texture is a mirror of the Seine. Outside the
        // surveyed terrain it must not turn the suburbs into a second lake.
        float beyond=ikParisMist(p,distanceToEye,options.zw);
        c=mix(c,ikParisRim(-v,sunLight.xyz,sunLight.w==2.,options.zw),beyond);
    }
    // Code 1 identifies the horizontal water plane, 0 excludes translucent actors.
    color=vec4(c,effects.z>.5?1./255.:1.);
}
