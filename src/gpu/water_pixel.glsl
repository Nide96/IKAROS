// Squared longest axis of the projected pixel ellipse. Taking the longer
// screen derivative alone underestimates oblique footprints during a roll.
float majorSpan2(vec2 dx,vec2 dy) {
    float xx=dot(dx,dx), yy=dot(dy,dy), xy=dot(dx,dy);
    return .5f*(xx+yy+sqrt((xx-yy)*(xx-yy)+4.f*xy*xy));
}

// XY: symmetric tap displacement in mirror texels. Z: squared mip footprint.
// Diagonalise J*transpose(J) in mirror space. Rotating the screen axes
// leaves this matrix unchanged, even when dx and dy are equally long.
vec3 riverEllipse(vec2 dx,vec2 dy) {
    vec2 x=vec2(dx.x,dy.x), y=vec2(dx.y,dy.y);
    float xx=dot(x,x), yy=dot(y,y), twiceXY=2.f*dot(x,y);
    float diff=xx-yy, split=sqrt(diff*diff+twiceXY*twiceXY);
    float mean=.5f*(xx+yy), minor=max(0.f,mean-.5f*split);
    // Let the mip cover two thirds of the excess stretch and retain
    // the crosswise spread of the old taps. The pair covers the rest.
    float span2=mean+split/6.f+.33f*minor/(1.f+.014f*(mean+.5f*split));
    // Of the two equivalent eigenvectors choose the better conditioned
    // one. Its sign is immaterial because the two taps have equal weight.
    // Radius squared = (split/3)/(1+.02*split), so each tap stays
    // within 4.09 texels and converges to the centre on a circle.
    float primary=split+abs(diff);
    vec2 axis=diff<0.f ? vec2(twiceXY,primary) : vec2(primary,twiceXY);
    vec2 offset=axis*inversesqrt(max(1.e-12f,6.f*primary*(1.f+.02f*split)));
    return vec3(offset,span2);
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

// Broaden only the unresolved part of the reflected image. Keep the calm
// footprint between gusts and retain a hard contact via the shoreline mask.
float riverScatter(vec3 keep,float gust) {
    return (1.62f+1.55f*gust)*(1.f-keep.y)+(.72f+.85f*gust)*(1.f-keep.z);
}

// Integrate a moving wave over a pixel and the shutter independently.
// Relative frequency is signed: flying with a crest keeps it in focus.
// Fade to zero before the first negative lobe of either box filter.
float riverBand(float k,float footprint,float phaseTravel) {
    float pixel=k*footprint;
    return (1.f-smoothstep(.72f,2.65f,pixel))*
           (1.f-smoothstep(.85f,3.8f,abs(phaseTravel)));
}

// Smoothly interpolate four integer lattice values in water coordinates.
// The polynomial permutes residues mod 289. Keeping its arguments small
// also makes adjacent cells agree at their boundary after a long flight.
vec4 riverPermute(vec4 x) {
    x-=289.f*floor(x/289.f);
    vec4 p=x*(34.f*x+1.f);
    return p-289.f*floor(p/289.f);
}
float riverFoamPatch(vec2 point) {
    vec2 grid=floor(point);
    vec2 u=point-grid;
    u=u*u*(3.f-2.f*u);
    vec4 h=riverPermute(grid.x+vec4(0.f,1.f,0.f,1.f));
    h=riverPermute(h+grid.y+vec4(0.f,0.f,1.f,1.f));
    return (mix(mix(h.x,h.y,u.x),mix(h.z,h.w,u.x),u.y)-144.f)/144.f;
}

// The high frequency part of the wash travels with the rotors. Sample
// it in metres from the projected hub, never in screen or city coordinates.
// XY is the normal slope, Z is broken aeration, W is the local wash mask.
vec4 riverJet(vec2 delta,float t,float footprint,float shutter,float radius,float strength,
              vec2 velocity,vec2 rightAxis,float arm,vec4 loads) {
    if(strength<=0.f || footprint>=.14f) return vec4(0.f);
    float reach=1.30f+2.55f*radius;
    float speed=length(velocity);
    vec2 along=velocity/max(.1f,speed);
    float tail=min(5.f,.42f*speed);
    // Keep the pressure centres underneath their motors. Stretch only
    // the outgoing waves aft of the drone, continuously through hover.
    // Smooth the onset of the trailing stretch across the diameter.
    float distanceAft=max(0.f,-dot(delta,along)-radius*.38f);
    float aft=distanceAft*distanceAft/(distanceAft+.36f*radius);
    float stretch=aft*tail/(reach+tail);
    vec2 q=delta+along*stretch;
    float r=length(q);
    if(r>=reach) return vec4(0.f);
    vec2 rear=vec2(-rightAxis.y,rightAxis.x);
    vec2 local=vec2(dot(q,rightAxis),dot(q,rear));
    vec2 radial=q/max(.018f,r);
    vec2 swirl=vec2(-radial.y,radial.x);
    float pressure=strength*(1.f-smoothstep(.05f,.14f,footprint));
    float wash=pressure*(1.f-smoothstep(.42f*radius,reach,r))/(1.f+.42f*stretch);
    float rim=smoothstep(.24f,1.08f,r/radius);
    float fine=riverBand(39.f,footprint,19.5f*shutter);
    float micro=riverBand(102.f,footprint,31.f*shutter);

    // Counter-rotating adjacent propellers shear the water in opposite
    // directions. As the jet spreads at altitude the four cores overlap.
    vec2 slope=vec2(0.f);
    if(r<1.6f*radius) {
        float invWidth=1.f/max(.06f,.062f+.56f*(radius-1.414214f*arm-.063f));
        vec4 x=(local.x+arm*vec4(1.f,-1.f,-1.f,1.f))*invWidth;
        vec4 z=(local.y+arm*vec4(1.f,1.f,-1.f,-1.f))*invWidth;
        vec4 kernel=max(vec4(0.f),1.f-x*x-z*z);
        vec4 force=loads*kernel*kernel;
        vec4 spin=force*vec4(1.f,-1.f,1.f,-1.f);
        vec2 push=vec2(dot(x,force)-.61f*dot(z,spin),dot(z,force)+.61f*dot(x,spin));
        slope=(rightAxis*push.x+rear*push.y)*(.48f*fine/(1.f+.52f*dot(force,vec4(1.f))));
    }

    // Separate group envelopes from the crests. Long, slow tongues break
    // into shorter crossing ripples rather than a stack of concentric rings.
    vec2 drift=sin(vec2(5.2f*local.x+3.1f*local.y,6.1f*local.y-4.3f*local.x)
                   +vec2(3.1f,-3.7f)*t-2.2f*r);
    float path=r+(.028f*drift.x+.021f*drift.y)*rim;
    float front=sin(21.3f*path-11.9f*t+.51f*drift.y);
    float crest=sin(44.f*path-17.7f*t+1.18f*drift.x);
    // Air jets drive a travelling wave outside the core. Inside, cross
    // waves from the four disks overlap without a radial singularity.
    float outer=smoothstep(.72f,1.56f,r/radius);
    vec2 phase=vec2(61.f*local.x+34.f*local.y,76.f*local.y-27.f*local.x);
    float gust=riverFoamPatch(10.f*local+vec2(-2.2f,1.42f)*t+.38f*drift);
    vec2 shear=sin(phase+outer*vec2(13.f*path,19.f*path)
                   -vec2(21.8f,25.1f)*t+2.1f*drift+vec2(2.6f,-2.f)*gust);
    float patchiness=smoothstep(-1.1f,1.3f,drift.x+.64f*drift.y);
    float ridge=front+fine*(.54f*crest+.19f*drift.y);
    slope+=radial*(.071f*sin(3.141593f*rim)+rim*(.052f+.067f*patchiness)*ridge);
    slope+=swirl*(.048f*fine*drift.y*crest*rim);
    slope+=micro*(.025f+.022f*patchiness)*(rightAxis*shear.x+rear*shear.y);
    // Short, wind-raked capillaries. Frequencies are spatial, not per
    // frame. Decay the pale flecks before they form white circular bands.
    vec2 lace=sin(vec2(149.f*local.x-93.f*local.y,127.f*local.y+74.f*local.x)
                  +2.6f*shear-vec2(24.2f,20.8f)*t+drift);
    float flecks=riverBand(190.f,footprint,42.f*shutter)*micro;
    float squall=smoothstep(-.67f,1.26f,1.35f*gust+.33f*shear.y+.48f*drift.x);
    float inner=1.f-smoothstep(.6f*radius,3.8f*radius,r);
    slope+=flecks*(.008f+.024f*squall)*inner*(rightAxis*lace.x+rear*lace.y);
    float spray=rim*fine*smoothstep(.59f,1.48f,ridge+.57f*micro*shear.x);
    float air=spray*(.025f+.17f*inner+.05f*patchiness)*(.21f+.79f*squall);
    air+=flecks*(.033f+.21f*inner)*squall*smoothstep(-.37f,1.34f,lace.x+lace.y);
    air+=micro*.042f*inner*abs(shear.y-.42f*shear.x);
    return vec4(slope*wash,air*wash,wash);
}

// Project onto the two straight reaches and the joining semicircle of
// Car::motion(). The newest wave leaves the actual stern. The older part
// stays where the hull passed, even while the boat makes a U-turn.
// Returns arc distance aft, signed lateral distance and a cross-stream axis.
vec4 riverTrack(vec2 delta,vec2 forward,vec2 fromBend,vec2 incoming,float age,float radius) {
    vec2 rightward=vec2(forward.y,-forward.x);
    vec4 hull=vec4(-dot(delta,forward),dot(delta,rightward),rightward);
    float arc=3.14159265f*radius;
    float d2=dot(delta,delta);
    if(age>=arc+61.f || d2<=100.f) return hull;
    vec2 flank=vec2(incoming.y,-incoming.x);
    float x=dot(fromBend,incoming), y=dot(fromBend,flank);
    vec4 track;
    if(x>0.f) {
        float r=length(fromBend);
        track=vec4(age-radius*atan(x,y),r-radius,fromBend/max(.001f,r));
    } else if(y>=0.f) {
        track=vec4(age-x,y-radius,flank);
    } else {
        track=vec4(age-arc+x,-y-radius,-flank);
    }
    return mix(hull,track,smoothstep(100.f,324.f,d2));
}

// Two diverging crests and a narrower band of aerated propeller wash.
// Use travel relative to the boat for the wave and time relative to
// the river for the foam. The same field drives both normal and colour.
vec3 riverBarge(vec4 track,float speed,float t,float span,float pixel,vec2 background) {
    float back=track.x, side=abs(track.y);
    if(back<=9.f || back>=61.f || side>=13.8f || speed<=0.f || pixel>=1.8f)
        return vec3(0.f);
    float aft=back-10.f;
    float width=2.03f+.19f*aft;
    if(side>width+3.f) return vec3(0.f);
    float force=smoothstep(.15f,3.8f,speed);
    float trail=smoothstep(9.f,11.8f,back)*(1.f-smoothstep(15.f,61.f,back));
    trail*=(.52f+.48f*force)*(1.f-smoothstep(12.5f,13.8f,side));
    float low=1.f-smoothstep(.16f,.69f,span);
    float fine=1.f-smoothstep(.045f,.24f,span);
    float swirl=low*sin(1.31f*(aft-.92f*speed*t)+1.55f*track.y+background.y);
    float lobe=sin(.96f*aft+.84f*track.y+1.91f*background.x-.61f*t);
    float line=side-width+.33f*background.x+.17f*swirl+.17f*lobe;
    float lace=1.f-smoothstep(.035f,.82f,abs(line));
    float ridge=1.f-smoothstep(.3f,2.38f,abs(line));
    float prop=abs(track.y+.17f*lobe+.12f*swirl);
    float core=(1.f-smoothstep(.17f,1.25f+.076f*aft,prop))*(1.f-smoothstep(12.f,38.f,back));
    float wave=sin(5.1f*line-.89f*t+.63f*background.y);
    float eddy=sin(3.21f*(aft-.7f*speed*t)+1.82f*swirl+.79f*track.y);
    vec2 across=vec2(track.z,track.w);
    vec2 ahead=vec2(-across.y,across.x);
    vec2 slope=ridge*(.53f*wave+.19f*fine*eddy)*(clamp(track.y,-1.f,1.f)*across+.19f*ahead);
    slope+=core*(.41f*eddy*ahead+.31f*swirl*across)*fine;
    // Let the stern wash slide astern, then roll up in the slower
    // diverging arms. Crossing sinusoids form a visible checkerboard.
    // Instead advect patches with the river and stretch the fine foam
    // along the local current. Fade each band as it becomes subpixel.
    vec2 water=vec2(aft-.87f*speed*t,track.y);
    vec2 flow=water+vec2(.26f*lobe+.10f*swirl,.12f*swirl+.08f*eddy);
    float clump=riverFoamPatch(vec2(1.47f*flow.x+.66f*flow.y,
                                    2.45f*flow.y-.37f*flow.x));
    float detail=1.f-smoothstep(.025f,.105f,span);
    float grains=riverFoamPatch(vec2(4.1f*flow.x-1.6f*flow.y,
                                     7.6f*flow.y+1.15f*flow.x)+1.55f*clump);
    float breakup=1.f+.51f*fine*clump+.52f*detail*grains;
    float outer=lace*(.37f+.14f*swirl)+ridge*(.115f+.082f*wave*low);
    float froth=core*(.47f+.12f*eddy*fine+.12f*swirl+.085f*lobe);
    float foam=(outer*(1.f-.61f*smoothstep(7.f,37.f,aft))+froth)*max(.12f,breakup);
    return vec3(slope*low,foam*(1.f-smoothstep(.36f,1.8f,pixel)))*trail;
}
