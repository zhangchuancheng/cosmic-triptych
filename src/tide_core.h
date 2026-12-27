#pragma once

// Civic relay, modeled in the same world coordinates as the surrounding city.
// All decks are horizontal surfaces. Walls and struts interpolate the depth
// buffer between levels, so the railways can pass both before and behind them.
inline void tide_core() {
    if (bandY>2860*scale || bandY+SH<2290*scale) return;
    const V site{2012.f,2621.f};
    const float exposure=.87f;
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
        if(i==7||i==8||i==2||i==1||i==13||i==14)z=22+(z-36)*.22f;
        tier(p,r,5,z,6,a,.74f,617+i*129,false);
        tier(p,r*.66f,z,z+17,6,a,.86f,379+i*419,false);
        if(i%3==0&&z>48){
            strut(p,p,z+17,z+41,.67f,copper);
            lamp(p,z+42,1.01f,pearl);
        }
    }
    for(int i=0;i<12;i++){
        float a=i*tau/12+.27f;
        V p=polar(59,a);float z=48+random(371+i*21)*31;
        if(i==0||i==1||i==5||i==6)z*=.44f;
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
        viaduct(74,81,a+.09f,a+1.36f,5.8f,j+12);
    }
    // Branches returning to the underside. The chambers become quieter and
    // smaller towards the open well. Offset the arc ends with each level.
    for(int k=0;k<3;k++){
        float r=16+10*k;
        for (int j=0;j<5;j++){
            float start=j*tau/5.f+.31f*k;
            float stop=start+1.21f;
            float h=6+8*k+3*random(17*j+k);
            facade(r,start,stop,.9f,h,steel,.23f,179*j+91*k);
            plate(r-8.9f,r,h,start,stop,steel*.6f);
            arc(site,r,h+.1f,start,stop,.65f,copper*.76f);
            arc(site,r-7,h+.2f,start,stop,.63f,brass*.42f);
            for(int m=0;m<=9;m++){
                float a=mix(start,stop,m*.1f);
                edge(polar(r-6.8f,a),polar(r-1,a),h+.21f,.44f,(m%3?rust:brass)*.56f);
                if(m%4==0)lamp(polar(r-5.3f,a+.05f),h+.39f,.64f,pearl*.71f);
            }
        }
    }
    for(int i=0;i<9;i++){
        float a=tau*(i+.45f)/9.f, high=39+27*random(641*i+87);
        V pos=polar(42,a);
        tier(pos,5.4f,3,high,6,a,.62f,283*i+56,false);
        edge(polar(36,a),pos,26,1.9f,copper*.54f);
        strut(pos,polar(37.5f,a+.125f),high,high+18,.67f,gold*.64f);
    }
    // Each rail grows from the existing circular road. Its tangent, transverse
    // frame and elliptical cross section are calculated again at every floor.
    struct Section { V c,n; float z,r,t; };
    struct Point { V p; float h; };
    auto axis=[&](int k, float t) {
        float h=58+657*t*(1-.95f*expf(-141*t*t));
        float a=.37f+tau*k/3+3.92f*t+.27f*sinf(PI*t*2);
        float puff=powf(max(.0f,sinf(t*PI)),1.18f);
        float r=109*expf(-64.f*t*t)+puff*(48+14*cosf(t*PI));
        float rho=.42f+.58f*expf(-92.f*t*t);
        V xy=V{r*cosf(a),rho*r*sinf(a)};
        if(k==2){
            float valley=smooth(t/.135f)*(1.f-smooth((t-.093f)/.19f));
            xy=xy+V{-28,16}*valley;
        }
        V c=project(site+xy,h);
        return Point{c,h};
    };
    auto contour=[&](int k,float t){
        Point p=axis(k,t);
        V n=(axis(k,t+.001f).p-axis(k,t-.001f).p).rotate();
        n=n*(1/max(.00001f,n.len()));
        float r=1.41f+13.1f*powf(1-t,.66f)*(.84f+.21f*sinf(t*PI*3+.4f+k*.24f))+.92f*sinf(t*PI);
        r=mix(2.77f,r,smooth(t*5.1f));
        return Section{p.p,n,p.h,r,t};
    };
    auto spot=[&](Section f,float u,float lift=0.f) {
        float h=sqrtf(max(0.f,1.f-u*u));
        return Point{f.c+f.n*(u*f.r),f.z+f.r*.92f*h+lift};
    };
    auto wire=[&](Point p,Point q,float w,C c){
        V d=q.p-p.p;
        if(d.len()<.003f)return;
        V n=d.rotate()*(w/d.len());
        quad(p.p-n*.5f-d*.045f,n,d*1.09f,p.h-.045f*(q.h-p.h),(q.h-p.h)*1.09f,[&](float,float,C){return c;});
    };
    // Light bridges between adjoining strands. Slender suspension ties attach
    // to a different floor from the road deck on the opposite strand.
    for(int k=0;k<3;k++) for(float f:{.21f,.44f,.73f}) {
        float t=f+.043f*(k-1);
        Point a=axis(k,t),b=axis((k+1)%3,t+.03f);
        if((b.p-a.p).len()<24 || (f>.3f && ((k==1&&f>.5f) || k==2)))continue;
        auto joint=[&](float v,float off){
            V x=a.p+(b.p-a.p)*v;
            return Point{x+V{0.f,(11+off)*v*(1-v)+off},mix(a.h,b.h,v)-2-off};
        };
        for(int i=0;i<28;i++){
            float s=i/28.f,t=(i+1)/28.f;
            wire(joint(s,0),joint(t,0),2.75f,steel);
            wire(joint(s,-1),joint(t,-1),.38f,brass*.74f);
            wire(joint(s,.9f),joint(t,.9f),.33f,copper);
            if(i%2)wire(joint(s,-.16f),joint(t,-.16f),.61f,(i%5?gold:frost)*.73f);
            if(i%5==2){
                auto v=i<14?axis(k,f+.061f):axis((k+1)%3,f+.082f);
                wire(joint(s,-1.05f),v,.23f,copper*.72f);
            }
        }
    }
    constexpr int N=492;
    for(int k=0;k<3;k++){
        for(int j=0;j<N;j++){
            Section a=contour(k,j/float(N)),b=contour(k,(j+1)/float(N));
            float t=a.t;
            float angle=6.9f*t+1.33f*k;
            float energy=.67f+.43f*smooth((t-.52f)/.38f);
            // Occupied facades, with bands of mechanical floors, individual
            // apartments, a fine amber reveal and dark streaks of reflected glass.
            for(int i=0;i<20;i++){
                float u=i*.1f-1;
                auto p=spot(a,u),q=spot(b,u),s=spot(a,u+.1f);
                V d=q.p-p.p,w=s.p-p.p;
                float x=u+.05f;
                float spec=powf(sat(.5f+.5f*cosf(2.93f*x+angle)),4);
                float shine=.51f+.49f*cosf(2.42f*x+angle*.86f);
                int col=i+int(angle*1.9f),row=j/3;
                float tint=random(121*k+794*(col/3)+row/9);
                C glass=C{3,6,9}*(1+1.83f*spec)+rust*(.1f+.28f*shine)*tint;
                C emit=tint>.78f?frost:tint<.35f?gold:pearl;
                float occ=random(51*k+197*col+36501*row);
                float bright=random(71*k+row*37);
                quad(p.p-d*.055f-w*.045f,w*1.09f,d*1.11f,p.h,q.h-p.h,[&](float u,float v,C){
                    float height=(j%3+v)/3;
                    C c=glass*(.43f+shine*.66f);
                    if(u<.15f||height<.14f)c=c*.34f;
                    else if(height<.75f&&u<.82f&&occ<.18f+.26f*bright){
                        c+=emit*((.23f+.75f*bright)*(.43f+tint*.66f));
                    }
                    if(j%23==0)c+=brass*.25f;
                    return c*energy;
                });
            }
            // A dark silver return and a fine reflective edge split at the crest.
            for(int l=0;l<25;l++){
                float phi=.251327f*l+angle;
                float x=cosf(phi),y=cosf(phi+6.9f/N);
                bool main=l%4==0;
                float gain=.23f+.55f*powf(.5f+.5f*cosf(phi*.89f+angle*.53f),2);
                if(sinf(phi)<.1f || (!main && (l%2==0||fabs(x)>.68f)))continue;
                auto p=spot(a,x,2.7f),q=spot(b,y,2.7f);
                wire(p,q,main?1.19f:.53f,steel);
                p.h+=.11f;q.h+=.11f;
                wire(p,q,main?.56f:.22f,(main?gold:brass)*(gain*energy));
            }
            for(float sign:{-1.f,1.f}){
                float shine=powf(.5f+.5f*cosf(angle+sign*1.7f),3);
                auto p=spot(a,sign,3.9f),q=spot(b,sign,3.9f);
                wire(p,q,1.73f,steel);
                p.h+=.2f;q.h+=.2f;
                wire(p,q,.82f,(sign<0?pearl:gold)*((.43f+shine*.64f)*energy));
                auto wing=[&](float u){
                    return (1.f+(.36f+.26f*cosf(14*u+sign*2.8f+k))*smooth(u*6))*sign;
                };
                float span=wing(t);
                auto r=spot(a,span),s=spot(b,wing(b.t));
                wire(r,s,.63f,(sign<0?gold:copper)*.7f);
                if(j%7==0){
                    wire(r,p,.46f,brass*.59f);
                    wire(r,spot(contour(k,min(1.f,t+.014f)),sign),.2f,gold*.42f);
                }
                // Local express links run along the raised seam. A short
                // ribbon of pearl lights gives the sheath a readable scale.
                if(t<.89f && sign==(k==1?1.f:-1.f)){
                    auto x=spot(a,sign*1.12f,4.1f),y=spot(b,sign*1.12f,4.1f);
                    wire(x,y,1.47f,steel*.66f);
                    x.h+=.15f;y.h+=.15f;
                    wire(x,y,.39f,copper*.7f);
                    if(t>.07f && (j+91*k)%177<41){
                        int u=(j+91*k)%177;
                        x.h+=.11f;y.h+=.11f;
                        wire(x,y,u==40?1.f:1.56f,brass*.62f);
                        x.h+=.15f;y.h+=.15f;
                        wire(x,y,.75f,u==40?pearl*1.63f:(u%4?pearl*.89f:steel));
                    }
                }
                if(j%39==0){
                    wire(r,s,1.1f,pearl*.87f);
                }
            }
            if(j%31==0){
                for(int i=-9;i<9;i++){
                    auto a0=spot(a,i/9.f,4.93f),a1=spot(a,(i+1)/9.f,4.93f);
                    wire(a0,a1,.87f,steel);
                    a0.h+=.14f;a1.h+=.14f;
                    wire(a0,a1,.32f,brass*.67f);
                }
            }
        }
    }
    strut(site,site,711,744,.78f,pearl*.73f);
    lamp(site,743,1.69f,pearl*1.9f);
}

