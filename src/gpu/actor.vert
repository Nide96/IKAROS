#version 450
// Near trains must rasterize at identical depths in both passes.
invariant gl_Position;
layout(location=0) in vec3 localPos;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;
layout(location=3) in float kind;
layout(location=4) in vec4 pivot;
layout(location=5) in vec4 axis;
// Shared by the colour pass and the moving solar map. Walkers and
// bicycles already arrive in world coordinates with the identity pose.
vec3 worldPosition(vec3 p) {
    return pivot.xyz+vec3(axis.z,0.,-axis.x)*p.x+vec3(0.,p.y,0.)+axis.xyz*p.z;
}
// ParisTraffic::wheelPose. The fractional turn rolls both axles and
// the whole turns carry the signed steering angle and indicator state.
int wheelCode() { return int(max(0.,pivot.w)*.15915494309); }
void wheelRotation(inout vec3 p,inout vec3 normalAtWheel,int material) {
    bool vintage=kind==6.25 || kind==7.25;
    vec2 hub=vec2(-.47,(material==6?1.:-1.)*(vintage?1.20:1.29));
    float r=cos(pivot.w),s=sin(pivot.w);
    mat2 wheel=mat2(r,s,-s,r);
    p.yz=hub+wheel*(p.yz-hub);
    normalAtWheel.yz=wheel*normalAtWheel.yz;
    int code=wheelCode();
    if(material==6 && code>=2) {
        float yaw=.01*float((code-2)%25-12);
        float c=cos(yaw),sine=sin(yaw);
        mat2 steering=mat2(c,-sine,sine,c);
        vec2 axle=vec2(sign(p.x)*(vintage?.63:.8475),hub.y);
        p.xz=axle+steering*(p.xz-axle);
        normalAtWheel.xz=steering*normalAtWheel.xz;
    }
}
#ifdef IK_ACTOR_DEPTH
layout(std140,set=1,binding=0) uniform Caster { mat4 vp; };
void main() {
    int material=int(kind+.5);
    // Exclude contact discs, festive lights, translucent smoke and halos.
    // Materials 13-15 are solid hull paint, trim and dressed stone.
    if(material==5 || (material>=8 && (material<13 || material>15))) {
        gl_Position=vec4(0.,0.,-1.,1.);
        return;
    }
    vec3 p=localPos;
    vec3 wheelNormal=normal;
    if(material==6 || material==7) wheelRotation(p,wheelNormal,material);
    gl_Position=vp*vec4(worldPosition(p),1.);
}
#else
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(location=0) out vec3 pos;
layout(location=1) out vec3 n;
layout(location=2) out vec3 c;
layout(location=3) flat out int surface;
layout(location=4) flat out float brake;
layout(location=5) flat out int vehicle;
layout(location=6) flat out float roadFade;
layout(location=7) out vec4 seat;
// Opaque tinted windows. Project the eye ray onto the nearer seat row in
// local metres. Keep the denominator for perspective-correct interpolation.
vec4 seatProjection(float tag,vec3 p,vec3 camera) {
    bool side=tag==1.25 || tag==1.4375;
    bool high=tag>1.3;
    if(side) {
        p=p.zyx;
        camera=camera.zyx;
    }
    float plane=side?sign(p.z)*.4:(p.z>0.?(high?.83:.25):(high?-1.31:-.91));
    float z=(camera.z-p.z)*sign(p.z);
    vec2 uv=(p.xy*(camera.z-plane)+camera.xy*(plane-p.z))*sign(p.z);
    if(side) uv.x+=(high?.24:.33)*z;
    uv.y-=z*(high?.408:.294);
    return vec4(uv,z,side?(high?1.07:.58):.4);
}

void main() {
    surface=int(kind+.5);
    vehicle=0;
    roadFade=0.;
    seat=vec4(0.);
    c=tint;
    vec3 p=localPos;
    n=normal;
    if(surface==9 || surface==10) {
        // IKX1. Use the same endpoints for both eyes of the river reflection.
        // Scale the wire only. Stars and lanterns retain their physical size.
        vec3 span=axis.xyz;
        vec2 along=dot(span.xz,span.xz)>.01 ? normalize(span.xz) : vec2(1.,0.);
        pos=pivot.xyz+span*normal.x+vec3(along.x*p.x,p.y,along.y*p.x)
            +vec3(-along.y,0.,along.x)*p.z;
        n=vec3(0.,1.,0.);
        brake=0.;
        if(surface==10) {
            // Different palettes per block, stable as lamps enter the view.
            bool cold=axis.w==1.;
            if(tint.g<.13 && axis.w>=2.) c=vec3(.39,.84,1.);
            else if(cold) c=mix(tint,vec3(.52,.81,1.),.62);
            float pulse=.93+.07*sin(eyeTime.w*1.52+pivot.w-normal.x*7.5);
            c*=pulse;
            surface=8;
        } else surface=0;
        gl_Position=vp*vec4(pos,1.);
        return;
    }
    // At long range the road mesh has no rotating wheels. A negative
    // wheel angle supplies the same coverage to all triangles of the car.
    roadFade=max(0.,-pivot.w);
    if(surface==6||surface==7) {
        wheelRotation(p,n,surface);
    }
    // Pedestrian vertices are already animated in world space. Their
    // transform is the identity. Cars follow the road grade in axis.y.
    vec3 side=vec3(axis.z,0.,-axis.x);
    pos=worldPosition(p);
    // The M2 coping, warning strip and paint rise 18, 26 and 16 mm
    // above the tiles. Follow a smooth envelope over the boarding area
    // so the contact does not vanish into the raised dots mid-stride.
    // Station frames and heights match paris_ligne2/{axis,stations}.py.
    if(surface==5 && abs(normal.y+.6)<.001 && options.x==1.) {
        bool west=pos.x<4800.;
        vec3 local=pos-(west?vec3(4473.,39.38,-2962.41):vec3(5198.5,33.42,-3022.64));
        vec2 lateral=west?vec2(.10147,.99484):vec2(-.01410,.99990);
        float edge=abs(dot(local.xz,lateral))-3.335;
        if(abs(local.x)<(west?41.:39.) && abs(local.y-.93)<.12 && edge<5.) {
            float apron=smoothstep(-.39,.06,edge)*(1.-smoothstep(.97,1.56,edge));
            float plane=.910+.026*apron;
            pos.y+=mix(local.y-.018,plane,smoothstep(-.39,.06,edge))-local.y;
            // Surface 5 never carries vehicle seats. Reuse an interpolant
            // only for these transparent, depth-read-only silhouettes.
            seat.w=apron;
        }
    }
    if(surface==1 && kind>1.) {
        vec3 delta=eyeTime.xyz-pivot.xyz;
        float z=dot(delta.xz,axis.xz);
        seat=seatProjection(kind,p,vec3(dot(delta,side),delta.y-axis.y*z,z));
    }
    n=side*n.x+vec3(0.,n.y,0.)+vec3(axis.x,0.,axis.z)*(n.z-axis.y*n.y);
    // VehicleMotion::encode packs a one-based slot above the brake level.
    vehicle=int(max(0.,axis.w)*.5);
    brake=axis.w-2.*float(vehicle);
    // Builder::m2Glass and m2Insert. Keep passenger glass separate from
    // windscreens and upholstery. Reuse the road seat varying for the
    // longitudinal coordinate, height and local eye ray in metres.
    if(sunLight.w>1.5 && (kind==.875 || kind==.375)) {
        surface=16;
        vec3 delta=pos-eyeTime.xyz;
        // The narrow door leaves slide independently. Never attach a
        // projected grab rail to them or to the vestibule partition.
        float depth=abs(localPos.x)>.1 ? abs(dot(delta,side)) : 0.;
        seat=vec4(localPos.zy,dot(delta,axis.xyz),depth);
    } else if(kind==8.25 && sunLight.w<1.5) {
        // Festoon glass takes sunlight during the day.
        surface=0;
        c=vec3(.67,.635,.55);
    } else if(kind==2.25) {
        int code=wheelCode();
        bool on=code>=27 && (code>=52)==(localPos.x>0.);
        surface=3;
        if(brake>=0.) brake=on?1.:0.;
        c*=on?.94:.14;
    } else if(kind==3.25)
        c*=mix(.12,1.,smoothstep(.06,.68,brake));
    gl_Position=vp*vec4(pos,1.);
}
#endif
