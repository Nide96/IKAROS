// Opaque ground pixels already passed the scene depth test. Evaluate lights
// on that geometry so there are no decals suspended over slopes or quays.
struct RoadSource { vec4 source; vec4 axis; };
// SDL places fragment storage buffers immediately after the 14 samplers.
layout(std140,set=2,binding=14) readonly buffer RoadGrid {
    vec4 originPower; // xz origin, intensity, rain
    uvec4 starts[577];
    RoadSource sources[];
} roadGrid;

vec3 roadLights(vec3 point,vec3 viewRay,float distanceToEye,float roadGloss,vec3 baseColor,vec3 bare) {
    vec4 grid=roadGrid.originPower;
    float shadow=0., track=0.;
    ivec2 tile=ivec2(floor((point.xz-grid.xy)*.125));
    if(any(lessThan(tile,ivec2(0))) || any(greaterThanEqual(tile,ivec2(48)))) return vec3(0.);
    int i=tile.y*48+tile.x;
    uint begin=roadGrid.starts[i>>2][i&3];
    uint end=roadGrid.starts[(i+1)>>2][(i+1)&3];
    if(begin==end) return vec3(0.);
    vec3 result=vec3(0.);
    float wet=grid.w*(.59+.41*clamp(roadGloss,0.,1.));
    // Warm bounce from the snow stays in the lamp's measured footprint.
    vec3 lampTint=vec3(1.,.61,.268)+vec3(.18,.069,.012)*(effects.w*options.w);
    vec3 reflected=viewRay*vec3(1.,-1.,1.);
    for(uint j=begin;j<end;++j) {
        vec4 pivot=roadGrid.sources[j].source;
        vec3 d=point-pivot.xyz;
        if(pivot.w< -2.5) {
            float radius=roadGrid.sources[j].axis.x;
            float falloff=max(0.,1.-length(d.xz)/radius);
            float pool=falloff*falloff*(1.-smoothstep(.24,1.1,abs(d.y)));
            result+=vec3(.62,.304,.083)*pool;
        } else if(pivot.w< -1.5) {
            // Recover some asphalt through compacted snow. Segment height
            // separates the tracks from any crossing bridge or pavement.
            vec4 axis=roadGrid.sources[j].axis;
            float t=clamp(dot(d.xz,axis.xz),-axis.w,axis.w);
            vec3 off=d-axis.xyz*t;
            if(abs(off.y)>.29) continue;
            float r2=dot(off.xz,off.xz);
            float rut=1.-smoothstep(.007,.067,r2);
            float slush=1.-smoothstep(.04,.23,r2);
            track=max(track,(.54*rut+.19*slush)*(1.-smoothstep(.10,.29,abs(off.y))));
        } else if(pivot.w<0.) {
            if(grid.z<=0.) continue;
            // IKL1 records bulb heights. Suppress spill above a lamp or
            // onto a much lower road under the same bridge.
            float r2=dot(d.xz,d.xz);
            float h=-d.y;
            if(r2>=144. || h<1. || h>=16.) continue;
            float pool=max(0.,1.-r2/144.)/(1.+.052*r2+.012*h*h);
            pool*=smoothstep(1.,2.55,h)*(1.-smoothstep(12.,16.,h));
            float highlight=max(0.,-dot(d,reflected)*inversesqrt(dot(d,d)));
            highlight*=highlight;
            highlight*=highlight;
            highlight*=highlight;
            result+=lampTint*pool*(.223+wet*.72*highlight*highlight);
        } else {
            // Same +Z nose and sloped longitudinal axis as actor.vert.
            // Road height on each IKS trajectory is 80 cm below the pivot.
            vec4 unitAxis=roadGrid.sources[j].axis;
            float longitudinal=dot(d.xz,unitAxis.xz);
            float error=abs(d.y+.80-longitudinal*unitAxis.y);
            if(error>=1.12) continue;
            float contact=1.-smoothstep(.38,1.12,error);
            float across=dot(d.xz,vec2(unitAxis.z,-unitAxis.x));
            // Follow the car between static sun-map refreshes. The same
            // vertical test prevents a bridge from shading the road below.
            bool vintage=unitAxis.w>=4.;
            float body=unitAxis.w-(vintage?4.:0.);
            bool parked=body>=2.;
            float hatch=body-(parked?2.:0.);
            vec2 q=abs(vec2(longitudinal,across));
            vec2 edge=max(q-(vintage?vec2(1.39,.49):vec2(1.63-.15*hatch,.65)),vec2(0.));
            vec2 tire=q-(vintage?vec2(1.20,.63):vec2(1.33,.79));
            float underbody=.52*(1.-smoothstep(.0,.63,dot(edge,edge)));
            float wheels=.21*(1.-smoothstep(.0,.115,dot(tire,tire)));
            shadow=max(shadow,(underbody+wheels)*contact);
            if(parked || grid.z<=0.) continue;
            bool head=longitudinal>=0.;
            float bumper=vintage?(head?1.67:1.805):2.198-hatch*(head?.14:.22);
            float depthAlong=abs(longitudinal)-bumper;
            float reach=head?17.:5.;
            if(depthAlong<0. || depthAlong>reach) continue;
            float spread=.43+(head?.227:.31)*depthAlong;
            float socket=vintage?(head?.495:.54):.57;
            float strip=abs(across)-socket;
            if(abs(strip)>spread) continue;
            float falloff=1.-smoothstep(.08*spread,spread,abs(strip));
            float beam=falloff*smoothstep(.0,head?1.8:.65,depthAlong)*
                       (1.-smoothstep(.12*reach,reach,depthAlong));
            // Wet specular streaks follow the two individual light units.
            // Only the side facing the observer can reflect into the lens.
            float height=vintage?(head?.045:.28):.061;
            vec3 fromBulb=d-sign(longitudinal)*unitAxis.xyz*bumper+vec3(0.,height,0.);
            fromBulb.xz-=sign(across)*vec2(unitAxis.z,-unitAxis.x)*socket;
            float spec=max(0.,-dot(fromBulb,reflected)*inversesqrt(max(.001,dot(fromBulb,fromBulb))));
            spec*=spec;
            spec*=spec;
            spec*=spec;
            vec3 lamp=head?vec3(.286,.285,.255):vec3(.178,.019,.005)*(1.+1.9*pivot.w);
            result+=lamp*contact*beam*(1.+wet*2.74*spec*spec);
        }
    }
    vec3 clearing=(bare-baseColor)*track;
    return (result*grid.z+clearing*(1.-shadow)-baseColor*shadow)*(1.-smoothstep(130.,174.,distanceToEye));
}
