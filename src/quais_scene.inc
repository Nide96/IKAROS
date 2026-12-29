// Inside quais_ports::Builder. The two open-backed stages fit between
// the stern capstan and the aft planters, below the main cabin roof.
void stage() {
    const bool jazz=id==6;
    F accent=jazz?F(.95,.49,.134):F(.115,.73,.695);
    auto at=[&](float x,float y,float depth){return F(stageX+x,h+y,stageZ-depth);};
    box(at(0,.906,.452),{1.388,.162,.478},jazz?mahogany:tar);
    box(at(0,.951,.696),{1.34,.018,.018},brass);
    box(at(0,2.218,-.473),{2.50,.371,.095},paint);
    for(float side:{-1.f,1.f}){
        box(at(side*1.202,1.034,-.473),{.064,2.07,.064},tar);
        box(at(0,2.218f+side*.162f,-.418),{2.47,.026,.022},accent);
        box(at(side*.512,.42,.45),{.08,.82,.36},tar);
        box(at(side*.927,.389,.35),{.294,.748,.314},tar);
        if(!detail)continue;
        // Two brass-rimmed studio speakers.
        for(int j:{0,1}){
            float r=j?.073f:.121f;
            F p=at(side*.927,j?.602:.264,.506);
            rod(p,p-Z*.018f,r,brass,10);
            rod(p-Z*.019f,p-Z*.031f,r*.88f,ink,10);
            rod(p-Z*.032f,p-Z*.043f,r*.44f,slate,8);
        }
        for(int j=0;j<3;j++){
            float dz=.17f-j*.051f;
            box(at(side*(1.09f-.081f*j),2.225,-.416),{.038,dz,.026},accent,8);
        }
        box(at(side*1.202,1.81,-.469),{.076,.273,.077},brass);
    }
    if(!detail)return;
    label(at(0,2.218,-.418),-1,jazz?U"JAZZ SUR SEINE":U"L'ESCALE   CLUB",.163,1.67,ivory);
    if(jazz){
        // A four-octave keyboard. Flat key faces avoid hundreds of
        // unseen triangles against the wood of the keybed.
        box(at(0,.992,.357),{1.14,.013,.235},ivory);
        if(detail==2){
            for(int j=1;j<28;j++){
                float x=(j-14)*.0407f;
                box(at(x,1.001,.357),{.002,.003,.236},tar);
                if(j%7!=0&&j%7!=3)
                    box(at(x,1.014,.414),{.023,.024,.135},ink);
            }
            for(int j=0;j<6;j++)
                m.disk(at(.44f+.032f*j,1.003,.586),.011,.032,brass,6);
        }
        box(at(0,.993,.555),{.197,.02,.081},F(.199,.52,.569),8);
    }else{
        // Copper slipmats, record labels, mixer faders and two cue pads.
        for(float side:{-1.f,1.f}){
            m.disk(at(side*.356,.995,.45),.198,.016,brass,18);
            m.disk(at(side*.356,1.007,.45),.182,.013,ink,18);
            m.disk(at(side*.356,1.015,.45),.062,.005,side>0?rouge:accent,12);
            if(detail==2){
                rod(at(side*.59,1.007,.6),at(side*.493,1.034,.456),.009f,chrome);
                box(at(side*.595,1.003,.315),{.065,.024,.065},accent,8);
                for(float off:{.039f,.089f}){
                    box(at(side*off,.992,.43),{.012,.013,.246},slate);
                    box(at(side*off,1.009,.448f+side*off),{.033,.026,.034},chalk);
                }
            }
        }
    }
}

// Blue-hour light is a separate, cached set of surfaces. Tint the high
// glazing, keeping each actual open bay clear. No alpha layers or new
// shadow maps. Pool lights are interpolated in the deck plane.
void evening(){
    F warm{.874,.494,.192};
    F accent=id==6?F(.936,.353,.17):id==2?F(.135,.641,.689):id==5?F(.872,.309,.185):F(.954,.636,.314);
    float k=s.cabin(),cx=s.cabinX(),w=s.width();
    auto pool=[&](F p,float dx,float dz,F tone){
        unsigned start=m.add(p,U,tone,8);
        for(int j=0;j<12;j++){
            F q=p+radial(float(j*pi/6))*F(dx,0,dz);
            unsigned last=m.add(q,U,F(.141,.088,.051),8);
            if(j)m.face(start,last,last-1);
        }
        m.face(start,start+1,start+12);
    };
    if(s.kiosk()){
        box({kioskX,t-.781f,-1.851},{8.01,.042,.032},warm,8);
        if(detail)for(int j=-2;j<=2;j++){
            float x=kioskX+j*1.46f;
            rod({x,t-.115f,.406f},{x,t-.53f,.406f},.011,tar,4);
            m.tubeBetween({x,t-.53f,.406f},{x,t-.74f,.406f},.061,brass,7,0,.203);
            m.disk({x,t-.757f,.406f},.157,.054,warm,7,8);
        }
        return;
    }
    for(float side:{-1.f,1.f}){
        // Interior reflections on the glazed transoms and end lights.
        for(int j=0;j<12;j++){
            float dx=k/6, x=cx-k+(j+.5f)*dx, z=side*(w+.012f);
            float low=(j==0||j==11||j==5)?h+.716f:t-.776f, high=t-.535f;
            F glow=warm*(.36f+.28f*float(unit(id*781+j)));
            unsigned base=m.v.size();
            for(float q:{-.5f,.5f}){
                float xx=x+q*(dx-.116f);
                m.add({xx,low,z},side*Z,.39f*glow,8);
                m.add({xx,high,z},side*Z,glow,8);
            }
            m.face(base,base+1,base+3);
            m.face(base,base+3,base+2);
        }
        // Concealed light under the canopy and edge of the dining room.
        box({cx,t-.516f,side*(w+.28f)},{2*k+.31f,.032,.021},accent*.89f,8);
        if(!detail)continue;
        for(int j=0;j<5;j++){
            float x=cx+(j-2)*2.85f;
            F p{x,h+1.452f,side*(w-1.11f)};
            m.disk(p,.075,.037,brass,7);
            m.disk(p+U*.088f,.061,.14,warm,8,8);
            m.disk(p+U*.167f,.074,.024,brass,7);
        }
        for(int j=0;j<3;j++){
            float x=6.90f+3.38f*j;
            F o{x,h+railTop,side*(b-.14f)};
            m.disk(o+U*.055f,.077,.100,brass,7);
            m.disk(o+U*.182f,.060,.155,warm,7,8);
            m.disk(o+U*.264f,.080,.025,tar,7);
            pool({x,h+.018f,side*(b-.634f)},.794f,.464f,{.339,.197,.082});
        }
    }
    if(detail&&concert(id)){
        pool({stageX,h+.019f,stageZ-.29f},1.24f,.776f,accent*.487f);
        for(float side:{-1.f,1.f}){
            box({stageX+side*1.202f,h+1.137f,stageZ+.431f},{.025,1.59,.015},accent,8);
            box({stageX+side*.927f,h+.711f,stageZ-.514f},{.228,.032,.018},accent,8);
        }
        box({stageX,h+.866f,stageZ-.703f},{1.308,.034,.016},accent,8);
    }
}
