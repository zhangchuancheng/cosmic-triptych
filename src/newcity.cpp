// New City. 4000x6000 design units, subpixel shading at 16000x24000.
#include "district_raster.h"
#include "capital.h"
#include "metro.h"
#include "arena.h"
#include "skywatch.h"

// Night districts are generated in local street coordinates. A block has a podium,
// one or two towers, cladding and a roof, all projected from the same origin.
namespace city2 {
const V stations[]={{1330,2020},{2190,3680},{3025,2520}};
const C shadow{7,3,6}, clay{134,17,16}, brass{227,79,32}, steel{51,38,44}, darkglass{15,13,23};
const V heartPt{2012,2621};
int towers2=0, pads=0, count=0, clusters=0;
float sq(float a){return a*a;}
float oval(float x,float y,float cx,float cy,float a,float b){
    return expf(-sq((x-cx)/a)-sq((y-cy)/b));
}
void rim(V cen,V A,V B,float z,float w,C col,int n=24,float start=0,float end=2*PI){
    V prev=cen+A*cosf(start)+B*sinf(start);
    for(int i=1;i<=n;i++){
        float t=mix(start,end,float(i)/n);
        V now=cen+A*cosf(t)+B*sinf(t);
        line(prev,now+(now-prev)*.055f,w,z,col);prev=now;
    }
}
struct Lot{
    V p,d;
    float power;
    int kind;
    unsigned id;
    C trim,window,panel;
    float occupancy;
    Lot(V at,V orient,float key,int form):p(at),d(orient),power(key),kind(form){
        id=state++*163457u;
        trim=R()<.71f?brass:light;
        window=R()<.04f?C{136,185,218}:(R()<.67f?C{248,139,68}:C{255,210,152});
        panel=R()<.57f?clay:(R()<.62f?C{83,15,18}:C{102,48,43});
        occupancy=.08f+.51f*R();
    }
    V at(float x,float y,float h){return project(p+d*x+d.rotate()*y,h);}
    void stroke(float x,float y,float x2,float y2,float h,float weight,C col){
        line(at(x,y,h),at(x2,y2,h),weight,h,col*power);
    }
    void patch(float x,float y,float w,float l,float z,C color){
        V a=at(x,y,z);
        quad(a,at(x+w,y,z)-a,at(x,y+l,z)-a,z,0,[&](float,float,C){return color*power;});
    }
    // Every facade has distinct rows of lit rooms, mullions, and mechanical floors.
    void block(float x,float y,float w,float l,float h0,float h1,float energy,int material){
        float a=x-w*.5f,b=y-l*.5f;
        V A=d*w,B=d.rotate()*l;
        V start=p+d*a+d.rotate()*b;
        unsigned seed=id+(unsigned)(h0*537);
        float strength=power*energy;
        float bright=(.38f+1.1f*R());
        float base=R();
        auto wall=[&](V pos,V span,V normal){
            V origin=project(pos,h0),edge=project(pos,h1)-origin;
            float len=span.len();normal=normal*(1/normal.len());
            if(edge.dot(normal)>.0f)return;
            float sun=sat(normal.dot({-.54f,-.84f}));
            float refl=sat(normal.dot({.84f,-.53f}));
            V width=span*(1+h0/7700);
            int cols=max(3,int(len/(1.18f+.42f*base)));
            int levels=max(2,int((h1-h0)/2.37f));
            C skin=(clay*(.064f+.345f*sun)+darkglass*(.33f+refl*.8f));
            bool crown=(material==2||rnd(seed)>.62f);
            quad(origin,width,edge,h0,h1-h0,[&](float u,float v,C){
                float uu=u*(1+h0/7700)/(1+mix(h0,h1,v)/7700);
                float X=uu*cols,Y=v*levels;
                unsigned i=int(X),j=int(Y);
                float dx=X-i,dy=Y-j;
                unsigned bay=seed+i*931u+j*32089u;
                float room=rnd(bay),row=rnd(seed+j),col=rnd(seed+i*772u);
                C c=skin*(.36f+.64f*v)*(.58f+.55f*col);
                if(material==1){
                    if(dy<.13f)c+=clay*(.24f+.16f*sun);
                    if(i%5==0&&dx<.32f)c+=brass*(.19f+.3f*row);
                }else if(material==2){
                    if(dx<.14f)c+=panel*.36f;
                    if(j%11==0&&dy<.5f)c+=trim*.37f;
                }
                if(dy>.17f&&dy<.82f&&dx>.14f&&dx<.87f){
                    if(room<occupancy*(.41f+.82f*row+.22f*col)){
                        float reflection=rnd(bay+13);
                        c+=(reflection>.94f?ice:window)*((.26f+.90f*row)*(.36f+.8f*reflection)*bright);
                    }else c+=darkglass*(.5f+.74f*col);
                }
                if(min(uu,1-uu)*len<.36f)c+=trim*(.16f+.45f*(material==2));
                if(crown&&v>.921f&&dy<.74f)c+=trim*.72f;
                if(kind==3&&i%7==0&&dx>.18f&&dx<.64f)c+=brass*1.13f;
                return c*strength;
            });
        };
        wall(start,A,B*(-1));wall(start+A,B,A);wall(start+B,A,B);wall(start,B,A*(-1));
        V O=project(start,h1);
        V projA=A*(1+h1/7700),projB=B*(1+h1/7700);
        C roof=(panel*(.22f+.86f*base)+oxide*(.055f+.11f*base));
        if(material==2)roof=roof*.62f;
        quad(O,projA,projB,h1,0,[&](float u,float v,C){
            float a=u*w,b=v*l,e=min(a,b),f=min(w-a,l-b);
            C c=roof*(.72f+.31f*rand2(int(a*2),int(b*2)));
            if(e<.43f)c+=trim*(.25f+.60f*base);
            else if(e<.87f)c=c*.24f;
            if(f<.56f)c+=lava*.21f;
            if(material==1&&int(a*1.8f)%6==0)c=c*.7f;
            if(material==2&&f<.22f)c+=trim*.43f;
            if(e>1.2f&&f>1.2f&&material==2){
                int nx=int(a*.56f),ny=int(b*.87f);
                if(nx%2==0)c=c*.68f;
                if((ny+7)%7==0)c+=brass*.27f;
            }
            return c*strength;
        });
        count++;
    }
    void roofscape(float w,float l,float h,bool tall){
        int type=(int)(rnd(id+41341)*9);
        if(type==4&&min(w,l)>10.5f&&tall){
            V center=at(0,0,h+.25f);
            float r=min(w,l)*.377f;
            patch(-r,-r,r*2,r*2,h+.35f,darkglass);
            rim(center,d*r,d.rotate()*r,h+.5f,.66f,light*power);
            for(int s:{-1,1})stroke(.36f*s*r,-.56f*r,.36f*s*r,.56f*r,h+.68f,.83f,light);
            stroke(-.34f*r,0,.34f*r,0,h+.73f,.58f,light);pads++;
        }else{
            int n=min(4,int(w/4)),m=min(3,int(l/4));
            for(int i=0;i<n;i++)for(int j=0;j<m;j++){
                float seed=rnd(id+783*i+96*j);
                if(seed<.42f)continue;
                float a=w*.72f/n,b=l*.72f/m;
                float x=-.36f*w+i*a,y=-.36f*l+j*b;
                patch(x+.5f,y+.8f,a*.83f,b*.70f,h+.13f,shadow);
                patch(x,y,a*.83f,b*.70f,h+.25f,steel*(.48f+seed));
                stroke(x,y,x+a*.82f,y,h+.51f,.4f,trim*(.28f+seed*.51f));
                if(seed>.69f&&a>3.7f){
                    V cen=at(x+.4f*a,y+.36f*b,h+.53f);
                    float r=min(a,b)*.22f;
                    rim(cen,d*r,d.rotate()*r,h+.59f,.5f,shadow*power,9);
                }else{
                    for(float t=.56f;t<b*.6f;t+=1.09f)stroke(x,y+t,x+a*.7f,y+t,h+.43f,.36f,shadow);
                }
            }
        }
        // Black-blue solar glass, safety rails, ventilation ducts and rooftop gardens.
        if(type==7&&w>8&&l>8){
            float aw=w*.66f,al=l*.54f;
            patch(-aw*.5f,-al*.5f,aw,al,h+.72f,C{19,22,33});
            for(int j=0;j<=5;j++)stroke(-aw*.5f+aw*.2f*j,-al*.5f,-aw*.5f+aw*.2f*j,al*.5f,h+.85f,.24f,C{118,91,84});
            for(int j=0;j<=3;j++)stroke(-aw*.5f,-al*.5f+al/3*j,aw*.5f,-al*.5f+al/3*j,h+.88f,.18f,C{67,67,86});
            stroke(-aw*.5f,-al*.5f,aw*.5f,-al*.5f,h+.91f,.32f,light*.72f);
        }else if(type==1&&w>11&&l>8){
            for(int j=0;j<10;j++){
                float u=w*(rnd(id+j*4321)-.5f)*.61f,v=l*(rnd(id+j*3225)-.5f)*.61f;
                float r=.59f+rnd(id+j*76);
                V c=at(u,v,h+2);
                rim(c,d*r,d.rotate()*r,h+2,.97f,C{19,21,14}*power,7);
                rim(c,d*r,d.rotate()*r,h+2.2f,.52f,C{98,64,27}*power,7,3.55f,5.84f);
            }
        }else if(type==6&&w>10&&l>9){
            float y=-l*.38f;
            stroke(-w*.27f,y,w*.28f,y,h+1,.83f,brass*.9f);
            stroke(-w*.28f,y,-w*.28f,l*.31f,h+1,.78f,steel);
            stroke(-w*.32f,y,-w*.32f,l*.31f,h+1.1f,.33f,trim);
        }
        if((tall&&type!=4)||rnd(id+1234)>.944f){
            V u=at(.29f*w,.216f*l,h);
            V v=at(.29f*w,.216f*l,h+3+h*(.1f+.18f*rnd(id)));
            line(u,v,.62f,h*1.3f,trim*(power*.82f));
            line(v,v+V{.55f,1.32f},1.38f,h*1.31f,(type%2?lava:light)*(4.25f*power));
            beacons++;
        }
    }
    void develop(float w,float l,float z){
        bool tall=z>64;
        if(tall)towers2++;
        float a=0;
        if(z>21&&kind!=0){
            a=min(18.f,z*.26f);
            block(0,0,w,l,0,a,.92f,1);
            w*=.84f;l*=.84f;
        }
        if(kind==2&&z>36){
            block(0,0,w,l,a,z*.62f,.82f,2);
            a=z*.62f; w*=.78f;l*=.78f;
        }
        block(0,0,w,l,a,z,1.f,kind%3);
        roofscape(w,l,z,tall);
        if(tall&&kind==3){
            for(int s:{-1,1})stroke(-.5f*w,s*l*.45f,.5f*w,s*l*.45f,z+.6f,.61f,window*1.9f);
        }
    }
};
void blocks(){
    state=721885;
    // Districts turn along the fingerprint; a shared angle within each street block
    // keeps terraces aligned, with finer orthogonal grids under the artery lights.
    for(int y=-1;y<64;y++)for(int x=-1;x<42;x++){
        V b{x*98.f+49,y*97.f+48.5f};
        float zone=noise(b.x+97,b.y,310);
        float f=noise(b.x+565,b.y,730);
        float arch=.13f+.27f*sin(b.y*.003f+b.x*.002f)+.46f*f;
        float lighting=.59f+.7f*R();
        int kind=int(R()*4);
        bool landmark=R()<.088f;
        int nx=4+int(R()*4),ny=4+int(R()*5);
        if(landmark){nx=4;ny=4;}
        float w=96.f/nx,l=94.f/ny;
        for(int a=0;a<nx;a++)for(int i=0;i<ny;i++){
            V p=b+V{w*(a+.5f)-48,l*(i+.5f)-47};
            p=p+V{37*sin(.0028f*p.y-.0011f*p.x)+18*cos(.006f*p.x+.004f*p.y),35*cos(.00173f*p.x+.0027f*p.y)+26*sin(.004f*p.y-.0021f*p.x)};
            if(p.x<0||p.x>4000||p.y<0||p.y>5400)continue;
            float dc=(p-heartPt).len();
            if(dc<138)continue;
            Map m(p.x,p.y);
            if(m.signal<.005f||m.alpha<.001f||R()>.54f+.48f*m.alpha)continue;
            V n{sample(p.x+7,p.y)-sample(p.x-7,p.y),sample(p.x,p.y+7)-sample(p.x,p.y-7)};
            float t=arch;
            if(n.len()>.07f){
                float delta=atan2(n.y,n.x)+.5f*PI-arch;
                delta-=.5f*PI*roundf(delta*2.f/PI);
                t+=delta*(.25f+.47f*f);
            }
            V axis{cosf(t),sinf(t)};
            float key=m.alpha*lighting*m.surface;
            bool tall=R()<(landmark?.268f:.028f+.06f*zone*zone)&&m.signal>.55f;
            float z=4+(9+31*zone)*powf(R(),1.7f);
            if(tall)z+=68+R()*128;
            if(landmark)z+=R()*24;
            float gain=.45f+.55f*smooth(m.signal*1.6f);
            z*=gain*(.82f+.4f*zone)*(.55f+.45f*m.alpha);
            for(V s:stations)if((p-s).len()<180.f)z=min(z,51+19*R());
            if(dc<200)z*=.63f;
            if((p-V{662,4177}).len()<129)z=min(z,13.f);
            if((p-V{2972,1341}).len()<154)z=min(z,12.f);
            if((p-V{3257,3430}).len()<126)z=min(z,22.f);
            float rw=w*(.60f+.31f*R()),rl=l*(.63f+.28f*R());
            if(m.signal<.24f){rw*=.75f;rl*=.73f;}
            Lot lot(p,axis,key*(.63f+.40f*gain),kind);
            lot.develop(rw,rl,z);
            clusters++;
        }
    }
}
}


// A single departing aircraft. Shade the wing panels, nacelles, fuselage and
// swept tail in tangent space; the wake is a pair of circular arcs, not road lights.
namespace city2{

// A wheel straddles a bridge in the southeast. Double rim, triangular truss,
// capsules with glazing, spoke wires, two A-frames and traffic below the axle.
void eye_bridge(){
    V center{3257,3450},axis{.9478f,.3189f},n=axis.rotate();
    auto at=[&](float u,float v,float h){return project(center+axis*u+n*v,h);};
    auto deck=[&](float u,float v,float w,float l,float z,C colour){
        auto a=at(u,v,z);quad(a,at(u+w,v,z)-a,at(u,v+l,z)-a,z,0,[&](float,float,C){return colour;});
    };
    float deckH=32;
    for(int side:{-1,1}){
        for(int i=0;i<27;i++){
            V u=at(side*(200+i*1.63f),-2,29-i);
            V v=at(side*(202+i*1.63f),-2,28-i);
            line(u,v,24.2f,31-i,C{31,6,7});
            for(int g:{-1,1})line(u+n*(10*g),v+n*(10*g),1.32f,32-i,(i%3?brass:light)*(.95f-i*.026f));
        }
    }
    deck(-203,-13,406,26,deckH,shadow);
    deck(-203,-11,406,22,deckH+.3f,C{45,8,9});
    for(float s:{-1.f,1.f}){
        deck(-202,s*10,404,1,deckH+.4f,brass);
        deck(-202,s*1,404,.48f,deckH+.5f,clay);
        for(int j=-40;j<=40;j++){
            float x=j*4.87f;
            deck(x,s*5.2f,2,.35f,deckH+.71f,tangerine*.49f);
            deck(x,s*10,1.01f,1.05f,deckH+1,light*1.64f);
            if(rnd(j*4651u+(s<0?174u:31u))>.67f){
                float y=s*(j%2?2.42f:6.53f);
                deck(x,y,3.63f,1.86f,deckH+1,steel);
                deck(x+.5f,y+.17f,2.1f,1.6f,deckH+1.4f,darkglass);
                for(float off:{0.f,1.15f})deck(x+(s>0?2.97f:0.f),y+off,.76f,.61f,deckH+2,(s>0?light:lava)*2.61f);
            }
        }
        for(float a:{-1.f,1.f}){
            deck(71*s-8,17*a-6,16,12,37,brass*.58f);
            deck(71*s-7,17*a-5,14,10,38,darkglass);
            for(int j=0;j<4;j++)deck(71*s-6+j*3.57f,17*a-4.6f,.65f,8,39,light*.75f);
            line(at(71*s,17*a,39),at(0,11*a,128),4.9f,65,steel);
            line(at(71*s,17*a,39),at(0,11*a,128),2.1f,66,light*.94f);
        }
    }
    // The lower edge is behind the axle, the upper half is nearer the observer.
    const int count=48;
    auto wheel=[&](float a,float r,float offset){
        float sn=sinf(a)*r;
        return at(cosf(a)*r,offset-.24f*sn,128+.986f*sn);
    };
    for(int j=0;j<count;j++){
        float f=2*PI*j/count,g=2*PI*(j+1)/count;
        for(int s:{-1,1}){
            V a=wheel(f,84,s*3), b=wheel(g,84,s*3), c=wheel(f,79,s*2);
            float z=130+sin(f)*50;
            line(a,b,2.1f,z,steel);
            line(a,b,.84f,z+.3f,tangerine*1.92f);
            line(c,b,.59f,z+.64f,light*.94f);
            line(c,wheel(g,79,s*2),.87f,z+.7f,C{184,144,110});
            line(c,wheel(f+.5f*(g-f),83,-s*2),.41f,z+.87f,tangerine*.72f);
        }
        V q=wheel(f,82,0);
        line(at(0,0,128),q,.35f,73,C{163,86,41});
        line(q,wheel(f,87,0),1.2f,186,brass);
        V capsule=wheel(f,87,0);
        auto patch=[&](float w,float l,int z,C col){
            quad(capsule-axis*(w*.5f)-n*(l*.5f),axis*w,n*l,z,0,[&](float,float,C){return col;});
        };
        patch(5.75f,4.83f,187,C{44,27,26});
        patch(4.52f,3.72f,188,(j%3?light:ice)*.69f);
        patch(4.18f,2.36f,189,darkglass);
        patch(3.83f,1.43f,190,brass*.83f);
        line(capsule+n*1.76f,capsule+n*1.9f+axis*.71f,1.2f,191,light*2.75f);
    }
    V atHub=at(0,0,128);
    for(int j=0;j<6;j++)rim(atHub,axis*(8-j),n*(6.f-.78f*j),198+j,1.21f,j==0?light:(j==5?ice*3:brass*.36f));
}

void nightflight(){
    V p{958,3554},D{.794f,-.608f};
    V N=D.rotate();
    float sz=.96f;
    auto pos=[&](float u,float v){return p+(D*u+N*v)*sz;};
    auto halo=[&](V center,float sigma,C colour,int layer){
        V a{sigma*5.f,0},b=a.rotate();
        quad(center-(a+b)*.5f,a,b,layer,0,[&](float u,float v,C c){return c+colour*expf(-12.5f*(sq(u-.5f)+sq(v-.5f)));});
    };
    // Scattered light inside two thin, diverging condensation trails.
    for(int s:{-1,1}){
        float r=1450.f+21*s;
        auto arc=[&](float l){
            return pos(-14-r*sinf(l/r),s*21+(r*(1-cosf(l/r)))+l*.006f*s);
        };
        for(float l=0;l<590;l+=2.4f){
            V a=arc(l),b=arc(l+2.45f);
            float f=expf(-l/177.f)*smooth((590-l)/244.f)*(.67f+.55f*noise(a.x,a.y,60));
            for(int k=0;k<2;k++){
                float bw=(k==0?6.7f:1.1f)+l*(k==0?.036f:.011f);
                V dir=b-a,normal=dir.rotate()*(bw/dir.len());
                quad(a-normal*.5f,dir,normal,960+k*.1f,0,[&](float u,float v,C c){
                    float w=expf(-14*sq(v-.5f))*f;
                    return c+(k==0?C{41,12,6}:C{200,94,45})*w;
                });
            }
        }
    }
    // Curved swept wings with ground reflection and engines on pylons.
    V begin=pos(-85,-82);
    quad(begin,D*(170*sz),N*(164*sz),1000,0,[&](float u,float v,C back){
        float x=u*170-85, y=v*164-82,b=fabsf(y);
        C out=back;
        float sign=y>0?1.f:-1.f;
        auto engine=[&](float a,float r,float span){
            float dx=(x-a)/span, dy=(b-r)/3.81f;
            if(fabsf(dx)>1||fabsf(dy)>1-.24f*sq(dx))return;
            float sun=powf(sat(1-fabsf(dy+sign*.44f)),3);
            out=C{43,19,15}+C{179,127,99}*(sun*1.22f)+light*(.3f*(1+dy*sign));
            if(dx>.77f)out=dx>.88f?ice*.94f:brass*1.1f;
            if(dx<-.67f)out=C{21,13,17};
            if(dx<-.85f&&fabsf(dy)<.54f)out=ice*2.1f;
        };
        engine(-2,21,11);
        auto foil=[&](float root,float sweep,float depth,float span){
            if(b>span)return;
            float s=b/span;
            float leading=root-b*sweep-6.2f*powf(s,9);
            float chord=depth*(1-.87f*s);
            if(s<.32f)chord+=(.32f-s)*depth*.9f;
            if(x>leading||x<leading-chord)return;
            float q=(leading-x)/chord;
            out=(C{163,97,66}+C{129,134,138}*sat(1-1.65f*q))*(.8f-.25f*sign+.23f*s);
            if(q<.071f)out=light*1.55f;
            if(q>.70f)out=out*.41f;
            if(q>.794f&&q<.918f)out+=light*.27f;
            if(fmodf(b,8.7f)<.38f&&q>.28f)out=out*.41f;
            if(s>.908f)out=brass*1.1f;
            if(s>.966f)out=sign>0?C{70,181,178}:C{516,21,3};
        };
        foil(26,.75f,24,68);
        foil(-39,.72f,13,25);
        // Cabin
        float radius=6.48f*(1-.82f*smooth((-x-24)/49));
        if(x>44)radius*=sqrtf(sat(1-sq((x-44)/27.f)));
        if(b<radius&&x>-73){
            float phase=y/radius;
            float spec=expf(-sq((phase+.38f)*2.99f));
            out=C{43,16,15}+C{204,133,87}*sat(.67f-.78f*phase)+ice*(.98f*spec);
            if(b>radius*.81f&&x<51&&x>-46&&fmodf(x+56,2.8f)<1.46f)out=light*1.81f;
            if(x>54+.54f*b&&x<57+.56f*b&&b>1&&b<.94f*radius)out=darkglass*.73f;
            if(x<-37&&x>-44)out=brass*.77f;
            if(x<-26&&x>-33)out=out*.55f;
            if(fabsf(phase)>.94f)out=light*1.25f;
        }
        float fin=sat((-x-34)/38);
        if(x<-34&&x>-78&&fabsf(y+fin*6.7f)<min(2.8f,(x+78)*.8f))out=(y<-fin*6.7f?C{180,14,4}:light*.41f);
        return out;
    });
    halo(pos(-33,0),6,C{184,17,2},1004);
    halo(pos(-33,0),1.7f,C{835,91,27},1005);
    for(int s:{-1,1}){
        halo(pos(-12,s*21),2.87f,C{91,118,155},1004);
        halo(pos(-31,s*67.4f),3.5f,s==1?C{11,179,167}:C{399,21,6},1004);
        halo(pos(14,s*15),1.78f,light*2,1005);
        halo(pos(14,s*15),9.f,light*.17f,1006);
    }
}
}

namespace city2 {
// Indirect light is controlled by distance to the central district and by a
// broken diagonal line of illuminated high-density neighbourhoods.
void lightpass(){
    #pragma omp parallel for schedule(dynamic,16)
    for(int j=0;j<SH;j++)for(int i=0;i<SW;i++){
        float x=(i+.5f)/scale,y=(bandY+j+.5f)/scale;
        Pixel &p=pix[j*SW+i];C c=p.col();
        float h=p.h/32.f,occ=0,lift=0;
        for(float d=1.94f;d<=98;d*=1.94f){
            int sx=int(d*scale),sy=int(.58f*d*scale);
            if(i<sx||j<sy)break;
            float top=pix[(j-sy)*SW+i-sx].h/32.f;
            occ+=sat((top-h-.81f*d)/d);
            lift+=sat((h-top-.55f*d)/d);
        }
        float emission=sat(c.g/116);
        float lit=.089f+.65f/(1+.88f*occ)+.067f*lift+.29f*emission;
        if(p.h<10)lit*=.61f+.59f*emission;
        float a=(x-2100)/2000.f,b=(y-2600)/2000.f;
        float local=noise(x-600,y,266)*.35f+noise(x+800,y,761)*.42f+noise(x+41,y,76)*.17f+noise(x,y,29)*.06f;
        float diagonal=expf(-3.78f*sq(b+.73f*a+.095f));
        float core=expf(-7.3f*(a*a+b*b));
        float d=sqrtf(sq(x-2012)+sq(y-2621));
        float softCore=expf(-sq(d/370));
        float centerGate=smooth((d-130.f)/64.f);
        float gain=.64f+1.32f*diagonal+.98f*core+1.63f*(local-.45f);
        float hot=smooth((local+.226f*diagonal+.031f*core+.092f*softCore-.763f)*5.83f);
        float spokes=.64f+.34f*cosf(atan2f(y-2621,x-2012)*3.0f+d*.003f);
        gain*=.78f+.5f*local+.18f*softCore;
        gain*=1-.29f*softCore+.27f*softCore*spokes;
        gain*=1.f-.38f*oval(x,y,3030,2120,227,483);
        gain*=1.f-.22f*oval(x,y,2060,2560,299,268);
        gain=mix(2.84f,gain,centerGate);
        float spill=1+hot*(.87f+.94f*sat(c.g/89));
        spill=mix(1.07f,spill,centerGate);
        C out=c*(gain*lit*spill);
        float grey=sat((c.g-47)/154);
        float veil=1-.59f*oval(x,y,1975,2420,67,124)*(1-smooth((h-205)/81.f));
        float source=.977f+.73f*hot+.285f*core;
        float halo=expf(-sq(d/145.f));
        float bias=(1.-centerGate)*1.63f+1.04f*halo;
        float spike=smooth((h-205)/148.f)*oval(x,y,1987,2428,36,145)*1.85f;
        float block=1.f+.78f*spike+bias;
        if(d>150&&h<215)block=1;
        float edgecrush=1.f-.24f*smooth((h-45)/94.f)*(1-hot);
        float quiet=oval(x,y,950,3565,119,129);
        edgecrush*=1-.76f*quiet;
        out=out*(veil*block*edgecrush);
        out.r=out.r*(1.12f+.38f*hot);
        out.g=out.g*source;
        out.b=out.b*(.58f+.27f*hot+.25f*grey);
        out.g=out.g*(.43f+.4f*hot+.173f*grey)+out.r*hot*.031f;
        out.b=out.b*(.45f+.29f*hot+.22f*grey)+out.r*.013f;
        if(d<240){
            float v=(1.f-smooth((d-105)/135.f))*.74f;
            out.g=mix(out.g,c.g*gain*lit*block*veil*.88f,v);
            out.b=mix(out.b,c.b*gain*lit*block*veil*.89f,v);
        }
        // Local lighting for the buried concourses and the lantern of the tower.
        float station=oval(x,y,1313,1972,136,98)+oval(x,y,3034,2481,101,139)+oval(x,y,2186,3660,133,103);
        float fac=smooth((h-72)/17.f)*station;
        float lamp=.25f+1.01f*sat(c.g/128);
        float weight=station*(1-smooth((h-64)/34.f));
        out=out*(1-.41f*weight);
        if(fac>.01f){
             out.r=mix(out.r,c.r*2.72f*lamp,fac);
             out.g=mix(out.g,c.g*2.15f*lamp,fac);
             out.b=mix(out.b,c.b*2.94f*lamp,fac);
        }
        if(h>=242&&d<264)out=out*1.21f;
        if(h<94)out=out*(.855f+.18f*sat(c.g/127));
        if(y>3940&&y<4390&&x<892)out=out*(1-.64f*oval(x,y,651,4177,149,103));
        if(x>3100&&x<3440&&y>3250&&y<3660)out=out*(1-.54f*oval(x,y,3263,3426,78,90));
        if(p.h==0){
            float t=sample(x,y);
            if(t<-.85f) {
                float az=noise(x,y,41);
                out+=C{18,5,4}*(sat((.98f+t)*23.f)*sat((-.904f-t)*45.f)*az*sat(c.r*.15f));
            }
        }
        if(d<446){
            V lamp=project(heartPt,743);
            float l=x-lamp.x,m=y-lamp.y;
            float blink=4.27f*expf(-.32f*(l*l+m*m)) + 1.32f*expf(-.021f*(l*l+m*m));
            float streak=expf(-.93f*m*m)*expf(-fabsf(l)*.066f)+.58f*expf(-1.31f*l*l)*expf(-fabsf(m)*.055f);
            out+=light*(blink+streak*.86f)+brass*(.31f*expf(-.002f*(l*l+m*m)));
        }
        p.r=max(0.f,min(65000.f,out.r*8));p.g=max(0.f,min(65000.f,out.g*8));p.b=max(0.f,min(65000.f,out.b*8));
    }
}
}
int main(int argc,char** argv){
    if(argc<4)return 1;
    W=atoi(argv[1]);H=W*3/2;int aa=argc>4?atoi(argv[4]):1;scale=W*aa/4000.f;SW=W*aa;SH=H*aa;
    FILE* f=fopen(argv[2],"rb");if(!f)return 2;
    if(fread(ridge,4,700*1050,f)!=700*1050)return 3;
    fclose(f);
    if(W<500 || W>18000 || aa<1 || aa>2)return 6;
    FILE* out=fopen(argv[3],"wb");if(!out)return 4;
    omp_set_num_threads(12);
    const int rows=min(H, int(344000000LL/(SW*aa)));
    vector<uint16_t> row(3*W);
    for(int start=0;start<H;start+=rows){
        // Render an overlapping bank of rows. All depths sampled by the shadow
        // shader are within 95 design units above the first requested line.
        state=783982;buildings=towers=beacons=cars=0;
        city2::clusters=city2::count=city2::towers2=city2::pads=0;
        int endRow=min(start+rows,H);
        bandY=max(0,start*aa-int(95*scale)-3);
        SH=endRow*aa-bandY;
        printf("Rows %d to %d of %d\n",start,endRow,H);
        pix.resize(size_t(SW)*SH);
        printstage("terrain");fillbase();printstage("roads");traffic();
        crossing();printstage("urban");city2::blocks();metro();capital(); printstage("light");
        city2::lightpass();printstage("dissolution");embers();skywatch();arena();city2::eye_bridge();city2::nightflight();
        printf("%d lots, %d volumes, %d skyscrapers, %d helipads.\n",city2::clusters,city2::count,city2::towers2,city2::pads);
        printf("%d aerials. %d car lights.\n", beacons,cars);
        for(int y=start;y<endRow;y++){
            for(int x=0;x<W;x++){
                C val={0,0,0};
                for(int dy=0;dy<aa;dy++)for(int dx=0;dx<aa;dx++){
                    Pixel p=pix[(y*aa+dy-bandY)*SW+x*aa+dx];
                    val+=p.col();
                }
                val=val*(8.f/(aa*aa));
                row[x*3]=val.r;row[x*3+1]=val.g;row[x*3+2]=val.b;
            }
            if(fwrite(row.data(),2,3*W,out)!=size_t(3*W))return 5;
        }
    }
    fclose(out);return 0;
}
