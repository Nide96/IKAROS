// Squared longest axis of the projected pixel ellipse. Taking the longer
// screen derivative alone underestimates oblique footprints during a roll.
float majorSpan2(vec2 dx,vec2 dy) {
    float xx=dot(dx,dx), yy=dot(dy,dy), xy=dot(dx,dy);
    return .5f*(xx+yy+sqrt((xx-yy)*(xx-yy)+4.f*xy*xy));
}

// Intersect the two image differentials with Y=0 analytically. We take
// derivatives of the resulting wave slopes, so this must not use dFdx/dFdy.
float waterFootprint(vec3 right,vec3 up,vec3 v,float metres) {
    float vy=abs(v.y)<.00001f ? (v.y<0.f ? -.00001f : .00001f) : v.y;
    vec2 incidence=vec2(v.x,v.z)/vy;
    vec2 dx=vec2(right.x,right.z)-right.y*incidence;
    vec2 dy=vec2(up.x,up.z)-up.y*incidence;
    return metres*sqrt(majorSpan2(dx,dy));
}

// Derivative of the reflection limiter at a fixed bank height. Differencing
// the sampling centre across a bank would differentiate fwidth(gap) twice.
vec2 bendGradient(vec2 delta,vec2 axis,float damping) {
    return damping*(delta-axis*dot(axis,delta));
}

// A visible crest may still fold the mirror: its angular displacement
// can move a reflected edge by many texels between adjacent screen rays.
// Attenuate each frequency band according to its slope change per unit
// screen distance. Use metres per viewport, not metres per raster pixel,
// so that changing the internal resolution cannot straighten the water.
vec3 riverCoherence(float metresPerViewport) {
    vec3 rate=metresPerViewport*vec3(.0085f,.037f,.105f);
    return 1.f/sqrt(1.f+rate*rate);
}
