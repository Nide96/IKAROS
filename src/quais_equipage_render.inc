// Inside ik::quais_ports. Crew owns the same joint positions used by
// contacts. Keep the deck support point fixed when switching detail.
inline void drawCrew(Mesh &mesh, const Site &s, unsigned id, F eye, double elapsed,int quality,int weather){
    const Crew crew(id,s.deck,elapsed);
    const F foot=s.at(crew.foot);
    F delta=foot-eye;
    const float d2=glm::dot(delta,delta);
    if(d2>sq(quality==2?88.f:quality?72.f:53.f))return;
    const int lod=paris_walk::figureDetail(quality,d2);
    F forward=s.basis()*crew.front, right=s.basis()*crew.side;
    paris_walk::Figure{mesh,foot,right,forward,F(0),1,lod}.shadow();
    paris_walk::Dress body{mesh,foot,right,U,forward,1};
    paris_walk::Outfit clothes(crew.seed,weather,false);
    clothes.coat=crew.artist?(crew.keys?F(.677,.137,.102):petrol):ivory;
    clothes.jeans=ink;
    clothes.accent=crew.artist?brass:rouge;
    clothes.style=paris_walk::Outfit::Blazer;
    clothes.bag=clothes.scarf=clothes.cap=false;
    clothes.hem=-.088f;
    const auto &pose=crew.pose;
    for(int i=0;i<2;++i){
        auto &limb=crew.limbs[i];
        if(lod==2){
            body.leg(clothes,limb,pose,crew.phase+i*.5f,F(0));
            body.sleeve(clothes,limb,pose,i,0);
        }else body.simpleLimbs(clothes,limb,pose,crew.phase+i*.5f,F(0),i,0,lod==1);
    }
    const auto look=paris_walk::faceAt(pose);
    auto face=body.local(paris_walk::headAt(crew.hip,pose),look.side,look.up,look.forward);
    auto torso=body.local(crew.hip);
    if(lod==2){
        torso.jacket(crew.seed,clothes,pose,0);
        face.face(crew.seed,clothes,pose,0);
    }else{
        torso.simpleJacket(clothes,pose,lod==1);
        face.simpleHead(clothes,lod==1);
    }
    if(crew.artist){
        if(!lod)return;
        if(!crew.keys){
            // Closed-back headphones stay attached to the nodding head.
            for(float q:{-1.f,1.f}){
                mesh.tubeBetween(face.at({q*.074f,.002,0}),face.at({q*.136f,.002,0}),.072,tar,8);
                mesh.tubeBetween(face.at({q*.136f,.002,0}),face.at({q*.146f,.002,0}),.046,brass,8);
            }
            mesh.band(face.at({0,.008,0}),face.x,face.y,.122,.145,ink,0,10,0.f,float(pi));
        }
        // Two small animated level meters on the fascia.
        for(int i=0;i<10;i++){
            float y=.018f+.032f*(.5f+.5f*float(std::sin(5.*elapsed+.67*i)));
            F p=body.at({.025f*(i-4.5f),.892f+y*.5f,.701f});
            mesh.box(p,{.017f,y,.009f},i==9?orange:crew.keys?brass:cyan,8,s.basis());
        }
    }else{
        // A red bow tie, waist apron and level brass-edged drinks tray.
        if(lod){
            F tie=torso.at({0,.508,.175});
            for(float sign:{-1.f,1.f})
                mesh.tri(tie,tie+right*(sign*.062f)+U*.028f,tie+right*(sign*.062f)-U*.028f,rouge);
            torso.panel({-.194,.04,.169},{.194,.04,.169},{.194,-.042,.195},{-.194,-.042,.195},tar);
        }
        F base=body.at(crew.tray());
        mesh.disk(base,.207,.026,brass,lod?12:7);
        if(lod)mesh.disk(base+U*.012f,.193,.011,tar,12);
        for(float sign:{-1.f,1.f}){
            F p=base+right*(sign*.094f);
            mesh.tubeBetween(p+U*.017f,p+U*.173f,.036f,sign>0?orange:rouge,lod?8:5,1,.047f);
            if(lod){
                mesh.disk(p+U*.169f,.048,.014,ivory,8);
                mesh.tubeBetween(p+U*.17f,p+U*.23f+right*(sign*.034f),.004,leaf,4);
            }
        }
    }
}
