// Fragment slot 1 is shared by the cities, the lake and moving receivers.
layout(std140,set=3,binding=1) uniform LightField {
    mat4 nearSunVP;
    vec4 probeGrid;   // centre XZ, inverse inner and outer widths
    vec4 probeParams; // height range, height fade, strength, wall offset
};

// Fixed world-space diffuse irradiance. Move wall samples toward the street.
// The horizon bake also stores ground altitude. A roof or a high bridge
// gradually escapes the occlusion measured down at street level.
vec3 skyTransfer(vec3 p,vec3 N,float dist) {
    if(dist>=400.) return vec3(1.);
    vec2 delta=p.xz+N.xz*probeParams.w-probeGrid.xy;
    vec2 uv=delta*probeGrid.z;
    float edge=max(abs(uv.x),abs(uv.y));
    vec4 irradiance;
    if(edge<.49) irradiance=textureLod(bounceMap,vec3(.5+uv,0.),0.);
    float weight=1.-smoothstep(230.,400.,dist);
    if(edge>.40) {
        vec2 outer=delta*probeGrid.w;
        vec4 farField=textureLod(bounceMap,vec3(.5+outer,1.),0.);
        if(edge>=.49) irradiance=farField;
        else irradiance=mix(irradiance,farField,smoothstep(.40,.49,edge));
        weight*=1.-smoothstep(.46,.5,max(abs(outer.x),abs(outer.y)));
    }
    float above=abs(p.y-irradiance.a*probeParams.x);
    weight*=1.-smoothstep(2.,probeParams.y,above);
    // Existing ambient palettes are display-referred, the bake is linear.
    return sqrt(mix(vec3(1.),irradiance.rgb,weight*probeParams.z));
}

float nearVisibility(vec3 p,vec3 N) {
    float cosine=dot(N,sunLight.xyz);
    vec3 facing=cosine<0.?-N:N;
    vec3 offset=facing*(.012+.043*(1.-abs(cosine)));
    vec3 q=(nearSunVP*vec4(p+offset,1.)).xyz;
    q=vec3(.5+q.x*.5,.5-q.y*.5,q.z-.000008);
    // Adjust each tap to the local receiver plane. Vulkan's depth is
    // already [0,1] and the first row of the sampled image is the top.
    vec2 slope=(mat3(nearSunVP)*facing).xy*vec2(48.,-48.);
    slope*=96./(2600.*max(.18,abs(cosine)));
    vec2 a=vec2(.65,.27)/vec2(textureSize(nearShade,0));
    vec2 b=vec2(-a.y,a.x);
    vec3 dx=vec3(a,dot(a,slope)),dy=vec3(b,dot(b,slope));
    float fixedVisibility=.25*(textureLod(nearShade,q+dx,0.)+textureLod(nearShade,q-dx,0.)+
                               textureLod(nearShade,q+dy,0.)+textureLod(nearShade,q-dy,0.));
    // The dynamic map shares the same world texels. Combining visibility
    // with min keeps a cyclist under an arcade from darkening it twice.
    float moving=.25*(textureLod(movingShade,q+dx,0.)+textureLod(movingShade,q-dx,0.)+
                      textureLod(movingShade,q+dy,0.)+textureLod(movingShade,q-dy,0.));
    return min(fixedVisibility,moving);
}

float sceneVisibility(vec3 p,vec3 N,float dist) {
    // At most 14 m of camera motion between updates. The complete blend
    // stays in both footprints; camera rotations never invalidate either.
    bool local=options.y<.5 && dist<32.;
    float detail=1.;
    if(local) {
        detail=nearVisibility(p,N);
        if(dist<=22.) return detail;
    }
    vec3 receiver=p+N*mix(.07,.22,1.-abs(dot(N,sunLight.xyz)));
    vec3 q=(sunVP*vec4(receiver,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    if(edge>1.||q.z<0.||q.z>1.) return 1.;
    q=vec3(.5+q.x*.5,.5-q.y*.5,q.z-.00011);
    float v=textureLod(shade,q,0.);
    if(options.y<.5 && dist<effects.y){
        vec2 dx=vec2(.73,.38)/vec2(textureSize(shade,0));
        vec2 dy=vec2(-dx.y,dx.x);
        float pcf=textureLod(shade,q+vec3(dx,0.),0.)+textureLod(shade,q-vec3(dx,0.),0.)+
                  textureLod(shade,q+vec3(dy,0.),0.)+textureLod(shade,q-vec3(dy,0.),0.);
        v=mix(.2*(v+pcf),v,smoothstep(.53125*effects.y,effects.y,dist));
    }
    v=mix(v,1.,smoothstep(.85,1.,edge));
    return local?mix(detail,v,smoothstep(22.,32.,dist)):v;
}

// Match the distant display palette at a reference incidence of 0.6.
// Linearise the increase above a neutral sky, not a second black image.
// Apply shadow visibility afterwards so half coverage means half energy.
vec3 sunEnergy(vec3 palette) {
    return palette*(vec3(1.06,1.22,1.44)+.6*palette);
}

// Cook-Torrance direct BRDF: GGX distribution, Smith-Schlick masking,
// Schlick Fresnel. The sun palette already contains the Lambert 1/pi.
// Approximate gamma 2 for the existing UNORM assets and scene palette.
vec3 pbrLight(vec3 base,vec3 N,vec3 V,vec3 ambient,vec3 sun,float roughness,float metal,float cavity) {
    vec3 L=sunLight.xyz;
    vec3 h=L+V;
    vec3 H=h*inversesqrt(max(dot(h,h),1.e-6));
    float nl=max(dot(N,L),0.);
    float nv=clamp(dot(N,V),.035,1.);
    float nh=clamp(dot(N,H),0.,1.);
    float vh=clamp(dot(V,H),0.,1.);
    float r=clamp(roughness,.24,.98);
    float a=r*r, a2=a*a;
    float d=nh*nh*(a2-1.)+1.;
    float k=(r+1.)*(r+1.)*.125;
    float spec=a2/(4.*d*d*mix(nl,1.,k)*mix(nv,1.,k));
    vec3 linearBase=base*base;
    vec3 f0=mix(vec3(.04),linearBase,metal);
    float x=1.-vh;
    vec3 F=f0+(1.-f0)*(x*x*x*x*x);
    vec3 diffuse=(1.-F)*(1.-metal)*linearBase;
    // Diffuse sky and a broad environment reflection on metal. Cavity
    // suppresses indirect light only. Limit isolated subpixel sun glints.
    vec3 sky=ambient*ambient*cavity*mix(linearBase,f0,metal);
    vec3 direct=(diffuse+min(F*spec,vec3(3.)))*nl*sun;
    return sqrt(max(vec3(0.),sky+direct));
}
