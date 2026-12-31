#pragma once
namespace ik {
// The fog ramp ends at 5730 m, inside both cameras' 5900 m far plane.
// Keep tall Paris silhouettes (including their mirror images) until
// completely faded. Small street-level sectors keep their shorter range.
constexpr float parisSectorReach(float summit, bool mirror) {
    return summit >= 35.f ? 5750.f : mirror ? 1972.f : 2900.f;
}
// World-space rays are common to the main and reflected cameras. No
// screen-y horizon: a roll or an inverted dive must rotate the whole sky.
inline constexpr char airlightGLSL[] = R"GL(
vec3 ikClearRim(vec3 ray,vec3 sun,bool blue) {
    float x=clamp(dot(ray,sun),0.,1.);
    float x2=x*x,x4=x2*x2;
    return blue?mix(vec3(.246,.309,.467),vec3(.895,.46,.318),x4*x2):
                mix(vec3(.677,.752,.818),vec3(.995,.765,.59),x4*x4);
}
vec3 ikCloudRim(float snow,bool blue) {
    return mix(vec3(.475,.55,.623),vec3(.775,.814,.85),snow)*
           (blue?vec3(.43,.50,.66):vec3(1.));
}
vec3 ikRim(vec3 ray,vec3 sun,bool blue,vec2 wet) {
    return mix(ikClearRim(ray,sun,blue),ikCloudRim(wet.y,blue),clamp(wet.x+wet.y,0.,1.));
}
// Mie scattering near the horizon is less blue than the upper sky.
// Keep the lower hemisphere at the same radiance as the vanishing ground.
vec3 ikParisClear(vec3 ray,vec3 sun,bool blue) {
    float sunward=clamp(dot(ray,sun),0.,1.);
    float glow=sunward*sunward;
    vec3 pearl=mix(vec3(.758,.751,.741),vec3(.998,.779,.592),glow*glow);
    return mix(ikClearRim(ray,sun,blue),pearl,blue?0.:.82);
}
vec3 ikParisRim(vec3 ray,vec3 sun,bool blue,vec2 wet) {
    return mix(ikParisClear(ray,sun,blue),ikCloudRim(wet.y,blue),clamp(wet.x+wet.y,0.,1.));
}
// Approximate extinction along the ray at its mean height. A high
// viewpoint sees through less of the dense surface layer. Only the
// diffuse upper sky, never the solar disc, contributes to in-scattering.
float ikExtinction(float metres,float middle,vec2 wet,bool blue,int region) {
    float h=max(0.,middle);
    float low=exp2(-h*(region==2?.006:.014));
    float base=region==2?.00063:region==1?.000308:.000376;
    float dense=mix(.59,1.,low);
    float coefficient=base*dense*(blue?.93:1.) + dot(wet,vec2(.00154,.00203))*(.74+.26*low);
    return 1.-exp2(-1.442695*max(0.,metres-9.)*coefficient*smoothstep(9.,68.,metres));
}
vec3 ikAir(vec3 rgb,vec3 ray,vec3 sun,bool blue,vec2 wet,int region,
           float dist,float middle,float endFade) {
    float amount=ikExtinction(dist,middle,wet,blue,region);
    vec3 rim=region==1?ikParisRim(ray,sun,blue,wet):ikRim(ray,sun,blue,wet);
    // Air above the roofs is cooler than the narrow horizon band. Keep
    // real steel, glass and masonry colours visible through clear air.
    float slope=smoothstep(.008,.22,ray.y);
    vec3 scatter=rim*mix(vec3(.864,.903,.924),vec3(.635,.736,.852),slope);
    scatter=mix(scatter,rim,.72*clamp(wet.x+wet.y,0.,1.));
    return mix(mix(rgb,scatter,amount),rim,endFade);
}
float ikCityFade(float distanceM,float altitude,int region) {
    float limit=region==1?5730.:min(5210.,2920.+abs(altitude)*1.85);
    return smoothstep((region==1?.905:.66)*limit,limit,distanceM);
}
// Optical transition at the *scenery* perimeter, not the pilot's geofence.
// The north apron extends the terrain behind Clignancourt by 768 m. Ease
// into the overlap to avoid projecting the tile corners into the sky.
float ikParisMist(vec2 p,float dist,vec2 wet) {
    float apron=smoothstep(1536.,2640.,p.x)*(1.-smoothstep(5080.,6144.,p.x));
    float north=4096.+768.*apron;
    vec2 gap=min(p+vec2(2048.,north),vec2(10240.,4096.)-p);
    float edge=min(gap.x,gap.y);
    // Keep detail close to the camera. Longer sight lines traverse more
    // of the damp boundary layer, especially during rain and snow.
    float spread=clamp(dist*1.14,56.,1310.)*(1.+dot(wet,vec2(.21,.32)));
    float fade=1.-smoothstep(10.,spread,edge);
    // Secondary layer above the sloping roofs north of the Butte. Attenuate
    // simplified towers gradually, even from the closest legal viewpoint.
    float valley=smoothstep(4340.,4820.,-p.y)*apron*smoothstep(90.,360.,dist);
    return 1.-(1.-fade*fade*(2.-fade))*(1.-.78*valley);
}
// The new ground is partitioned into real road and pavement polygons.
// Keep their joints stable at grazing angles without wrapping the old atlas.
vec3 ornanoFinish(vec3 paint,vec2 p,int kind,float dist) {
    vec2 k=p*.5;
    vec2 f=abs(fract(k)-.5);
    vec2 w=clamp(fwidth(k),vec2(.0001),vec2(.5));
    vec2 joint=1.-smoothstep(vec2(.003),vec2(.006)+w,f);
    float seam=max(joint.x,joint.y)*(1.-smoothstep(.055,.32,max(w.x,w.y)));
    float fleck=sin(p.x*.431+p.y*.037)*sin(p.y*.82-p.x*.17)+.52*cos(p.y*1.6+p.x*.2);
    float strength=1.-smoothstep(36.,127.,dist);
    return paint*(1.+strength*((kind==4?.074:.036)*fleck-(kind==2?.115:0.)*seam));
}
// Roof tone and wall colour come from the same lot. A zero mean identifies
// the older IKB1 mesh. No texture reads or sharp speculars in the far field.
vec3 ikBlockColour(vec3 stone,vec3 pos,vec3 ray,vec3 sun,bool blue,vec2 wet,vec2 tone){
    // Shared vertices keep the distant mesh small. Recover one normal per
    // visible face and attenuate window rhythms below a pixel footprint.
    vec3 dp=cross(dFdx(pos),dFdy(pos));
    vec3 n=dp*inversesqrt(max(dot(dp,dp),1.e-12));
    n=dot(n,ray)>0.?-n:n;
    float sunlit=max(dot(sun,n),0.)*(1.-clamp(wet.x+wet.y,0.,1.));
    float roof=smoothstep(.22,.62,abs(n.y));
    vec3 zinc=tone.x>0.?vec3(tone.x)+tone.y*vec3(.5,0.,-.5):
                        vec3(.417,.452,.508)+.46*(stone-.735);
    vec3 base=mix(stone,zinc,roof);
    vec2 grid=vec2(dot(pos.xz,vec2(n.z,-n.x))/3.05,pos.y/3.22);
    // Derivatives of world position are more stable than derivatives of
    // a per-triangle normal on the silhouettes of adjacent buildings.
    float coverage=1.-smoothstep(.15,.80,max(length(fwidth(pos.xz)),fwidth(pos.y))/3.);
    // Landmark meshes already distinguish roof, glazing and stone. Do
    // not draw a generic apartment window pattern on a spire or a dome.
    if(tone.x<0.)
        return stone*(blue?.77+.22*roof:.63+.55*sunlit+.13*roof);
    vec2 panes=abs(fract(grid)-.5);
    float opening=(1.-smoothstep(.14,.23,panes.x))*(1.-smoothstep(.23,.30,panes.y));
    float window=mix(.19,opening,coverage)*(1.-roof);
    base*=1.-.52*window;
    base*=blue ? .77+.22*roof : .63+.55*sunlit+.13*roof;
    if(blue) {
        float lit=step(.73,fract(dot(floor(grid),vec2(.618,.733))+stone.x*12.));
        base+=vec3(.94,.58,.21)*window*mix(.24,lit,coverage);
    }
    return base;
}
vec3 ikBackdrop(vec3 base,vec2 xz,vec3 ray,vec3 sun,bool blue,vec2 wet,float dist,float height) {
    vec3 rgb=base*(blue?vec3(.32,.355,.454):vec3(.895,.86,.848));
    rgb=mix(rgb,base*vec3(.75,.79,.87),wet.x*.54);
    rgb=mix(rgb,blue?vec3(.34,.38,.48):vec3(.799,.81,.82),wet.y*.88);
    return ikAir(rgb,ray,sun,blue,wet,1,dist,height,max(ikCityFade(dist,height,1),ikParisMist(xz,dist,wet)));
}
)GL";
} // namespace ik
