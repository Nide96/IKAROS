// IKM1, built by tools/bake_rivoli.cpp. Never pull the gallery into
// far-field or reflection rendering. A 1x1 array keeps old packages usable.
// Shared with the CPU archive check in tests/gpu_city.cpp. The last three
// rows extend beyond the paving. A transverse wall at +361.83 m has the
// same facade pattern as the glass, but faces along the gallery.
float rvStreetWeight(float x,float y,float d,int material,float facing) {
    float fade=1.f-smoothstep(27.f,55.f,d);
    if(material==0 || material==15) {
        if(material==15 && facing<.98f)return 0.f;
        return fade*smoothstep(-439.f,-431.f,x)*(1.f-smoothstep(416.f,424.f,x))*
               smoothstep(8.1f,8.35f,y)*(1.f-smoothstep(10.4f,10.8f,y));
    }
    return fade*smoothstep(-425.f,-417.f,x)*(1.f-smoothstep(346.f,354.f,x))*
           smoothstep(4.5f,4.95f,y)*(1.f-smoothstep(10.3f,11.f,y));
}
#ifndef IK_RIVOLI_MASK_TEST
#define IK_RIVOLI
const vec2 rvAlong=vec2(.89396337,.44814004);
const vec2 rvIn=vec2(.44814004,-.89396337);
const float rvMiddle=128./255.;
// Extra metres along the view ray for temporal reprojection only.
float rvTravel=0.;
vec2 rvLocal(vec2 point) {
    vec2 p=point-vec2(2911.326,-841.765);
    return vec2(dot(p,rvAlong),dot(p,rvIn));
}
float rvMask(vec2 p,float d) {
    if(options.y>.5 || textureSize(rivoliMaps,0).x<1024 || d>55.) return 0.;
    return rvStreetWeight(p.x,p.y,d,kind,-dot(normal.xz,rvIn));
}
float rvBand(float x,float width,float aa) {
    return clamp((width+aa-abs(x))/(2.*aa),0.,min(1.,width/aa));
}
// A continuous grain sample, stone-to-stone variation, and a bevel on the
// existing staggered 94 x 64 cm bond. Do not shift texture gradients with
// the alternate courses or the joins will flash at the edge of each tile.
void rvPaving(inout vec3 c,vec2 s,vec2 tiles,vec2 footprint,float weight,float seam,float variation,
              float inlay,float border,float covered) {
    if(weight<.002)return;
    vec4 stone=texture(rivoliMaps,vec3(s/2.1,0.));
    vec2 size=vec2(.94,.64);
    vec2 offset=(fract(tiles/size+.5)-.5)*size;
    // Opposite slopes of each chamfer cancel inside a grazing pixel.
    // Integrate the two 8 mm strips independently along the paving axes.
    vec2 aa=max(vec2(.0001),.55*footprint);
    vec2 bevel=vec2(rvBand(offset.x-.009,.004,aa.x)-rvBand(offset.x+.009,.004,aa.x),
                     rvBand(offset.y-.009,.004,aa.y)-rvBand(offset.y+.009,.004,aa.y));
    vec2 ripple=(stone.gb-rvMiddle)*.74-.19*bevel;
    vec2 slope=ripple.x*rvAlong+ripple.y*rvIn;
    float polish=covered*exp(-1.85*border*border);
    float cavity=1.-.26*seam;
    float fleck=stone.r-rvMiddle;
    vec3 pavement=mix(vec3(.579,.55,.496),vec3(.514,.485,.432),covered);
    // A tile tint is constant per block. Fade it near a row boundary
    // where a single pixel covers two different staggered bonds.
    vec2 interior=smoothstep(vec2(0.),aa,abs(offset));
    pavement*=1.+.62*fleck+.11*variation*interior.x*interior.y+.064*polish-.36*inlay;
    pavement*=(1.-.29*(1.-localCoverage)*smoothstep(8.65,9.52,s.y))*(1.-.12*seam);
    float rough=stone.a-.22*polish-.12*inlay;
    surfaceDetail=mix(surfaceDetail,vec4(rvMiddle+slope,rough,cavity),weight);
    c=mix(c,pavement,weight);
}
// The scanned courses are aligned to the actual pier normal. Allow the
// fine concrete pores to remain visible on dressed stone at arm's length.
void rvPier(inout vec3 c,vec2 plane,float weight) {
    vec4 rock=texture(rivoliMaps,vec3(plane*vec2(.286,-.309),2.));
    vec4 speck=texture(rivoliMaps,vec3(plane*vec2(1.42,-1.42),0.));
    float luma=rock.r-rvMiddle, grit=speck.r-rvMiddle;
    vec3 dressed=tint.rgb*vec3(1.,.992,.957)*(.936+.64*luma+.52*grit);
    vec2 slope=(rock.gb-rvMiddle)*.68+(speck.gb-rvMiddle)*.48;
    float cavity=clamp(1.12+luma*.74,.68,1.);
    float rough=rock.a-.06;
    if(st.y>1.5) {
        // A single dressed block below each shaft. Use the actual 49 cm
        // plinth face, including on the sloping lots, for a weathered lower
        // edge and a narrow recessed fillet below the projecting rim.
        float h=(st.y-2.)*.49;
        float aa=max(.0004,.56*fwidth(h));
        float fillet=rvBand(h-.433,.012,aa);
        float edge=rvBand(h-.453,.009,aa)-rvBand(h-.413,.009,aa);
        float stain=1.-smoothstep(.04,.31,h+.058*luma);
        dressed=tint.rgb*vec3(.86,.858,.841)*(.994+.23*luma+.85*grit-.23*fillet+.085*edge);
        dressed*=mix(vec3(1.),vec3(.856,.831,.812),stain);
        slope=(speck.gb-rvMiddle)*.79+vec2(0.,.16*edge);
        rough=.68+.11*stain+.15*grit;
        cavity=1.-.18*fillet;
    }
    surfaceDetail=mix(surfaceDetail,vec4(rvMiddle+slope,rough,cavity),weight);
    c=mix(c,dressed,weight);
}
// Only the opaque parts of the photographed elevations get extra grain.
vec3 rvElevation(vec3 color,vec3 point,vec3 n,float glass,float dist) {
    float w=rvMask(rvLocal(point.xz),dist)*(1.-glass);
    if(w<.002)return color;
    vec2 plane=vec2(dot(point.xz,vec2(n.z,-n.x)),-point.y);
    vec4 pore=texture(rivoliMaps,vec3(plane*.945,0.));
    float sun=dot(vec2(dot(solar.xz,vec2(n.z,-n.x)),-solar.y),pore.gb-rvMiddle);
    return color*(1.+w*(.49*(pore.r-rvMiddle)+.32*sun));
}
vec4 rvDisplay(vec2 coords,float layer,float y,float h,vec2 dx,vec2 dy) {
    vec2 scale=vec2(.967,h/1024.);
    vec2 uv=vec2(.0165,y/1024.)+clamp(coords,0.,1.)*scale;
    return textureGrad(rivoliMaps,vec3(uv,layer),dx*scale,dy*scale);
}
// Framed panels and a narrow brass bead. Preserve the width of
// horizontal strokes even when the drone looks along the shopfront.
vec3 rvKickboard(vec3 wood,vec3 brass,vec2 uv,float panels) {
    vec2 panel=vec2(uv.x*panels,uv.y-2.);
    // The three-panel shop base has 11 of its 50 cm below nominal grade.
    if(panels<3.5)panel.y=(panel.y-.22)/.78;
    vec2 span=max(fwidth(panel),vec2(.001));
    vec2 inset=vec2(.426,.303)-abs(vec2(fract(panel.x),panel.y)-.5);
    float d=min(inset.x,inset.y);
    float aa=max(.001,.55*(inset.x<inset.y?span.x:span.y));
    float detail=1.-smoothstep(.09,.36,max(span.x,span.y));
    float cut=rvBand(d,.022,aa);
    float raised=rvBand(d-.044,.015,aa);
    // Integrate the bright bead as two nested rectangles. This keeps both
    // directions at the corners, even when one edge is nearly end-on.
    vec2 outer=clamp(.5+(inset-.061)/(1.12*span),0.,1.);
    vec2 inner=clamp(.5+(inset-.077)/(1.12*span),0.,1.);
    float bead=outer.x*outer.y-inner.x*inner.y;
    wood*=1.+detail*(.29*raised-.35*cut);
    return mix(wood,brass,.62*detail*bead);
}
void rvTimber(inout vec3 c,vec2 plane,float weight,bool horizontal) {
    bool sill=st.y>1.5;
    horizontal=horizontal||st.y>.5;
    vec2 uv=vec2(plane.x,-plane.y);
    vec4 oak=texture(rivoliMaps,vec3((horizontal?uv.yx:uv)*vec2(1.38,.67),1.));
    float grain=oak.r-rvMiddle;
    vec2 slope=(horizontal?oak.bg:oak.gb)-rvMiddle;
    // Satin varnish. Keep the colour fibres at full resolution, soften
    // the specular lobe where a dark pore would act as a polished mirror.
    float rough=sqrt(.093+oak.a*oak.a*.79);
    surfaceDetail=mix(surfaceDetail,vec4(rvMiddle+slope*.78,rough,.96),weight);
    vec3 varnish=(tint.rgb*vec3(1.22,1.14,1.05)+vec3(.029,.012,.003))*(1.+grain*1.35);
    if(sill) varnish=rvKickboard(varnish,vec3(.77,.531,.269)*(1.+grain*.33),st,4.);
    c=mix(c,varnish,weight);
}
vec3 rvSign(vec3 wood,vec2 uv,int tag,float weight) {
    // Letter the projecting wooden fascia. Leave its brass upper edge
    // clear and never project across the door frame or a glass mullion.
    vec2 q=(uv-vec2(.5,.546))*vec2(1.15,1.66)+.5;
    vec4 glyph=rvDisplay(q,float(tag-249),4.,120.,dFdx(q),dFdy(q));
    vec2 span=fwidth(q);
    float width=span.y/1.66;
    vec3 gilt=vec3(.826,.583,.287)*(lighting==2?.61:.85);
    float trim=rvBand(uv.y-.938,.013,max(.002,width))*(1.-smoothstep(.42,.46,abs(uv.x-.5)));
    vec3 fascia=mix(wood,gilt,trim);
    // Clip the lettering band: a clamped lookup alone can sample a
    // neighbouring shelf in the coarser mip levels at oblique angles.
    float ink=rvBand(q.x-.5,.489,max(.001,.55*span.x))*rvBand(q.y-.5,.475,max(.001,.55*span.y));
    glyph*=ink*(1.-smoothstep(.079,.275,max(span.x,span.y)));
    return mix(wood,fascia*(1.-glyph.a)+glyph.rgb*(lighting==2?1.13:.93),weight);
}
// The backdrop, the items close to the glass and the transom have three
// different depths. The first intersection with the reveal bounds the ray.
vec3 rvShop(vec2 p,vec2 id,vec2 aa,vec2 span,vec3 point,vec3 n,vec3 view,float mask,
            vec3 tintLight,out float gloss) {
    vec2 ap=abs(p), sz=vec2(.397,.389);
    vec2 tangent=vec2(n.z,-n.x);
    float incidence=max(.15,dot(n,-view));
    vec2 toward=vec2(dot(view.xz,tangent),view.y)/incidence;
    vec2 path=toward*vec2(.52,.357);
    vec2 travel=(sz-sign(path)*p)/max(abs(path),vec2(.0001));
    float hit=clamp(min(travel.x,travel.y),.0,1.);
    vec2 store=p+hit*path;
    vec2 display=p+min(hit,.235)*path;
    float backdrop=smoothstep(.86,1.,hit), front=smoothstep(.227,.259,hit);
    // Keep alternating sets of merchandise within the same shop colour.
    float kind=mod(id.x+2.,3.);
    vec3 wood=kind<.5?vec3(.337,.162,.083):kind<1.5?vec3(.116,.271,.212):vec3(.126,.172,.208);
    vec2 grain=vec2(dot(point.xz,tangent),-point.y);
    bool sill=ap.y>.387&&ap.x<.41;
    vec2 gx=dFdx(grain),gy=dFdy(grain);
    vec2 grainScale=vec2(1.64,.77);
    vec4 oak=textureGrad(rivoliMaps,vec3((sill?grain.yx:grain)*grainScale,1.),
                         (sill?gx.yx:gx)*grainScale,(sill?gy.yx:gy)*grainScale);
    float depth=rvBand(ap.x-.451,.033,aa.x)*rvBand(p.y,.392,aa.y);
    float cut=rvBand(abs(ap.x-.451)-.031,.003,aa.x)*rvBand(p.y,.394,aa.y);
    float flute=sin((p.x+.013)*313.)*(1.-smoothstep(.002,.011,span.x));
    float sheen=pow(max(0.,dot(reflect(view,n),normalize(vec3(.22,.74,.64)))),16.);
    vec3 joinery=wood*(.86+.92*(oak.r-rvMiddle)+.23*(oak.g-rvMiddle)+depth*(.092*flute-.145)-.43*cut);
    joinery*=lighting==2?vec3(.57,.41,.32):vec3(.92,.9,.863);
    joinery+=tintLight*.036+.086*(1.-oak.a)*sheen;
    float light=lighting==2?1.12:.9;
    vec3 brass=vec3(.89,.625,.287)*(.66+.26*sheen+.31*oak.r);
    // End the two rails at the uprights, before the next bay begins.
    float fillet=rvBand(ap.x-.407,.004,aa.x)*rvBand(p.y,.401,aa.y)
                +rvBand(ap.y-.397,.005,aa.y)*rvBand(p.x,.407,aa.x);
    joinery=mix(joinery,brass,min(fillet,1.));
    float layer=3.+kind;
    // The full row has continuous UVs. The local p jumps a bay at every
    // join and would momentarily select the coarsest level of the atlas.
    vec2 dx=dFdx(st),dy=dFdy(st);
    vec2 slopeX=dFdx(path),slopeY=dFdy(path);
    vec2 roomScale=vec2(1.27,-1.78);
    vec4 back=rvDisplay(store*roomScale+vec2(.5,.47),layer,141.,577.,
                        (dx+slopeX)*roomScale,(dy+slopeY)*roomScale);
    vec2 itemScale=vec2(1.32,-4.72);
    vec2 itemX=dx+.235*slopeX,itemY=dy+.235*slopeY;
    vec2 itemAA=max(vec2(.001),.56*(abs(itemX)+abs(itemY)));
    vec4 goods=rvDisplay(display*itemScale+vec2(.5,.022),layer,744.,266.,itemX*itemScale,itemY*itemScale);
    goods*=front*rvBand(display.x,.373,itemAA.x)*rvBand(display.y+.10,.109,itemAA.y);
    vec3 glow=vec3(1.,.711,.409);
    vec3 reveal=wood*.46+glow*.105;
    reveal*=.61+.28*hit+.12*cos(19.*hit);
    reveal+=glow*(rvBand(store.y-.176,.005,aa.y)+.4*rvBand(store.y+.219,.007,aa.y));
    vec3 room=mix(reveal,back.rgb,backdrop);
    room*=1.-smoothstep(.173,.259,store.y)*.71;
    // The front plate ends at y=(1-.022)/-4.72. Start the opaque counter
    // here so a row of bottles cannot peek through underneath the shelf.
    float counter=1.-smoothstep(-.211-itemAA.y,-.201+itemAA.y,display.y);
    room=mix(room,joinery*1.1,counter*front);
    room=room*(1.-goods.a)+goods.rgb;
    room+=glow*.41*rvBand(display.y+.208,.004,itemAA.y)*front;
    // Three warm downlights, set behind the glass but ahead of the back
    // wall. Both their halo and the brass lip survive a glancing pass.
    vec2 strip=p+min(hit,.37)*path;
    vec2 lamps=vec2(fract(strip.x*3.93+.5)-.5,(strip.y-.185)*14.);
    // Filter the same elliptical luminous area during an oblique pass.
    // A wider footprint redistributes its light instead of growing the bulb.
    vec2 lampSpan=vec2(3.93,14.)*(abs(dx+.37*slopeX)+abs(dy+.37*slopeY));
    vec2 kernel=.0048+.167*lampSpan*lampSpan;
    float bulb=.0048*inversesqrt(kernel.x*kernel.y)*exp(-dot(lamps,lamps/kernel));
    float spot=(1.55*bulb+.51*exp(-4.1*length(lamps)))*smoothstep(.31,.38,hit);
    room+=glow*spot;
    room*=light;
    // Reflect the opposite row of piers across the covered passage. Only
    // the near windows need this local approximation of off-screen arches.
    float fresnel=pow(1.-clamp(-dot(view,n),0.,1.),3.);
    // Align the opening to the bay and spring height of each row. Smooth
    // the reflected masonry before repeating it along the colonnade.
    vec2 across=st*vec2(3.66,5.33)+3.33*toward;
    vec2 reflected=fwidth(across);
    vec2 arch=vec2((fract(across.x/3.66)-.5)*3.66,max(0.,across.y-4.05));
    float blur=.083+.26*fresnel+.51*max(reflected.x,reflected.y);
    float arcade=smoothstep(1.43-blur,1.43+blur,length(arch));
    vec3 outside=mix(vec3(.173,.238,.188),vec3(.558,.707,.839),smoothstep(.58,4.24,across.y));
    outside=mix(outside,vec3(.427,.391,.338),arcade)*(lighting==2?.301:1.);
    float reflection=clamp(.21+.48*fresnel+.055*view.y,.14,.77);
    vec3 glass=mix(room,outside,reflection);
    // The architecture mesh already supplies raised door pulls, mullions,
    // transom and vertical brass strips out to 58 m or more. A second set
    // painted on this plane visibly separates from them in a sidelong pass.
    float trim=.77*rvBand(p.y-.266,.004,aa.y);
    glass=mix(glass,brass,trim);
    vec3 wall=mix(joinery,glass,mask);
    float lip=rvBand(p.y-.294,.004,aa.y)*rvBand(p.x,.389,aa.x);
    wall=mix(wall,brass,lip);
    gloss=(.11+.42*fresnel)*mask;
#ifndef IK_RIVOLI_PLANE_DEPTH
    // At 5.33 m per bay height, .357 of a bay is 1.90 m. The projected
    // shelf and downlights use the same path fractions as their colours.
    // Wood is anchored to the front. A dominant reflection tracks a
    // virtual arch as far behind the pane as the real one is in front.
    float plane=mix(hit*(1.-counter*front),.235,goods.a);
    plane=mix(plane,.37,smoothstep(.10,.52,spot));
    float behind=mix(1.903*plane,3.33,smoothstep(.43,.58,reflection));
    rvTravel=behind*mask*(1.-max(lip,trim))/incidence;
#endif
    return wall;
}
#endif
