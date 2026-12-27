#pragma once
// The blocks share a family of ruled surfaces. A short block has a recessed
// court, a tall one opens into separate inhabited veins and crossed braces.
// No global RNG is consumed, even when the current band clips a whole block.
namespace crystal {
const C soot{9,2,4}, hematite{26,6,8}, red{114,11,8}, rust{112,29,13},
        copper{193,56,19}, ember{248,97,42}, foil{248,164,102};
struct Growth {
    V p,d;
    float w,l,H,power;
    unsigned seed;
    int type;
    float phase,hand,amount;
    struct Arc { V m;float angle,rx,ry,h; };
    // Local azimuth around the shaft. The crest moves away from the
    // centerline at mid height, opening a space between adjacent lobes.
    Arc shape(int wing,float h) const {
        float u=h/H,q=phase+u*amount*hand;
        float bend=sinf(PI*u);
        float r=.97f-.21f*u;
        float offset=0,thin=.97f;
        if(type==0){              // rippled cladding around a lightwell
            r*=1.f-.17f*sinf(PI*1.19f*u);
            thin=.81f+.16f*rnd(seed+31);
        }else if(type==1){        // two skew leaves joining at the crown
            q+=PI*wing;
            offset=.29f+.48f*bend;
            r=.70f-.26f*bend-.126f*u;
            thin=1.29f;
        }else if(type==2){        // a stepped, terraced air shaft
            r*=.84f+.13f*cosf(PI*u*2.5f+.26f);
            offset=.16f*sin(PI*u);
            thin=.65f+.36f*rnd(seed+54);
        }else{                    // cantilevered half-height side shoots
            q+=wing*2.0943951f;
            offset=wing?.47f+.26f*bend:.115f+.23f*bend;
            r=wing?.45f-.12f*u:.74f-.27f*u;
            thin=wing?.84f:.95f;
        }
        V s={cosf(q),sinf(q)};
        return {{offset*s.x,offset*s.y},q,r,r*thin,h};
    }
    V point(Arc a,float angle,float r=1) const {
        if(type==0)r*=.91f+.136f*cosf(3.f*angle+phase);
        if(type==2)r*=.93f+.123f*cosf(3.f*angle+phase*.41f);
        float x=cosf(angle)*r*a.rx,y=sinf(angle)*r*a.ry;
        float c=cosf(a.angle),s=sinf(a.angle);
        V xy=p+d*(.5f*w*(a.m.x+c*x-s*y))+d.rotate()*(.5f*l*(a.m.y+s*x+c*y));
        return project(xy,a.h);
    }
    void rail(V a,V b,float low,float high,float width,C c) const {
        V v=b-a;
        float span=v.len();if(span<.019f)return;
        V n=v.rotate()*(width/span);
        quad(a-n*.5f-v*.03f,n,v*1.06f,low,high-low,[&](float,float,C){return c;});
    }
    void cladding(Arc b,Arc t,int m,int row,int wing) const {
        const float da=2.f*PI/m;
        unsigned n=seed+wing*7261u;
        const float floors=max(1.f,roundf((t.h-b.h)/2.4f));
        V q0=point(b,0),p0=point(t,0);
        for(int j=0;j<m;j++){
            V q1=point(b,(j+1)*da),p1=point(t,(j+1)*da);
            V A=((q1-q0)+(p1-p0))*.5f,D=((p0-q0)+(p1-q1))*.5f;
            float len=A.len();
            float k=(j+.5f)*da+b.angle;
            float sun=.49f+.36f*cosf(k+2.92f);
            float glint=max(0.f,cosf(2*k+phase-.38f));glint*=glint;glint*=glint;
            float level=.49f+.51f*t.h/H;
            float gain=power*level*(.84f+.46f*rnd(n+87*j))*(1.f+.46f*sat(H/89));
            C base=(hematite*(.45f+.5f*sun)+red*(.07f+.26f*sun)+copper*(.065f*glint))*gain;
            C rim=(red*.43f+copper*(.14f+.67f*glint))*gain;
            int count=max(1,int(len/.97f));
            unsigned side=n+j*3317+row*76613;
            // Center the affine patch on its curved face. Adjacent webs
            // overlap under the upright at each edge.
            V foot=(q0+q1)*.5f-A*.559f;
            quad(foot,A*1.118f,D,b.h,t.h-b.h,[&](float u,float v,C){
                float a=u*count, y=v*floors;
                int ix=int(a),iy=int(y);
                float x=a-ix,f=y-iy;
                float bay=rnd(side+ix*1367+iy*431);
                float family=rnd(side/9+iy*31);
                C ink=base;
                if(x<.13f || f<.16f)ink=base*.41f;
                else if(x<.87f && f<.75f && bay<.13f+.43f*family){
                    C lamp=(bay<.081f?foil:(family>.33f?ember:copper));
                    ink+=lamp*(gain*(.42f+1.19f*rnd(side+381+iy*1213+ix)));
                }
                if(f>.81f && f<.924f)ink+=rim*.26f;
                if((j+row*3)%7==0 && u<.25f)ink+=rim*.36f;
                return ink;
            });
            bool major=j%3==0;
            rail(q0,p0,b.h+.07f,t.h+.07f,major?.45f:.27f,major?rim:base*1.48f);
            if(major&&glint>.47f)rail(q0,p0,b.h+.15f,t.h+.15f,.3f,ember*(gain*(.54f+.68f*glint)));
            if(H>32&&j==m/2){
                rail(q0,p0,b.h+.13f,t.h+.13f,.51f,ember*(gain*(.52f+glint)));
                if(row%3==1)rail(q0,q0+(p0-q0)*.42f,b.h+.22f,mix(b.h,t.h,.42f)+.22f,.4f,foil*gain);
            }
            if(row%3==1||type==2)line(p0,p1,.29f,t.h+.08f,rim*.79f);
            q0=q1;p0=p1;
        }
    }
    // Narrow service balcony. At the crown the balustrade curls around a
    // second illuminated inside wall visible through an open center.
    void deck(Arc a,int m,float ri,float ro,int k,bool top)const {
        const float da=2.f*PI/m;
        for(int j=0;j<m;j++){
            float u=j*da;
            V b=point(a,u,ri),e=point(a,u,ro),c=point(a,u+da,ro);
            V v=c-e;
            int strips=top?4:2;
            float lightness=.5f+.38f*cosf(u+a.angle+2.7f);
            float br=power*(.54f+.89f*lightness)*(.52f+.58f*rnd(seed+427*j+41*k));
            C paint=red*(.89f+.66f*rnd(seed+71*k));
            for(int h=0;h<strips;h++){
                V q=v*((h+.5f)/strips);
                V p0=b+q*(ri/ro);
                V s=v*(1.28f/strips);
                quad(p0-s*.5f,s,e+q-p0,a.h+.2f,0,[&](float,float depth,C){
                    C cc=paint;
                    if(h==0)cc=hematite;
                    if(h==2&&depth>.25f&&depth<.67f)cc=rust*.37f;
                    if(depth<.16f)cc=hematite;
                    if(depth>.75f&&depth<.83f)cc=copper*.97f;
                    return cc*br;
                });
            }
            line(e,c,top?.49f:.34f,a.h+.33f,(j%4?copper:ember)*br);
            if(top){
                V q=point(a,u+da,ri);
                line(b,q,.32f,a.h+.41f,(j%3?rust:copper)*(br*1.3f));
                if(j%3==1)line(b,e,.29f,a.h+.45f,ember*(br*.91f));
                if(j%5==3 && rnd(seed+j)>.57f)
                    line(e,e+v*.24f,.58f,a.h+.55f,foil*(br*1.43f));
            }
        }
    }
    void shoot(int wing,float top,int sides) const {
        int floors=max(1,int(ceilf(top/(H>60?9.6f:7.f))));
        Arc b=shape(wing,0);
        for(int k=1;k<=floors;k++){
            Arc end=shape(wing,top*k/floors);
            cladding(b,end,sides,k,wing);
            if(k<floors){
                if(type==2||(type==0&&k%4==2)||(type==1&&k%6==1))
                    deck(end,sides,.96f,1.12f,k,false);
            }else{
                float gap=type==0?.52f:type==2?.47f:.29f;
                Arc lower=shape(wing,max(0.f,top-min(2.8f,top*.23f)));
                lower.rx*=gap;lower.ry*=gap;
                deck(lower,sides,.012f,1.f,17,false);
                deck(end,sides,gap,1.044f,18,true);
                if(H>64&&wing==0&&rnd(seed+192)>.37f){
                    float h=top+min(16.f,H*.091f);
                    V a=point(end,.69f,.93f),q=a+(p-V{2440,5070})*((h-top)/7700.f);
                    rail(a,q,top+.34f,h,.39f,copper*power);
                    line(q-V{.42f,.39f},q+V{.42f,.39f},.95f,h+.1f,
                         (rnd(seed+295)>.79f?foil:lava)*(power*2.23f));
                }
                if(sides>=10){
                    V u=point(end,.4f,gap),v=point(end,3.5f,gap);
                    line(u,v,.4f,top+.68f,rust*power);
                    line(u,(u+v)*.5f,.21f,top+.74f,ember*(power*.7f));
                }
            }
            b=end;
        }
    }
    void draw()const{
        int sides=type==1?8:type==3?7:type==0?15:(rnd(seed+901)>.26f?9:6);
        shoot(0,H,sides);
        if(type==1){
            shoot(1,H*(.85f+.15f*rnd(seed+3991)),sides);
            // Narrow transit links at the edges of the atrium.
            for(float t:{.2f,.64f,.84f}){
                float h=H*t;
                Arc a=shape(0,h),b=shape(1,h);
                V u=point(a,PI,.53f),v=point(b,PI,.53f);
                line(u,v,1.66f,h,hematite*power);
                line(u,v,.35f,h+.1f,copper*(power*.7f));
                if(t>.5f){
                    Arc c=shape(1,h-H*.074f);
                    rail(u,point(c,PI,.77f),h,h-H*.074f,.29f,rust*power);
                }
            }
        }
        if(type==3){
            shoot(1,H*(.45f+.35f*rnd(seed+341)),6);
            shoot(2,H*(.27f+.27f*rnd(seed+351)),7);
        }
    }
};
inline bool grow(V p,V d,float w,float l,float z,float power,int kind,unsigned seed){
    float chance=rnd(seed+19687);
    float district=.5f+.5f*sinf(.029f*p.x+.041f*p.y+kind*.31f);
    if(chance> (z>64?.72f:.26f+.16f*district))return false;
    float lo=min(p.y,project(p,z).y),hi=max(p.y,project(p,z).y);
    if((hi+26)*scale<bandY||(lo-26)*scale>bandY+SH)return true;
    float q=rnd(seed+73);
    int type=z>64?(q<.55f?1:q<.76f?3:q<.89f?2:0):
                   (q<.35f?0:q<.7f?2:q<.94f?3:1);
    float spin=(z>64?.8f:0.f)+.36f+.73f*rnd(seed+521);
    if(type==0||type==2)spin*=.47f;
    Growth{p,d,w,l,z,power,seed,type,rnd(seed+83)*PI,rnd(seed+781)<.5f?1.f:-1.f,spin}.draw();
    return true;
}
}

