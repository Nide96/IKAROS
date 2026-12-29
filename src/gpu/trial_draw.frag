#version 450
layout(location=0) in vec3 local;
layout(location=1) in vec3 surface;
layout(location=2) in vec3 sight;
layout(location=3) in vec3 dye;
layout(location=4) flat in vec4 signal;
layout(location=0) out vec4 color;

void main() {
    vec3 n=normalize(surface);
    vec3 ray=normalize(sight);
    float rim=1.-abs(dot(n,ray));
    if(signal.z<0.) {
        // Opacity is set by the separate color blend state. Mark moving
        // samples as excluded from history, never as logarithmic depth.
        color=vec4(mix(dye,vec3(.69,1.,.98),.47*rim*rim),1.);
        return;
    }
    // Blue marks lead through turns. Gold records a split, mint starts the clock.
    vec3 led=signal.x<0. ? vec3(.24,.74,1.) : mix(vec3(1.,.63,.085),vec3(.08,.99,.80),signal.x);
    vec3 edge=vec3(.053,.081,.115)+vec3(.075,.11,.14)*rim;
    // The inner wall and front lens share a continuous light strip.
    // Fade bevel details as the housing becomes subpixel in the FPV lens.
    float radius=length(local.xy);
    float footprint=max(fwidth(radius),.0001);
    float lens=1.-smoothstep(.017,.029,abs(radius-1.046));
    lens=max(lens,.82*(1.-smoothstep(1.002,1.013,radius)));
    vec3 head=mix(led,vec3(1.),.29*(1.-smoothstep(0.,.019,abs(radius-1.047))));
    vec3 ring=mix(edge,head,lens);
    ring=mix(ring,led,smoothstep(.011,.070,footprint));
    // Four cardinal inlays and a separate chevron at the next gate.
    float axis=min(abs(local.x),abs(local.y));
    float tick=1.-smoothstep(.040,.054,axis);
    ring=mix(ring,vec3(.99,.97,.88),.95*tick*(1.-smoothstep(.02,.06,footprint)));
    if(dye.x>.5)
        ring=mix(led,vec3(1.),.43);
    ring*=mix(.60,1.,signal.y);
    if(signal.z>2.5) ring*=.54; // reflected housing below the pilot's target
    // Mirrors require height; opaque TAA uses the same depth encoding as
    // architecture. Timing gates are fixed world geometry.
    float alpha=1.;
    if(signal.z>1.5)
        alpha=clamp(12.*(sight.y+signal.w)*gl_FragCoord.w,0.,1.);
    else if(signal.z>.5)
        alpha=clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.);
    color=vec4(ring,alpha);
}
