#pragma once
// Three transit hubs follow their local ridge, with one clockwise and one
// counterclockwise line of traffic. Station coordinates are on the ground.
namespace silent_transit {
struct Junction {
    V p, a;
    float lift, bend;
    int style;

    V at(float u,float v,float z=0)const{
        const float level=lift*(1-.96f*smooth((fabsf(u)-320)*.00245f));
        const float drop=bend*u*u/(930+fabsf(u)*.36f);
        const float skew=bend*1.77f*u/(930+fabsf(u)*.36f);
        const float unit=1.f/sqrtf(1+skew*skew);
        return project(p+a*(u-skew*unit*v)+a.rotate()*(drop+unit*v),level+z);
    }
    float depth(float u,float h=0)const{
        return lift*(1-.96f*smooth((fabsf(u)-320)*.00245f))+h;
    }
    void beam(float u,float v,float u2,float v2,float w,float z,C c)const{
        float edge=1.-smooth((fabsf(u)-486.f)/250.f);
        line(at(u,v,z),at(u2,v2,z),w,depth(u,z),c*edge);
    }
    void runner(float from,float to,float offset,float w,float z,C c)const{
        int n=max(1,int(fabsf(to-from)/6.8f));
        const float step=(to-from)/n;
        for(int j=0;j<n;j++){
            float u=from+j*step;
            beam(u,offset,u+step+.26f,offset,w,z,c);
        }
    }
    void span(float u,float v,float z0,float z1,float w,C c)const{
        line(at(u,v,z0),at(u,v,z1),w,depth(u,z1),c);
    }
    void rail()const{
        for(int k=-19;k<=19;k++){
            float u=36.f*k;
            span(u,0,12.f-depth(u),-5,7,{12,3,5});
            span(u,-2,12.f-depth(u),-5,1.6f,oxide*.45f);
            beam(u,-10,u,10,5,-4,oxide*.32f);
            for(float s:{-1.f,1.f}){
                beam(u,s*9,u,s*10,1.7f,-3,tangerine*.86f);
                line(at(u,0,-29),at(u+15,s*5,-3),1.1f,depth(u,-4),oxide*.58f);
                line(at(u,0,-29),at(u-15,s*5,-3),1.1f,depth(u,-4),oxide*.58f);
            }
        }
        runner(-704,704,0,18.6f,-2.5f,{13,2,2});
        runner(-704,704,0,17,-.6f,{48,14,14});
        for(int j=-176;j<=176;j++){
            float u=4.f*j;
            beam(u,-7.2f,u,7.2f,1,-.28f,{14,4,9});
        }
        for(float s:{-1.f,1.f}){
            runner(-704,704,8.25f*s,1,.1f,tangerine*.64f);
            runner(-704,704,6.05f*s,.72f,.12f,light*.39f);
            runner(-704,704,2.1f*s,.75f,.12f,oxide*.55f);
            for(int i=0;i<118;i++){
                float u=-704+12*i;
                beam(u,8.35f*s,u+1.8f,8.35f*s,1.5f,.29f,
                     i%5==0?ice*1.18f:light*.81f);
            }
        }
        runner(-704,704,0,.74f,.2f,oxide*.6f);
    }
    void train(int dir,float head,int n)const{
        const float off=dir*4.1f;
        const C hull{224,149,95},glass{19,17,22};
        for(int i=0;i<n;i++){
            float u=head-i*dir*28.4f;
            auto piece=[&](float u0,float v0,float u1,float v1,float w,float h,C c){
                beam(u+dir*u0,off+dir*v0,u+dir*u1,off+dir*v1,w,h,c);
            };
            piece(-14.2f,0,14.3f,0,5.3f,1.6f,{28,6,7});
            piece(-13.6f,0,10,0,6.9f,2.8f,hull*.72f);
            piece(-12.9f,0,10,0,6.1f,3.5f,hull*(.68f+.19f*(i%2)));
            piece(-13.6f,0,-13.2f,0,5.6f,3.8f,light);
            piece(-11.7f,-.15f,9.4f,-.15f,2.6f,4.f,glass);
            for(int w=0;w<8;w++){
                float l=-10.9f+2.58f*w;
                piece(l,0,l+1.74f,0,1.57f,4.15f,w%3==0?ice:light*1.56f);
            }
            piece(-12,-2.42f,9.8f,-2.42f,.63f,4.16f,ice*1.58f);
            piece(-12,2.63f,9.8f,2.63f,.74f,4.16f,lava*1.56f);
            if(i>0){
                piece(10,0,13.6f,0,6.2f,3.5f,hull*.68f);
                piece(11.4f,0,12.5f,0,4,4.21f,glass);
            }else{
                piece(9.6f,0,14.f,0,6.9f,3.5f,hull);
                piece(13.9f,0,17.5f,0,5.8f,3.5f,hull);
                piece(17.4f,0,20,0,4.4f,3.5f,hull);
                piece(12.5f,0,15,0,4.35f,4.f,glass);
                piece(19,-1.4f,21.1f,-.9f,1.27f,4.25f,ice*3.6f);
                piece(19,1.4f,21.1f,.9f,1.27f,4.25f,ice*3.6f);
            }
        }
    }
    // Radial ribs sit above a glazed terminal, outside the loading gauge.
    void terminal()const{
        const C metal{135,50,23},warm{192,93,47},glass{11,21,28};
        for(float s:{-1.f,1.f}){
            for(int k=-4;k<=4;k++){
                float u=19.4f*k;
                span(u,14*s,12-lift,-1,6,oxide*.46f);
                span(u,15*s,24-lift,-1,1.21f,tangerine*.83f);
            }
            runner(-97,97,14*s,12.f,2.3f,metal*.54f);
            runner(-94,94,9.1f*s,1.3f,2.6f,light*1.43f);
            runner(-90,90,18.8f*s,1.f,2.82f,tangerine);
            for(int i=-11;i<=11;i++){
                beam(8*i,10*s,8*i,18.5f*s,.77f,3.1f,metal*1.1f);
                beam(8*i,16*s,8*i+2,16*s,1.3f,3.36f,ice*.85f);
            }
            // Radial fan of splayed side bridges with gold trusses.
            for(float q:{-1.f,1.f}){
                const float u1=q*40, u2=q*98, v1=s*20,v2=s*71;
                beam(u1,v1,u2,v2,8,-.9f,{24,10,11});
                for(float l:{-1.f,1.f})beam(u1+l*4,v1,u2+l*4,v2,.91f,.5f,tangerine*.90f);
                for(int k=0;k<11;k++){
                    float t=k*.09f;
                    beam(mix(u1,u2,t),mix(v1,v2,t),mix(u1,u2,t+.04f),mix(v1,v2,t+.04f),1.35f,.45f,light*.88f);
                }
                // Vertical transfer shafts supporting the footbridges.
                for(int floor=0;floor<12;floor++){
                    float alt=-84+7*floor;
                    span(u2,v2,alt,alt+6.9f,13,{39,8,11});
                    span(u2+1,v2,alt,alt+1.74f,11.2f,floor%4?metal*.66f:light*.93f);
                    span(u2+3,v2,alt,alt+6.9f,.79f,light*.55f);
                }
                span(u2,v2,-5,4,12,oxide*.36f);
                span(u2+1,v2,36-lift,3,.87f,light*.85f);
                beam(u2-8,v2,u2+8,v2,14,4,metal*.51f);
                beam(u2-7,v2,u2+7,v2,11,4.2f,metal);
                beam(u2-6,v2,u2+6,v2,9,4.4f,glass);
                beam(u2-5,v2,u2+5,v2,6,4.8f,tangerine*.82f);
                beam(u2-3,v2,u2+3,v2,4,5,glass);
                beam(u2-2,v2,u2+2,v2,1.32f,6,ice*1.18f);
            }
        }
        // A vaulted glass hall with bronze-and-porcelain louvers.
        const float L=style==1?80:69;
        const float shine=style==2?.62f:style==1?.81f:1.05f;
        const float wing=style==1?36:style==0?29:34;
        auto rib=[&](float t){return sqrtf(max(0.f,1.f-t*t));};
        auto width=[&](float t){
            return 11.f+wing*powf(rib(t),1.37f)*(style==0?1-.36f*cosf(t*PI*2.f):style==2?.89f+.22f*cosf(t*PI*4.f):1.f);
        };
        for(float s:{-1.f,1.f}){
            for(int j=0;j<=int(2*L);j++){
                float u=j-L,v=width(u/L);
                float apodize=rib(u/L);
                const float gleam=(.52f+.48f*cosf(u*.088f+2*s+style))*shine;
                beam(u,0,u,s*v,1.38f,9,metal*.34f);
                for(int l=0;l<6;l++){
                    float d0=(v-2)*l/6.f, d1=(v-2)*(l+1)/6.f;
                    C reflect=C{6,21,32}*(.25f+gleam*(1+.54f*s)*(.8f+.15f*l));
                    if(l==2)reflect+=C{0,15,22}*(.3f+1.1f*gleam);
                    if(l==4)reflect+=C{86,40,8}*(gleam*apodize);
                    beam(u,d0*s,u,d1*s,1.46f,9.3f,reflect);
                    beam(u,d1*s,u,(d1+.46f)*s,1.45f,9.4f,metal*.35f);
                }
            }
            for(int j=-17;j<=17;j++){
                float t=j/17.f,u=t*L,v=width(t)*s;
                float l=t*L*.82f;
                float h=13.8f+19*rib(t);
                auto f=[&](float q){return at(mix(l,u,q),v*q,mix(h,9.8f,q*q));};
                for(int n=0;n<7;n++){
                    V x=f(n/7.f),y=f((n+1)/7.f);
                    const float d=lift+14+(7-n)*.35f;
                    float fall=.58f+.39f*cosf(n*.61f+1.1f*s+t*.77f);
                    line(x,y,2.58f,d,metal*(.34f+.68f*fall)*shine);
                    line(x,y,.91f,d+.15f,(j%4==0?light:warm)*(.32f+.94f*fall)*shine);
                }
                V b=at(u,v,10);
                line(b,b+a*1.51f,1.6f,lift+17.1f,j%5==0?ice*1.4f:tangerine*shine);
            }
            for(int j=-40;j<40;j++){
                float t=j*.025f,q=t+.025f;
                line(at(t*L,width(t)*s,0),at(q*L,width(q)*s,0),3.1f,lift+3.1f,glass*.87f);
                line(at(t*L,width(t)*s,0),at(q*L,width(q)*s,0),.7f,lift+3.2f,tangerine*.38f);
                line(at(t*L,width(t)*s,10),at(q*L,width(q)*s,10),.92f,lift+16.9f,tangerine*shine);
                line(at(t*L*.83f,s*2.6f,13.8f+19*rib(t)),at(q*L*.83f,s*2.6f,13.8f+19*rib(q)),1.4f,lift+34,light*(1.28f*shine));
            }
        }
    }
    void draw()const{
        rail();
        if(style==0){train(1,271,6);train(-1,-291,6);}
        if(style==1){train(1,-89,7);train(-1,157,5);}
        if(style==2){train(1,249,6);train(-1,-242,6);}
        terminal();
    }
};
}
inline void metro(){
    using silent_transit::Junction;
    Junction{{1330,2020},{.84f,-.54259f},101.f,.57f,0}.draw();
    Junction{{2190,3680},{.92f,-.39192f},92.f,-.65f,1}.draw();
    Junction{{3025,2520},{.2079f,-.97815f},99.f,-.42f,2}.draw();
}


