#pragma once
#include "actor_probe.hpp"
#include "street_motion.hpp"

namespace ik::quais_ports {
// Coordinates in the boat frame. The concert barges face the river, aft of
// the glazed roof. On the other three the waiter stays in the central aisle.
inline constexpr bool concert(unsigned id){return id==2 || id==6;}
inline constexpr float stageX=-14.74f, stageZ=-1.18f;
struct Crew {
    unsigned seed;
    bool artist,keys;
    F foot,front,side,hip,velocity{0};
    float phase;
    paris_walk::Manner pose;
    paris_walk::Limbs limbs[2];
    F at(F v)const{return foot+side*v.x+F(up)*v.y+front*v.z;}
    F tray()const{return limbs[1].hand+F(-.035,.059,.046);}
    Crew(unsigned id,float deck,double seconds):seed(96719+137*id),artist(concert(id)),keys(id==6) {
        double clock=seconds+.81*id;
        float pulse=float(std::fmod(clock*2.*pi*(keys?1.5:1.75),8.*pi));
        phase=0;
        pose.moving=0;
        if(artist){
            foot={stageX,deck+.015f,stageZ};
            front={0,0,-1};
            pose.gaze=.35f*sinf(.25f*pulse);
            pose.lookUp=-.23f+.093f*sinf(pulse);
            pose.nod=.6f-.4f*cosf(pulse);
        }else{
            // A service cycle has two walks, two stops and a turn at each
            // end. Restore the pose from the clock alone, even on a seek.
            double t=clock-21.*std::floor(clock/21.);
            auto ramp=[&](double start,double length){return float(sm(start,start+length,t));};
            float k=ramp(0,7)-ramp(11,7);
            float heading=float(pi)*(.5f*ramp(6.7,1.3)+.5f*ramp(10,1.3)+ramp(18,2.4));
            front={cosf(heading),0,sinf(heading)};
            foot={6.86f+5.23f*k,deck+.015f,.58f*k};
            float speed=0;
            if(t<7 || (t>11 && t<18)){
                float q=float((t<7?t:t-11)/7.);
                speed=6*q*(1-q)/7.f*(t<7?1.f:-1.f);
            }
            velocity=speed*F(5.23,0,.58);
            pose.moving=std::min(1.f,glm::length(velocity)*1.1f);
            phase=paris_walk::phaseFor(5.262*(t<11?k:2-k)*paris_walk::scaleFor(seed),seed);
            pose.gaze=.22f*sinf(float(clock*1.3));
            pose.gesture=.68f*(ramp(8,.72)-ramp(9.2,.72));
            pose.gestureSide=-1;
        }
        side=glm::cross(front,F(up));
        paris_walk::inflect(pose,seed,seconds);
        hip=paris_walk::hipAt(phase,pose);
        for(int i=0;i<2;++i){
            auto& arm=limbs[i];
            arm=paris_walk::limbs(i,hip,phase,paris_walk::strideFor(seed),F(0),false,pose);
            if(!artist&&!i)continue;
            // Keep the tray horizontal. At the instruments solve the elbow
            // for the hand target instead of swinging through the keys.
            if(artist){
                float q=pulse+i*1.84f;
                arm.hand={ (i?1.f:-1.f)*(keys?.196f:.292f)+.069f*sinf(q*.5f),
                  1.027f+(keys?.054f:.015f)*(.5f+.5f*cosf(q*(i?2.f:1.f))),
                  (keys?.360f:.419f)+.042f*sinf(q)};
            }else arm.hand={.22f,1.11f+.007f*pose.breath,.352f};
            F reach=arm.hand-arm.shoulder;
            F bend=glm::normalize(glm::cross(reach,F(-1,0,0)));
            arm.elbow=.5f*(arm.hand+arm.shoulder)+bend*sqrtf(std::max(.0001f,.285f*.285f-.25f*glm::dot(reach,reach)));
        }
    }
    bool hit(ActorProbe& d)const{
        auto bar=[&](F p,F q,double radius){return d.capsule(V(at(p)),V(at(q)),radius);};
        if(bar(hip,hip+F(0,.45,.04),.196) ||
           bar(hip+F(0,.56,.05),paris_walk::headAt(hip,pose),.115))return true;
        for(auto& l:limbs)
            if(bar(l.socket,l.knee,.076)||bar(l.knee,l.ankle,.062)||bar(l.shoulder,l.elbow,.074)||
               bar(l.elbow,l.hand,.056))return true;
        if(!artist){
            V offset=d.point-V(at(tray()));
            V flat=offset*V(1,0,1);
            flat*=std::min(1.,.207/std::max(.001,glm::length(flat)));
            if(d.resolve((offset-flat)/(d.radius+V(.014)),d.radius+V(.014)))return true;
            for(float x:{-.094f,.094f})
                if(bar(tray()+F(x,.02,0),tray()+F(x,.162,0),.046))return true;
        }
        return false;
    }
};
} // namespace ik::quais_ports
