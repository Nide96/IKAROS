#version 450
layout(set=2,binding=0) uniform sampler2D presentImage;
layout(set=2,binding=1) uniform sampler2D previousImage;
struct VehicleSample {
    vec4 flow;
    vec4 bounds;
};
layout(std140,set=3,binding=0) uniform TemporalFrame {
    mat4 previousClip;
    vec4 extent; // width, height, reciprocal width, reciprocal height
    vec4 filterState; // enabled, weight, elapsed time, adaptive detail
    vec4 waterPlane;
    VehicleSample vehicles[6];
};
#ifdef IK_HISTORY_ONLY
layout(location=0) out vec4 history;
#else
layout(location=0) out vec4 displayed;
layout(location=1) out vec4 history;
#endif

// Only tracked body pixels take this path. The estimate is valid near the
// projected centre and only when the old pixel belonged to the matching
// vehicle. Resolve can mix tags at a silhouette, so check both limits.
vec3 vehicleHistory(vec2 uv, vec4 now, int slot) {
    vec4 motion=vehicles[slot].flow;
    if(motion.w<=0.) return now.rgb;
    vec4 bounds=vehicles[slot].bounds;
    vec2 offset=(uv-bounds.xy)*extent.xy;
    if(dot(offset,offset)>bounds.z) return now.rgb;
    vec2 prev=uv+motion.xy;
    if(any(greaterThan(abs(prev-.5),.5-.5*extent.zw))) return now.rgb;
    vec4 past=textureLod(previousImage,prev,0.);
    if(abs(past.a*255.-motion.z)>.2) return now.rgb;
    vec3 delta=abs(now.rgb-past.rgb);
    float change=max(delta.x,max(delta.y,delta.z));
    if(change>=.18) return now.rgb;
    vec3 a=textureLodOffset(presentImage,uv,0.,ivec2(1,0)).rgb;
    vec3 b=textureLodOffset(presentImage,uv,0.,ivec2(-1,0)).rgb;
    vec3 c=textureLodOffset(presentImage,uv,0.,ivec2(0,1)).rgb;
    vec3 d=textureLodOffset(presentImage,uv,0.,ivec2(0,-1)).rgb;
    vec3 lo=min(now.rgb,min(min(a,b),min(c,d)));
    vec3 hi=max(now.rgb,max(max(a,b),max(c,d)));
    float w=min(.56,exp(-37.*filterState.z))*motion.w*(1.-smoothstep(.035,.18,change));
    return mix(now.rgb,clamp(past.rgb,lo,hi),w);
}

// SDL GPU does not resolve multisample depth. RGBA8 alpha code 1 is the
// water plane, 249..254 are tracked cars and 0/255 exclude other actors
// and the sky. The remaining range carries logarithmic eye depth.
vec3 resolve(vec2 uv, vec4 now) {
    if(filterState.x==0. || now.a>=254.5/255. || now.a<=.5/255.) return now.rgb;
    if(now.a>=248.5/255.) return vehicleHistory(uv,now,int(now.a*255.+.5)-249);
    vec2 ndc=(uv-vec2(.5))*vec2(2.,-2.);
    bool water=now.a<1.5/255.;
    float d;
    if(water) {
        float dy=dot(waterPlane.xyz,vec3(ndc,1.));
        if(abs(dy)<1.e-6 || filterState.z>.065) return now.rgb;
        d=waterPlane.w/dy;
        if(d<=.038) return now.rgb;
    } else d=exp2(18.*now.a-5.);
    vec4 clip=previousClip*vec4(ndc*d,d,1.);
    if(clip.w<=.038) return now.rgb;
    vec2 prev=clip.xy/clip.w*vec2(.5,-.5)+.5;
    if(any(greaterThan(abs(prev-.5),.5-.5*extent.zw))) return now.rgb;
    vec2 travel=(prev-uv)*extent.xy;
    float speed2=dot(travel,travel);
    // At 12 pixels of travel the water history already has zero weight.
    // Reject it before fetching the old frame.
    if(speed2>=(water ? 144. : 2304.)) return now.rgb;

    vec4 past=textureLod(previousImage,prev,0.);
    // One quantisation step corresponds to about 5% in eye distance.
    // Avoid reusing a surface that has become visible behind an occluder.
    float error=0.;
    if(water) {
        // Never pull a bank, boat or newly occluded surface into the water.
        if(abs(past.a*255.-1.)>.2) return now.rgb;
    } else {
        error=abs(exp2(18.*past.a-5.)/clip.w-1.);
        if(error>.081 || past.a<=1.5/255. || past.a>=248.5/255.) return now.rgb;
    }
    vec3 delta=abs(now.rgb-past.rgb);
    float change=max(delta.x,max(delta.y,delta.z));
    if(change>=(water ? .30 : .36)) return now.rgb;

    vec3 a=textureLodOffset(presentImage,uv,0.,ivec2(1,0)).rgb;
    vec3 b=textureLodOffset(presentImage,uv,0.,ivec2(-1,0)).rgb;
    vec3 c=textureLodOffset(presentImage,uv,0.,ivec2(0,1)).rgb;
    vec3 e=textureLodOffset(presentImage,uv,0.,ivec2(0,-1)).rgb;
    vec3 lo=min(now.rgb,min(min(a,b),min(c,e)));
    vec3 hi=max(now.rgb,max(max(a,b),max(c,e)));
    if(water) {
        // Short, clamped history and no sharpening for animated normals.
        // At speed a reflected skyline moves independently of the surface.
        float w=min(.68,exp(-29.*max(filterState.z,0.)));
        w*=(1.-smoothstep(.75,12.,sqrt(speed2)))*(1.-smoothstep(.065,.30,change));
        return mix(now.rgb,clamp(past.rgb,lo,hi),w);
    }
    float weight=filterState.y*(1.-smoothstep(.028,.081,error));
    weight*=1.-smoothstep(.085,.36,change);
    weight*=1.-smoothstep(2.,48.,sqrt(speed2));
    // Compensate only for fractional-pixel resampling and clamp both
    // history and sharpening to the present colour neighbourhood.
    vec2 phase=fract(travel);
    vec2 loss=phase*(1.-phase);
    vec3 detail=loss.x*(2.*now.rgb-a-b)+loss.y*(2.*now.rgb-c-e);
    float sharpen=.27;
    if(filterState.w>.5) {
        // A railing or a needle changes sign on both sides. A silhouette
        // normally changes on only one side. Retain the crisp step edge,
        // damp the subpixel impulse and distrust old samples at occlusions.
        const vec3 luma=vec3(.2126,.7152,.0722);
        float y=dot(now.rgb,luma);
        vec2 left=vec2(dot(a,luma),dot(c,luma))-y;
        vec2 right=vec2(dot(b,luma),dot(e,luma))-y;
        vec2 ridges=max(left*right,vec2(0.));
        vec2 strength=smoothstep(vec2(.00022),vec2(.009),ridges);
        float fine=max(strength.x,strength.y);
        float motion=smoothstep(.012,.85,speed2)*(1.-smoothstep(20.,48.,sqrt(speed2)));
        float adapt=motion*smoothstep(.03,.16,dot(hi-lo,luma));
        float trust=(1.-smoothstep(.025,.071,error))*(1.-smoothstep(.16,.36,change));
        // No extra texture reads. A filter at rest or during a reset leaves
        // the input unchanged. Never extrapolate beyond the local palette.
        weight=mix(weight,.90*trust,adapt*(.62+.34*fine));
        sharpen*=1.-adapt*(.77+.23*fine);
        // Resolve both axes continuously. Picking the strongest axis per
        // frame flickers at the crossings of railings and in leaf clusters.
        vec3 impulse=strength.x*(2.*now.rgb-a-b)+strength.y*(2.*now.rgb-c-e);
        now.rgb-=impulse*(.129*adapt);
    }
    return clamp(mix(now.rgb,clamp(past.rgb,lo,hi),weight)+sharpen*weight*detail,lo,hi);
}

void main() {
    vec4 now=texelFetch(presentImage,ivec2(gl_FragCoord.xy),0);
    vec3 rgb=resolve(gl_FragCoord.xy*extent.zw,now);
#ifndef IK_HISTORY_ONLY
    displayed=vec4(rgb,1.);
#endif
    history=vec4(rgb,now.a);
}
