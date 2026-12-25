// XYZ are the existing SurfaceMaps detail layer, target perceptual roughness
// and metal fraction. W scales the measured relief. The map colour remains
// the albedo, including the aerial tint of each surveyed roof pitch.
vec4 parisFinish(int mat,int tag) {
    if(mat==10 || mat==16) {
        int finish=tag&7; // independent of dormers, skylight count and survey flag
        if(finish==1) return vec4(12.f,.69f,0.f,.85f); // clay
        if(finish==2) return vec4(9.f,.54f,0.f,.39f);  // slate
        if(finish==4) return vec4(9.f,.83f,0.f,.74f);  // concrete terrace
        return vec4(14.f,.46f,.38f,.46f);              // weathered zinc
    }
    int style=tag&15; // the next bit adds a shop, not a change of masonry
    if(style==3 || style==8) return vec4(13.f,.79f,0.f,.90f);
    if(style==2) return vec4(9.f,.86f,0.f,.32f);       // plaster
    if(style>=4 && style<=6) return vec4(9.f,.67f,0.f,.48f);
    return vec4(9.f,.75f,0.f,.86f);
}

vec4 districtDetail(vec4 texel,vec4 finish) {
    vec2 g=mix(vec2(128.f/255.f),vec2(texel.x,texel.y),finish.w);
    // Keep local variation from the scan without turning the dark slate
    // into specular metal, or baking a second diffuse colour into the wall.
    float r=mix(finish.y,texel.z,.31f);
    return vec4(g,r,mix(1.f,texel.w,finish.w));
}

// Same local pitch axes as plane_uv() in tools/paris_pack.py. A normal
// expressed in world XZ instead would light opposite pitches incorrectly.
vec3 pitchNormal(vec3 n,vec4 detail) {
    vec3 across=abs(n.y)>.999f ? vec3(1.f,0.f,0.f) : normalize(vec3(n.z,0.f,-n.x));
    vec3 along=cross(n,across);
    vec2 slope=(vec2(detail.x,detail.y)-128.f/255.f)*1.14f;
    return normalize(n+across*slope.x+along*slope.y);
}

// Reuse the same 42–75 m shelf for direct light, glints and reflections.
// In the mirror the original broad response is used at every distance.
float districtWeight(float dist,bool reflected) {
    return reflected ? 0.f : 1.f-smoothstep(42.f,75.f,dist);
}

// Perth uses the same dielectric glass and painted bodywork palette for
// cars parked in the district mesh as for the instanced moving vehicles.
vec2 perthFinish(int mat) {
    if(mat==13) return vec2(.36f,.26f);
    if(mat==9) return vec2(.51f,.46f);
    return vec2(.34f,0.f);
}
