// Procedural urban fingerprint. Screen-space units are at 4000 x 6000 before SSAA.
// G++ -O3 -std=c++17 -fopenmp. No external dependencies.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <cstring>
#include <omp.h>
using namespace std;
constexpr float PI=3.14159265f;
inline float sat(float x){return max(0.f,min(1.f,x));}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
inline float mix(float a,float b,float w){return a+(b-a)*w;}
inline unsigned hash32(unsigned u){u^=u>>16;u*=0x7feb352d;u^=u>>15;u*=0x846ca68b;return u^(u>>16);}
inline float rnd(unsigned u){return hash32(u)*2.32830643654e-10f;}
unsigned state=783982;inline float R(){return rnd(state++);}
inline float rand2(int i,int j){return rnd(unsigned(i)*1325349593u+unsigned(j)*133383833u);}
inline float noise(float x,float y,float s){
    x=x/s+322;y=y/s+546;
    int a=int(x),b=int(y);x=smooth(x-a);y=smooth(y-b);
    return mix(mix(rand2(a,b),rand2(a+1,b),x),mix(rand2(a,b+1),rand2(a+1,b+1),x),y);
}
struct V{
    float x,y;
    V operator+(V b)const{return {x+b.x,y+b.y};}
    V operator-(V b)const{return {x-b.x,y-b.y};}
    V operator*(float v)const{return {x*v,y*v};}
    V rotate()const{return {-y,x};}
    float dot(V b)const{return x*b.x+y*b.y;}
    float len()const{return sqrtf(x*x+y*y);}
};
struct C{
    float r,g,b;
    C operator+(C c)const{return {r+c.r,g+c.g,b+c.b};}
    C operator*(float x)const{return {r*x,g*x,b*x};}
    C& operator+=(C c){r+=c.r;g+=c.g;b+=c.b;return *this;}
};
const C oxide{177,10,10}, lava{252,26,9}, tangerine{255,109,40},light{255,199,124},ice{175,217,235},pink{251,158,142};
struct Pixel{
    uint16_t r,g,b,h;
    void set(C c,float z){
        r=(uint16_t)min(65000.f,c.r*8);g=(uint16_t)min(65000.f,c.g*8);b=(uint16_t)min(65000.f,c.b*8);h=(uint16_t)z;
    }
    C col()const{return {r/8.f,g/8.f,b/8.f};}
};
int W,H,SW,SH; float scale;
vector<Pixel> pix;
float ridge[1050][700];
float sample(float x,float y){
    float u=max(0.f,min(698.f,x*.175f)),v=max(0.f,min(1048.f,y*.175f));
    int i=u,j=v;
    return mix(mix(ridge[j][i],ridge[j][i+1],u-i),mix(ridge[j+1][i],ridge[j+1][i+1],u-i),v-j);
}
struct Map{
    float r,alpha,signal,facade,surface,soft,base;
    Map(float x,float y){
        float a=(x-2000)/2000,b=(y-2700)/2000;
        float tx=.956*a+.296*b,ty=.956*b-.296*a;
        r=sqrtf(tx*tx*1.19f+ty*ty*.64f);
        float n=noise(x,y,395),m=noise(x,y,128),k=noise(x,y,39),f=noise(x,y,13);
        float rw=r+.155f*(n-.5f)+.083f*(m-.5f)+.045f*(k-.5f)+.035f*(f-.5f);
        alpha=smooth((1.062f-rw)*6.7f);
        soft=smooth((1.225f-r)*2.35f);
        signal=sample(x,y);
        facade=smooth((signal+.18f)*2.7f);
        surface=(.48f+.40f*n+.42f*m+.33f*k+.31f*f)*(.78f+.26f*(1-r*.6f)-.18f*a-.14f*b);
        base=.4f*n+.24f*m+.20f*k+.16f*f;
    }
};
inline V project(V p,float z){return p+(p-V{2440,5070})*(z/7700.f);}
int buildings=0,cars=0,towers=0,beacons=0;
void fillbase(){
    #pragma omp parallel for schedule(dynamic,16)
    for(int j=0;j<SH;j++) for(int i=0;i<SW;i++){
        float x=(i+.5f)/scale, y=(j+.5f)/scale;
        Map m(x,y);
        float t=m.signal;
        float trace=noise(x,y,63)+.22f*noise(x,y,11);
        float road=smooth((1.09f-t)*2)*smooth((t+.98f)*4);
        float zone=noise(x+100,y+40,380);
        float pulse=smooth((zone-.38f)*2.38f);
        float width=1.f+sat(.91f-scale);
        
        C c=C{10,1.7f,3.1f}*(.65f*m.soft*m.base+m.alpha*(.34f+.47f*m.base));
        float gx=x*.964f+y*.265f,gy=-x*.265f+y*.964f;
        int gx1=int(gx*.5f+390),gy1=int(gy*.5f+568);
        float tile=.22f+.41f*rand2(gx1/4,gy1/7)+.24f*rand2(gx1/2,gy1/2);
        if((gx1%15==0||gy1%12==0)&&t>.02f)tile+=.54f*m.surface;
        C deck=oxide*((.012f+.22f*m.facade*tile)*m.surface)+lava*(.032f*road);
        if(t>.15f){
            if((gx1%16==0||gy1%14==1)&&tile>.6f)deck+=tangerine*(tile*.78f);
            if(rand2(gx1-145,gy1+334)>.979f)deck+=light*(tile*.96f);
        }
        if(t<.16f&&t>-.93f){
            float dx=sample(x+2,y)-t,dy=sample(x,y+2)-t;
            float coord=fabsf(dx)>fabsf(dy)?y:x;
            float dash=(int(coord)%8<3)?1.f:.11f;
            float line=sat(1-fabsf(t+.77f)*29.f)+sat(1-fabsf(t+.40f)*21.f)+sat(1-fabsf(t-.079f)*24.f);
            float lane=sat(1-fabsf(t+.16f)*30.f)+sat(1-fabsf(t+.60f)*35.f);
            deck+=C{192,84,47}*(.49f*line+.57f*lane*dash);
            float edge=sat(1-fabsf(t+.086f)*17.f/width);
            float edge2=sat(1-fabsf(t+.676f)*23.f/width);
            float guard=sat(1-fabsf(t+.80f)*32.f/width);
            float dash2=(int(coord+80)%13<2)?1.f:.11f;
            deck+=(light*(1.94f*edge)+tangerine*(2.38f*edge2)+lava*(3.1f*guard*dash2))*((.09f+.23f*pulse+.78f*pulse*pulse)*trace);
            
            deck+=C{207,21,7}*(.43f*sat(1-fabsf(t+.46f)*32.f));
        }
        c+=deck*(m.alpha*(.29f+1.04f*trace));
        pix[j*SW+i].set(c,0);
    }
}
inline float cross(V a,V b){return a.x*b.y-a.y*b.x;}
// Rasterize a projected quad with local procedural shader and a continuous height test.
template<class Sh>
void quad(V p,V a,V b,float z,float rise,Sh shade){
    p=p*scale;a=a*scale;b=b*scale;
    float det=cross(a,b);if(fabsf(det)<.01f)return;
    int x0=max(0,int(p.x+min(0.f,a.x)+min(0.f,b.x))),y0=max(0,int(p.y+min(0.f,a.y)+min(0.f,b.y)));
    int x1=min(SW,int(1+p.x+max(0.f,a.x)+max(0.f,b.x))),y1=min(SH,int(1+p.y+max(0.f,a.y)+max(0.f,b.y)));
    float i=1/det;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
        V d=V{x+.5f,y+.5f}-p;
        float u=cross(d,b)*i,v=cross(a,d)*i;
        if(u>=0&&v>=0&&u<=1&&v<=1){
            Pixel& px=pix[y*SW+x];float h=32*(z+rise*v);
            if(px.h<=h)px.set(shade(u,v,px.col()),h);
        }
    }
}
void line(V start,V end,float width,float z,C col){
    V a=end-start;
    if(a.len()<.01f)return;
    V b=a.rotate()*(width/a.len());
    quad(start-b*.5,a,b,z,0,[&](float,float,C){return col;});
}
void building(V p,V axis,float w,float l,float z,float power,bool tower){
    V a=axis*w,b=axis.rotate()*l;
    V from=p-(a+b)*.5f;
    unsigned seed=state++*0x3be12ef;
    C helio=R()<.85f?tangerine:light;
    C led=R()<.93f?light:ice;
    auto proj=[&](V pos){return project(pos,z);};
    auto wall=[&](V origin,V direction,V normal){
        float dist=direction.len(), len=normal.len();
        V top=proj(origin), width=direction*(1+z/7700),height=top-origin;
        float sun=sat(normal.dot(V{-.82f,-.57f})/len);
        C base=(oxide*(.07f+.15f*R())+lava*(sun*(.52f+.32f*R())))*power;
        float winpower=(.42f+R()*2.3f)*power;
        int nc=max(2,int(dist/(1.3f+.73f*R()))),nr=max(1,int(z/3.45f));
        bool litline=R()<.125f;
        float occupancy=.06f+.59f*R();
        quad(origin,width,height,0,z,[&](float u,float v,C){
            float xx=u*nc,yy=v*nr,gx=xx-int(xx),gy=yy-int(yy);
            float code=rnd(seed+unsigned(xx)*43+unsigned(yy)*1437);
            C out=base*(.22f+.78f*v);
            if(gy<.12f)out+=oxide*(.08f*power);
            if(gx<.65f&&gy<.69f&&gy>.065f&&code<occupancy)
                out+=(code<.065f?led:helio)*((.3f+.7f*rnd(seed+unsigned(yy)))*(1-code)*winpower);
            if(u<.038f||u>.969f)out+=oxide*(.5f*power);
            if(litline&&v>.84f&&v<.93f)out+=helio*power;
            return out;
        });
    };
    wall(from,a,b*(-1));wall(from+a,b,a);wall(from+b,a,b);wall(from,b,a*(-1));
    C roof=oxide*(.18f+.75f*R())+C{31,7,6}*(.15f+R());
    float edge=.36f+.95f*R(),dark=R();
    if(R()<.18f)roof=roof*.29f;
    if(tower)roof=roof*.41f;
    V P=proj(from),A=a*(1+z/7700),B=b*(1+z/7700);
    auto plane=[&](float u,float v,float du,float dv,float extra,C color){
        quad(P+A*u+B*v,A*du,B*dv,z+extra,0,[&](float,float,C){return color*power;});
    };
    quad(P,A,B,z,0,[&](float u,float v,C){
        float minside=min(u*w,v*l);
        C out=roof;
        if(minside<.66f)out+=tangerine*(edge*.83f);
        else if(minside<1.42f)out=roof*.27f;
        if((1-u)*w<.73f||(1-v)*l<.73f)out+=lava*(.19f+.25f*dark);
        return out*power;
    });
    if(w>7&&l>6){
        int count=1+int(R()*5);
        for(int t=0;t<count;t++){
            float u=.13f+R()*.5f,v=.16f+R()*.40f,s=.098f+.22f*R(),k=.08f+.26f*R();
            plane(u+.06f,v+.05f,s,k,.21,C{6,1,2});
            plane(u,v,s,k,.34,roof*(.42f+1.23f*R()));
            plane(u,v,s,.79f/l,.4,tangerine*(.24f+.70f*R()));
        }
    }
    if(tower||R()<.052f){
        ++beacons;
        if(tower){
            plane(.14f,.14f,.72f,.72f,.58f,C{49,8,6});
            plane(.14f,.14f,.72f,.052f,.60f,helio*.88f);
            plane(.14f,.14f,.052f,.72f,.60f,helio*1.36f);
        }
        plane(.42f,.40f,.13f,.12f,1,helio*1.86f);
        V start=proj(p),end=project(p,z*(1+.36f*R()));
        line(start,end,.65f,1.42f*z,light*(.84f*power));
        line(end,end+V{.37f,1.1f},1.19f,1.49f*z,led*(3.86f*power));
    }
    ++buildings;
}
void laycity(){

    for(int by=-32;by<=32;by++)for(int bx=-25;bx<=25;bx++){
        float t=.273;
        V grid={cosf(t),sinf(t)};
        int cols=4+int(6*R()),rows=3+int(4*R());
        float pitch=141.f/cols,height=101.f/rows;
        bool voidplot=R()<.046f;
        float tint=.72f+R()*.61f;
        for(int i=0;i<cols;i++)for(int j=0;j<rows;j++){
            V center=V{2000,2840}+grid*(bx*147.f+(i+.5f)*pitch)+grid.rotate()*(by*107.f+(j+.5f)*height);
            float a1=sinf(center.x*.002f+center.y*.0034f),a2=cosf(center.x*.0032f-center.y*.0034f);
            center=center+V{a1*38+a2*52,a2*45-a1*18};
            if(center.x<-40||center.y<-40||center.x>4040||center.y>6040)continue;
            Map m(center.x,center.y);
            float alpha=m.alpha;
            if(R()>.1f+.9f*max(m.alpha,.05f*m.soft))continue;
            bool high=m.signal>.035f;
            if(!high)continue;
            if((center-V{2012,2621}).len()<53.f)continue;
            if(high&&alpha>0&&voidplot&&R()<.6f)continue;
            float power=max(.015f,alpha)*m.surface*tint;
            if(!high)power*=.087f;
            float angle=t+.16f*cosf(center.x*.003f+center.y*.0034f)-.17f*a1;
            V dir={cosf(angle),sinf(angle)};
            float w=pitch*(.52f+R()*.45f),l=height*(.52f+R()*.43f);
            float z=(3+36*powf(R(),2.f))*(.43f+.83f*noise(center.x,center.y,244));
            bool tower=high&&m.signal>.49f&&R()<.072f;
            z*=1.63f;
            if(tower){z+=48+114*R();++towers;w*=.83f;l*=.89f;}
            if(!high){z*=.26f;w*=.72f;l*=.69f;}
            if(m.signal<.28f&&high){w*=.79f;l*=.72f;}
            building(center,dir,w,l,z,power,tower);
        }
    }
}

void traffic(){
    const float lanes[4]={-.045f,-.261f,-.533f,-.688f};
    for(int k=0;k<650000;k++){
        V p={R()*4000,R()*6000};float x=p.x,y=p.y;
        float t=sample(x,y);int which=int(R()*4);float lane=lanes[which];
        if(fabsf(t-lane)>.22f)continue;
        Map m(x,y);float flow=noise(x+411,y-233,174);
        if(R()>m.alpha*(flow*.98f+.15f))continue;
        float orient=which>1?-1.f:1.f;
        C hue=orient>0?(R()<.89f?light:ice):R()<.65f?lava:tangerine;
        float speed=.6f+2.4f*R();
        float br=(.44f+1.46f*flow)*speed*m.alpha;
        int length=2+int(15*R()*R()+7*R()*flow);

        for(int j=0;j<=length;j++){
            t=sample(p.x,p.y);
            V n={(sample(p.x+2,p.y)-sample(p.x-2,p.y))*.25f,(sample(p.x,p.y+2)-sample(p.x,p.y-2))*.25f};
            float g=n.len();if(g<.02f)break;
            n=n*(1/g);
            V dir=n.rotate()*orient;
            p=p+n*(max(-3.f,min(3.f,(lane-t)/g)));
            if(!j){
                line(p-dir*1.5f,p+dir*1.8f,1.79f,.15f,C{23,8,8});
                line(p+dir*.56f,p+dir*1.83f,1.32f,.21f,hue*(2.55f*br));
                ++cars;
            }
            V next=p-dir*2.26f;
            float f=(1-j/(length+1.f));
            line(p+dir*.23f,next,(.78f+.53f*f),.18f,hue*(f*f*br*1.27f));
            p=next;
        }
    }
}
void crossing(){
    for(int k=0;k<940;k++){
        float x=R()*4000,y=R()*6000;Map m(x,y);
        if(m.alpha<.15f||m.signal<-.49f||m.signal>.16f)continue;
        V n={sample(x+1,y)-sample(x-1,y),sample(x,y+1)-sample(x,y-1)};
        if(n.len()<.06f) continue;
        n=n*(1/n.len());V a=V{x,y}+n*9;
        V dir=n*(-1)+n.rotate()*(.94f*(R()-.5f));
        V b=a+dir*24;
        while(sample(b.x,b.y)<.35f&&(b-a).len()<92.f)b=b+dir*2;
        if((b-a).len()>91.f)continue;
        float w=4.f+R()*3.5f;
        line(a,b,w+3,1.1f,C{5,2,3});
        line(a,b,w,1.2f,oxide*(.22f*m.alpha));
        line(a,b,.83f,1.3f,tangerine*(.37f*m.alpha));
        for(float d=0;d<(b-a).len();d+=4.4) {
            V c=a+dir*d;
            line(c,c+dir*1.68f,1.26f,1.35f,(R()<.7f?lava:light)*(R()*1.55f*m.alpha));
        }
    }
}
// Directional occlusion and district light budgets. The relief is measured after projection.
void relight(){
    #pragma omp parallel for
    for(int j=0;j<SH;j++) for(int i=0;i<SW;i++){
        float x=(i+.5f)/scale,y=(j+.5f)/scale;
        Pixel &p=pix[j*SW+i];C c=p.col();
        float h=p.h/32.f,occ=0,lift=0;
        for(float d=3;d<=119;d*=1.85f){
            int sx=int(d*scale),sy=int(.58f*d*scale);
            if(i<sx||j<sy)break;
            float top=pix[(j-sy)*SW+i-sx].h/32.f;
            occ+=sat((top-h-.94f*d)/d);
            lift+=sat((h-top-.53f*d)/d);
        }
        float lit=.175f+.4f/(1+occ)+.08f*lift+.33f*sat(c.g/170);
        if(p.h<10)lit*=.70f+.47f*sat(c.g/164.f);
        
        float a=(x-2100)/2000.f,b=(y-2600)/2000.f;
        float local=noise(x-600,y,266)*.39f+noise(x+800,y,761)*.47f+noise(x+41,y,76)*.14f;
        float diagonal=expf(-3.88f*(b+.69f*a+.092f)*(b+.69f*a+.092f));
        float core=expf(-7.5f*(a*a+b*b));
        float gain=.78f+1.2f*diagonal+.93f*core+1.33f*(local-.45f);
        float core2=expf(-70.5f*(a*a+b*b));
        float hot=smooth((local+.212f*diagonal+.075f*core+.37f*core2-.76f)*4.75f);
        gain*=.82f+.39f*local+.49f*core2;
        
        float spill=1+hot*(.88f+1.25f*sat(c.g/85));
        C out=c*(gain*lit*spill);
        out.g=out.g*(.665f+.51f*hot)+out.r*hot*.083f;
        out.b=out.b*(.79f+.38f*hot)+out.r*hot*.016f;
        p.r=min(65000.f,out.r*8);p.g=min(65000.f,out.g*8);p.b=min(65000.f,out.b*8);
    }
}
void heart(){
    // Stepped three-tiered relay spire. The vanishing point controls its apparent height.
    V site{2012,2621},axis{.961f,.277f};
    building(site,axis,43,51,103,1.14f,false);
    building(site,axis,32,35,198,1.20f,true);
    building(site,axis,21,22,271,1.56f,true);
    V tip=project(site,380),shoulder=project(site,271);
    line(shoulder,tip,1.56f,420,light*1.94f);
    line(tip,tip+V{1.59f,.64f},3.1f,422,light*6);
    for(float j=0;j<6.28f;j+=.0245f){
        V a={cosf(j),sinf(j)};
        V b={cosf(j+.025f),sinf(j+.025f)};
        line(site+a*47,site+b*47,1.21f,3,tangerine*1.5f);
        if(int(j*20)%2==0)line(site+a*42,site+b*42,1.4f,4,light*1.8f);
    }
}
void embers(){
    for(int k=0;k<360000;k++){
        float x=R()*4000,y=R()*6000;Map m(x,y);
        float t=powf(R(),5);
        float fog=.41f*m.alpha+.94f*m.soft*(1-m.alpha)+.038f;
        float hot=(m.base+.20f)*t*t*fog;
        if(R()<.4f)hot*=.3f;
        V d=V{.36f+2*R(),.26f+.95f*R()};
        C c=(R()<.24f?light:tangerine)*(hot*(1+1.7f*R()));
        quad({x,y},d,d.rotate()*(.10f+.64f*R()),200,0,[&](float,float,C old){return c+old;});
    }
}
void printstage(const char* name){printf("%.2f  %s\n",omp_get_wtime(),name);fflush(stdout);}
int main(int argc,char** argv){
    if(argc<4)return 1;
    W=atoi(argv[1]);H=W*3/2;int aa=argc>4?atoi(argv[4]):1;scale=W*aa/4000.f;SW=W*aa;SH=H*aa;
    FILE* f=fopen(argv[2],"rb");if(!f)return 2;
    if(fread(ridge,4,700*1050,f)!=700*1050)return 3;
    fclose(f);
    pix.resize(size_t(SW)*SH);omp_set_num_threads(6);
    printstage("terrain");fillbase();printstage("roads");traffic();
    crossing();printstage("urban");laycity();heart();relight();printstage("dissolution");embers();
    printf("%d buildings, including %d towers. %d aerials. %d traffic markers.\n", buildings,towers,beacons,cars);
    FILE* out=fopen(argv[3],"wb");if(!out)return 4;
    vector<uint16_t> row(3*W);
    for(int y=0;y<H;y++){
        for(int x=0;x<W;x++){
            C val={0,0,0};
            for(int dy=0;dy<aa;dy++)for(int dx=0;dx<aa;dx++){
                Pixel p=pix[(y*aa+dy)*SW+x*aa+dx];
                val+=p.col();
            }
            val=val*(8.f/(aa*aa));
            row[x*3]=val.r;row[x*3+1]=val.g;row[x*3+2]=val.b;
        }
        if(fwrite(row.data(),2,3*W,out)!=size_t(3*W))return 5;
    }
    fclose(out);return 0;
}

