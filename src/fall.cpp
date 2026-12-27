// The Unreachable. Vector geometry, local fields and ray deflection in
// design coordinates. Overlapping bands share the same procedural seeds.
#include "fall_raster.h"
#include "metro.h"
#if __has_include("horizon.h")
#include "horizon.h"
#else
#include "ribbons.h"
#endif
#if __has_include("crown.h")
#include "crown.h"
#define CRYSTALS
#endif
#include "event.h"

// Night districts are generated in local street coordinates. A block has a podium,
// one or two towers, cladding and a roof, all projected from the same origin.
namespace city2 {
const V stations[]={{1330,2020},{2190,3680},{3025,2520}};
const C shadow{7,3,6}, clay{134,17,16}, brass{227,79,32}, steel{51,38,44}, darkglass{15,13,23};
const V heartPt{2012,2621};
int newlots=0,towers2=0, pads=0, count=0, clusters=0;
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
            for(int k=0;k<3;k++){
                float w=r*(1-.25f*k);
                float q=k*2.0944f;
                rim(center,d*w,d.rotate()*w,h+.55f+.1f*k,.41f,(k==0?brass:light)*power*.77f,23,q,q+5.55f);
                for(int j=0;j<3;j++){
                    float u=j*2.0944f+.51f*k;
                    stroke(.39f*r*cosf(u),.39f*r*sinf(u),r*cosf(u+.37f),r*sinf(u+.37f),h+.80f,.43f,brass);
                }
            }
            stroke(-.47f,0,.47f,0,h+1,1.f,light*1.39f);pads++;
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
#ifdef CRYSTALS
        if(crystal::grow(p,d,w,l,z,power,kind,id)){
            int steps=1+(z>21&&kind!=0)+(kind==2&&z>36);
            state+=2*steps;count+=steps;newlots++;towers2+=tall;
            return;
        }
#endif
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


namespace city2 {
// Indirect light is controlled by distance to the central district and by a
// broken diagonal line of illuminated high-density neighbourhoods.
void lightpass(){
    #pragma omp parallel for schedule(dynamic,16)
    for(int j=0;j<SH;j++)for(int i=0;i<SW;i++){
        float x=(bandX+i+.5f)/scale,y=(bandY+j+.5f)/scale;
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
        float gain=.64f+1.22f*diagonal+.98f*core+1.63f*(local-.45f);
        float hot=smooth((local+.226f*diagonal+.031f*core+.092f*softCore-.763f)*5.83f);
        float spokes=.64f+.34f*cosf(atan2f(y-2621,x-2012)*3.0f+d*.003f);
        gain*=.78f+.5f*local+.18f*softCore;
        gain*=1-.29f*softCore+.27f*softCore*spokes;
        gain*=1.f-.45f*oval(x,y,3030,2120,227,483);
        gain*=1.f-.22f*oval(x,y,2060,2560,299,268);
        gain=mix(2.84f,gain,centerGate);
        float spill=1+hot*(.87f+.94f*sat(c.g/89));
        spill=mix(1.07f,spill,centerGate);
        C out=c*(gain*lit*spill);
        float grey=sat((c.g-47)/154);
        float veil=1.f;
        float source=.977f+.73f*hot+.285f*core;
        float block=1.f;
        float edgecrush=1.f-.24f*smooth((h-45)/94.f)*(1-hot);
        out=out*(veil*block*edgecrush);
        // Retain dark lanes between bright folds. Let thin emitters, rather
        // than the flat roofs, carry the apparent brightness of the print.
        float metal=sat((c.g-25)*.0185f);
        out=out*(.79f+.22f*metal+.1f*sat((h-38)/95));
        if(x>2460&&x<3590&&y<1780&&y>880)
            out=out*(1-.25f*oval(x,y,3003,1314,193,116));
        out.r=out.r*(1.07f+.35f*hot);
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
        if(h>=242&&d<264)out=out*1.48f;
        if(d>260 && h>8){
            float silver=sat((c.g-46)*.011f)*sat((c.b-16)/49.f);
            float intensity=sat(1.07f-gain*.30f);
            out+=c*((.11f+.46f*intensity)*silver);
        }
        if(h<94)out=out*(.855f+.18f*sat(c.g/127));
        if(p.h==0){
            float t=sample(x,y);
            if(t<-.85f) {
                float az=noise(x,y,41);
                out+=C{18,5,4}*(sat((.98f+t)*23.f)*sat((-.904f-t)*45.f)*az*sat(c.r*.15f));
            }
        }
        // Shape the lozenge of light with a single raking plane.
        float longAxis=(x-2012)*.841f-(y-2621)*.541f;
        float sideAxis=(x-2012)*.541f+(y-2621)*.841f;
        float sweep=expf(-sq((sideAxis+.000044f*longAxis*longAxis+82)/365));
        float broken=expf(-sq((sideAxis+.000043f*longAxis*longAxis+82)/81));
        float crest=expf(-sq(longAxis/1620));
        float radial=expf(-sq(d/510.f));
        float high=.70f+.51f*sweep*crest+.70f*radial+.32f*broken*crest;
        high+=.22f*station;
        high*=1-.23f*oval(x,y,544,4061,592,521);
        high*=1-.29f*oval(x,y,3064,2107,483,439);
        out=out*high;
        if(h>32 && c.g>63 && c.b>c.r*.84f && noise(x+70,y,143)>.71f)
            out+=C{27,91,148}*(.48f*sat(c.b/152));
        p.r=max(0.f,min(65000.f,out.r*8));p.g=max(0.f,min(65000.f,out.g*8));p.b=max(0.f,min(65000.f,out.b*8));
    }
}
}
// Lit coverage resolve. Shadows use the front-most covered sample so thin
// rails and cables cannot disappear into the terrain during depth reduction.
void resolve(){
    int n=SW/2;
    for(int y=0;y<SH/2;y++){
        Pixel* a=pix.data()+size_t(y)*2*SW;
        Pixel* b=a+SW;
        Pixel* c=pix.data()+size_t(y)*n;
        for(int x=0;x<n;x++){
            int j=x*2;
            Pixel v{uint16_t((a[j].r+a[j+1].r+b[j].r+b[j+1].r+2)/4),
                    uint16_t((a[j].g+a[j+1].g+b[j].g+b[j+1].g+2)/4),
                    uint16_t((a[j].b+a[j+1].b+b[j].b+b[j+1].b+2)/4),
                    max(max(a[j].h,a[j+1].h),max(b[j].h,b[j+1].h))};
            c[x]=v;
        }
    }
    SW/=2;SH/=2;bandY/=2;bandX/=2;scale/=2;
}
int main(int argc,char** argv){
    if(argc<4)return 1;
    W=atoi(argv[1]);H=W*3/2;int aa=argc>4?atoi(argv[4]):1;
    FILE* f=fopen(argv[2],"rb");if(!f)return 2;
    if(fread(ridge,4,700*1050,f)!=700*1050)return 3;
    fclose(f);
    if(W<500 || W>32000 || aa<1 || aa>2)return 6;
    FILE* out=fopen(argv[3],"wb");if(!out)return 4;
    omp_set_num_threads(16);
    // Keep the optical neighbourhood of the well within a single band.
    int cuts[]={0,560,1120,1680,2230,3010,3520,4030,4540,5050,5560,6000};
    int steps=W>12000?11:1;
    vector<uint16_t> row(3*W);
    for(int k=0;k<steps;k++){
        int start=steps==1?0:cuts[k]*W/4000;
        int endRow=steps==1?H:cuts[k+1]*W/4000;
        scale=W*aa/4000.f;SW=W*aa;
        state=783982;buildings=towers=beacons=cars=0;
        city2::newlots=city2::clusters=city2::count=city2::towers2=city2::pads=0;
        bandY=max(0,start-int(95*W/4000.f)-3)*aa;
        SH=endRow*aa-bandY;
        printf("Rows %d to %d of %d\n",start,endRow,H);
        if(size_t(SW)*SH>pix.capacity())vector<Pixel>().swap(pix);
        pix.resize(size_t(SW)*SH);
        printstage("terrain");fillbase(aa);printstage("roads");traffic();
        crossing();printstage("urban");city2::blocks();other_side::streets();metro();event::city();event::cameo();
        if(aa==2)resolve();
        printstage("light");city2::lightpass();printstage("dissolution");embers();event::lens();
        printf("%d grown districts. %d lots, %d volumes, %d skyscrapers.\n",city2::newlots,city2::clusters,city2::count,city2::towers2);
        for(int y=start;y<endRow;y++){
            Pixel* scan=pix.data()+size_t(y-bandY)*SW;
            for(int x=0;x<W;x++){
                Pixel p=scan[x];
                row[x*3]=p.r;row[x*3+1]=p.g;row[x*3+2]=p.b;
            }
            if(fwrite(row.data(),2,3*W,out)!=size_t(3*W))return 5;
        }
        fflush(out);
    }
    fclose(out);return 0;
}
