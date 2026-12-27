#pragma once

// Civic relay, modeled in the same world coordinates as the surrounding city.
// All decks are horizontal surfaces. Walls and struts interpolate the depth
// buffer between levels, so the railways can pass both before and behind them.
inline void capital() {
    const V site{2012.f,2621.f};
    const float exposure=1.00f;
    const float tau=6.28318530718f;
    const C voids={2.5f,1.8f,2.1f}, shadow={7,2,2.3f}, steel={14,4.1f,4},
            rust={36,6,3.7f}, vermilion={87,8.5f,3.7f}, copper={99,27,7},
            brass={145,75,24}, gold={183,107,38}, pearl={229,188,109},
            frost={112,151,176};
    auto unit=[](float a)->V{return {cosf(a),sinf(a)};};
    auto polar=[&](float r,float a)->V{return site+unit(a)*r;};
    auto random=[](unsigned i)->float{
        i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
        return i*2.32830643654e-10f;
    };
    auto edge=[&](V a,V b,float z,float w,C c){
        line(project(a,z),project(b,z),w,z,c*exposure);
    };
    auto strut=[&](V a,V b,float z0,float z1,float w,C c) {
        V pa=project(a,z0),d=project(b,z1)-pa;
        if(d.len()<.015f)return;
        V n=d.rotate()*(w/d.len());
        quad(pa-n*.5f,n,d,z0,z1-z0,[&](float,float,C){return c*exposure;});
    };
    auto lamp=[&](V p,float z,float d,C c) {
        V h{.5f*d,0};
        edge(p-h,p+h,z,d,c);
    };
    auto arc=[&](V axis,float r,float z,float a,float b,float w,C c) {
        int steps=max(1,int((b-a)*r/1.6f));
        float da=(b-a)/steps;
        for(int i=0;i<steps;i++){
            float u=a+da*i;
            edge(axis+unit(u-.036f*da)*r,axis+unit(u+1.036f*da)*r,z,w,c);
        }
    };
    // Deck plating, segmented along radial expansion joints.
    auto plate=[&](float ri,float ro,float z,float a,float b,C c) {
        int n=max(1,int(ro*(b-a)*1.2f));
        float da=(b-a)/n;
        for(int i=0;i<n;i++){
            float ang=a+(i+.5f)*da;
            V U=unit(ang),At=project(site+U*ri,z);
            V D=project(site+U*ro,z)-At;
            V T=U.rotate()*(1.22f*da*ro+.08f);
            quad(At-T*.5f,T,D,z,0,[&](float,float,C){return c*exposure;});
        }
    };
    auto cladding=[&](V a,V b,float z0,float z1,C c,float occupancy,unsigned seed) {
        V pa=project(a,z0),pb=project(b,z0);
        V dir=pb-pa;
        V height=project((a+b)*.5f,z1)-project((a+b)*.5f,z0);
        int nx=max(2,int(dir.len()/.98f)),ny=max(1,int((z1-z0)/4.5f));
        quad(pa-dir*.014f,dir*1.028f,height,z0,z1-z0,[&](float u,float v,C){
            float x=u*nx,y=v*ny;
            unsigned j=unsigned(y),i=unsigned(x);
            C color=c*(.57f+.4f*v);
            float glint=random(seed+i*391u+j*41497u);
            float warm=random(seed+j*721u);
            float panel=random(seed+j*381u+(i/4)*59u);
            if(x-i<.20f||y-j<.19f)color=color*.47f;
            else if(glint<occupancy*(.31f+.88f*panel)){
                C bulb=panel>.94f?frost:(warm>.69f?pearl:brass);
                color+=bulb*((.13f+.51f*warm)*(.52f+panel));
            }
            if(j%7==0&&y-j<.39f)color+=rust;
            if(i%4==0&&x-i<.34f)color+=c*.65f;
            return color*exposure;
        });
    };
    auto facade=[&](float r,float a,float b,float z0,float z1,C c,float occ,unsigned seed) {
        int n=max(1,int(r*(b-a)/8));
        float da=(b-a)/n;
        for(int j=0;j<n;j++) {
            V p=polar(r,a+da*j),q=polar(r,a+da*(j+1));
            float sun=.45f+.25f*cosf(a+da*(j+.5f)+2.7f)+.36f*random(seed+j);
            cladding(p,q,z0,z1,c*sun,occ,seed+j*613u);
            strut(p,p,z0,z1,.64f,(j%3==0?brass:rust)*(.27f+.35f*sun));
        }
    };
    // A stepped, chamfered high-rise. Individual terrace floors have their
    // own cornice, louvers, vertical fins, maintenance pods and warning lamps.
    auto tier=[&](V pos,float r,float z0,float z1,int sides,float yaw,
                  float brightness,unsigned seed,bool primary) {
        float da=tau/sides;
        for(int j=0;j<sides;j++){
            float a=yaw+j*da;
            V p=pos+unit(a)*r,q=pos+unit(a+da)*r;
            V m=(p+q)*.5f,normal=unit(a+da*.5f);
            float sun=.5f+.5f*cosf(a+da*.5f+2.81f);
            float bias=.27f+.68f*sun+.26f*random(seed+j);
            C wall=(j%2?rust:steel)*(brightness*bias);
            cladding(p,q,z0,z1,wall,primary?.51f:.34f,seed+371*j);
            C band=(j%2?brass:gold)*(brightness*(.3f+.7f*sun));
            strut(p,p,z0,z1,primary?2.35f:1.1f,voids);
            strut(p,p,z0,z1,primary?1.05f:.51f,band);
            if(primary){
                for(int k=1;k<4;k++){
                    V v=p+(q-p)*(k*.25f)+normal*.31f;
                    strut(v,v,z0+1,z1-1,.70f,k==2?copper:rust);
                    if(k==2&&j%2==0)
                        strut(v,v,z0+(z1-z0)*.28f,z1-1,.42f,pearl*.86f);
                }
                if((z1-z0)>76){
                    int floors=int((z1-z0)/42);
                    for(int s=1;s<floors;s++){
                        float h=z0+(z1-z0)*s/floors;
                        edge(p,q,h,1.3f,voids);
                        edge(p,q,h+.5f,.52f,copper);
                    }
                }
            }
            // Build a filled cap from the center. The circular architecture
            // surrounding the tower remains visually behind these caps.
            int slices=max(5,int((q-p).len()*1.65f));
            for(int k=0;k<=slices;k++)
                edge(pos,p+(q-p)*(k/float(slices)),z1,1.02f,(j%2?rust:steel)*bias);
            edge(p,q,z1+.05f,1.8f,shadow);
            edge(p,q,z1+.12f,.82f,band);
            edge(p+(pos-p)*.16f,q+(pos-q)*.16f,z1+.25f,.64f,copper*.59f);
            if(primary){
                edge(m+(pos-m)*.19f,m+(pos-m)*.35f,z1+.39f,2.2f,voids);
                edge(m+(pos-m)*.19f,m+(pos-m)*.35f,z1+.49f,.59f,brass*.9f);
                lamp(p,z1+1.5f,.9f,j%4==0?pearl*1.56f:vermilion*.81f);
            }
        }
    };
    // A harbor with a red waterfront. The surrounding primary roads pass
    // under the outer ring and resurface on the other side.
    plate(0,133,3,0,tau,voids);
    for(int j=0;j<96;j++){
        float a=j*tau/96,b=(j+1)*tau/96;
        plate(62,130,3.2f,a,b-.0016f,steel*(.17f+.33f*random(j*37u)));
        edge(polar(59,a),polar(133,a),3.5f,.42f,j%6?rust*.46f:copper*.46f);
        edge(polar(120,a),polar(131,a),3.8f,.65f,vermilion*.83f);
    }
    // Four raised transit viaducts. Tie plates, side barriers and two
    // directions of traffic are individually projected.
    for(int j=0;j<4;j++){
        float a=.53f+j*tau/4.f;
        V u=unit(a),n=u.rotate();float len=180+random(817+j)*39;
        V p=site+u*49,q=site+u*len;
        edge(p,q,4,14,voids);edge(p,q,26,10.5f,steel);
        edge(p,q,26.12f,.41f,vermilion);
        for(float d=63;d<len;d+=11.8f){
            V f=site+u*d;
            strut(f,f,3,24,3.5f,rust);edge(f-n*5.1f,f+n*5.1f,26.23f,.43f,shadow);
        }
        for(int sign:{-1,1}){
            V shift=n*(4.78f*sign);
            edge(p+shift,q+shift,26.4f,.57f,brass*.87f);
            for(float d=54;d<len-5;d+=3.3f){
                float energy=random(unsigned(d*377)+j*173u+sign);
                V v=site+u*d+shift*.52f;
                edge(v,v+u*(.4f+2.7f*energy),26.7f,.71f,(sign>0?pearl:vermilion)*(energy*energy));
            }
        }
    }
    // Outer arcades and service roofs.
    for(int j=0;j<24;j++){
        float a=.018f+tau*j/24,b=a+tau/24-.021f;
        if(j%6==1||j%6==2){b-=.042f;if(j%6==2)a+=.053f;}
        float z=24+26*random(j*173+751);
        facade(129,a,b,4,z,rust,.37f,3121*j+71);
        facade(113,a,b,4,z,steel,.25f,121*j+72);
        plate(113,129,z,a,b,(j%3?rust:steel)*(.48f+.67f*random(47*j)));
        arc(site,129,z+.25f,a,b,.81f,j%6?copper:pearl*.8f);
        arc(site,112.9f,z+.36f,a,b,.63f,brass*.47f);
        for(int k=0;k<7;k++){
            float s=a+(k+.32f)*(b-a)/7;
            edge(polar(114,s),polar(128,s),z+.51f,.53f,k%3?shadow:copper*.75f);
            edge(polar(119,s+.009f),polar(124,s+.009f),z+.63f,1.3f,voids);
            if(k%2==0)lamp(polar(127,s),z+1,.84f,gold*.84f);
        }
    }
    // Two rings of subsidiary towers. Their variations in height and color
    // break up the repeated geometry of the transit system.
    for(int i=0;i<17;i++){
        float a=i*tau/17+.015f;
        V p=polar(87+random(i+871)*8,a);
        float r=7.5f+random(i*289+211)*6;
        float z=36+random(i*379+773)*86;
        tier(p,r,5,z,6,a,.74f,617+i*129,false);
        tier(p,r*.66f,z,z+17,6,a,.86f,379+i*419,false);
        if(i%3==0){
            strut(p,p,z+17,z+41,.67f,copper);
            lamp(p,z+42,1.01f,pearl);
        }
    }
    for(int i=0;i<12;i++){
        float a=i*tau/12+.27f;
        V p=polar(59,a);float z=48+random(371+i*21)*31;
        tier(p,9.2f,4,z,8,a,.69f,776+i*213,false);
        edge(polar(33,a),p,z-4,4.4f,steel);
        edge(polar(33,a),p,z-3.5f,.42f,gold*.8f);
    }
    // Transit stations and luminous running rails. Each sub-sector has a
    // distinct level; gaps allow sightlines to the structures below.
    auto viaduct=[&](float r,float z,float a,float b,float width,int id){
        int span=max(1,int((b-a)*r/14));
        for(int j=0;j<=span;j++){
            float d=a+(b-a)*j/span;
            V p=polar(r,d);
            strut(p,p,5,z,2.37f,steel);
            strut(polar(r+1,d),polar(r+1,d),5,z,.5f,copper);
            if(j<span){
                V q=polar(r,d+(b-a)/span);
                strut(p,q,z-12,z-2,.58f,copper*.69f);
                strut(p,q,z-2,z-12,.61f,rust);
            }
        }
        facade(r+width*.5f,a,b,z-8,z,steel,.32f,id*159);
        plate(r-width*.5f,r+width*.5f,z,a,b,shadow);
        arc(site,r+width*.5f,z+.18f,a,b,1.22f,copper);
        arc(site,r-width*.5f,z+.18f,a,b,.81f,vermilion);
        arc(site,r,z+.22f,a,b,.55f,rust);
        int gap=int((b-a)*r/2.21f);
        for(int j=0;j<gap;j++){
            float t=a+(b-a)*(j+.31f)/gap;
            edge(polar(r-width*.48f,t),polar(r+width*.48f,t),z+.37f,.38f,j%3?steel:copper);
        }
        for(int k:{-1,1}){
            float track=r+width*.25f*k;
            arc(site,track,z+.52f,a,b,.66f,k==1?brass:vermilion*.67f);
            float d=a+.025f;
            for(int j=0;d<b-.017f;j++){
                float total=(3.2f+random(81193*id+j*59+k)*14.f)/r;
                float energy=random(31879*id+j*111+k);
                arc(site,track,z+.72f,d,min(b,d+total*.75f),.96f,
                    (k==1?pearl:gold)*(energy*energy*1.13f));
                d+=total;
            }
        }
        for(int k=0;k<2;k++){
            float p=a+(.23f+k*.52f)*(b-a);
            arc(site,r,z+1,p,p+.063f,4.1f,steel);
            arc(site,r,z+1.1f,p,p+.063f,1.63f,k?frost*.62f:pearl*.93f);
        }
    };
    for(int j=0;j<4;j++){
        float a=.55f+j*tau/4;
        viaduct(109,58,a,a+1.51f,7.1f,j+1);
        viaduct(74,101,a+.09f,a+1.36f,5.8f,j+12);
    }
    // Octagonal beacon tower and structural buttresses.
    float yaw=.063f;
    for(int j=0;j<8;j++){
        float a=j*tau/8+yaw;
        V p=polar(45,a);
        float z=j%2?114:150;
        tier(p,8,5,z,6,a,.79f,381+j*123,false);
        strut(p,polar(29,a),z,z+74,2.2f,steel);
        strut(p,polar(29,a),z,z+74,.59f,brass);
    }
    tier(site,41,5,130,8,yaw,1,4891,true);
    tier(site,34,130,228,8,yaw,.97f,8731,true);
    tier(site,27,228,338,8,yaw,1,7133,true);
    tier(site,21,338,421,8,yaw,1.14f,7651,true);
    tier(site,15,421,488,8,yaw,1.21f,7731,true);
    tier(site,9,488,555,8,yaw,1.25f,8313,true);
    tier(site,5.1f,555,614,8,yaw,1.36f,15841,true);
    for(int j=0;j<4;j++){
        float a=j*tau/4+.16f;
        V foot=polar(17,a),tip=polar(6,a);
        strut(foot,tip,418,526,1.05f,brass);
        strut(foot,foot,417,473,.72f,copper);
        lamp(foot,473,1.03f,frost);
    }
    // Open observation balconies on the occupied levels.
    for(int j=0;j<3;j++){
        float r=48-9*j,z=164+107*j;
        float a=.53f+.85f*j;
        for(int k=0;k<2;k++){
            float start=a+k*tau*.5f,end=start+2.67f;
            for(int i=0;i<10;i++){
                float u=start+(end-start)*(i+.5f)/10;
                strut(polar(r-17,u),polar(r,u),z-47,z-3,1.01f,copper);
                edge(polar(r-17,u),polar(r,u),z,1.17f,steel);
            }
            facade(r,start,end,z-12,z,steel,.58f,8317*j+353*k);
            plate(r-5,r,z,start,end,steel);
            arc(site,r,z+.34f,start,end,1.12f,brass*.93f);
            arc(site,r-4,z+.25f,start,end,.62f,vermilion);
            arc(site,r-1,z+.45f,start,start+.68f,.79f,pearl*1.18f);
        }
    }
    strut(site,site,612,659,3.37f,steel);
    strut(site,site,611,682,1.39f,brass);
    strut(site,site,655,744,.84f,pearl*1.64f);
    for(int j=0;j<5;j++)arc(site,3.73f-j*.51f,618+8*j,0,tau,.61f,gold);
    lamp(site,743,2.06f,pearl*3.21f);
}
