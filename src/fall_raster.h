// Banded rasterizer based on city.cpp. Design coordinates remain 4000 x 6000.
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
int W,H,SW,SH,bandY,bandX=0; float scale;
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
#if __has_include("undercity.h")
#include "undercity.h"
#define LAYERED_RAVINE
#endif
void fillbase(int samples=1){
    #pragma omp parallel for schedule(dynamic,16)
    for(int j=0;j<SH;j+=samples) for(int i=0;i<SW;i+=samples){
        float x=(bandX+i+.5f*samples)/scale, y=(bandY+j+.5f*samples)/scale;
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
            // Pavement blocks, small service lanes and crossing stripes in the alleys.
            if(gx1%15==1||gy1%12==3){
                float fx=gx-floor(gx/30.f)*30.f, fy=gy-floor(gy/24.f)*24.f;
                if((fabsf(fx-3)<.18f&&fy<8)||(fabsf(fy-7)<.14f&&fx>21))deck+=tangerine*(.57f*tile);
                if(fabsf(fy-7)<.91f&&fabsf(fx-4.3f)<1.4f&&int(fx*4)%2==0)deck+=light*(.25f*tile);
            }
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
#ifdef LAYERED_RAVINE
        if(t<-.37f && m.alpha>.015f)c=undercity(x,y,t,sample(x+2,y)-t,sample(x,y+2)-t,m.alpha,c);
#endif
        pix[j*SW+i].set(c,0);
        if(samples==2)pix[(j+1)*SW+i+1]=pix[(j+1)*SW+i]=pix[j*SW+i+1]=pix[j*SW+i];
    }
}
inline float cross(V a,V b){return a.x*b.y-a.y*b.x;}
// Rasterize a projected quad with local procedural shader and a continuous height test.
template<class Sh>
void quad(V p,V a,V b,float z,float rise,Sh shade){
    p=p*scale;p.x-=bandX;p.y-=bandY;a=a*scale;b=b*scale;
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
                line(p-dir*2.7f,p+dir*2.45f,2.21f,.25f,C{41,9,9});
                line(p-dir*2.f,p+dir*1.67f,1.79f,.28f,(rnd(k*157u)>.49f?C{103,35,28}:C{66,31,29})*m.alpha);
                line(p-dir*1.1f,p+dir*.88f,1.63f,.31f,C{9,7,12});
                for(float side:{-1.f,1.f}){
                    V bumper=p+n*(side*.79f);
                    line(bumper+dir*1.55f,bumper+dir*2.62f,.69f,.39f,hue*(3.56f*br));
                    line(bumper-dir*1.93f,bumper-dir*2.58f,.58f,.39f,lava*(1.87f*br));
                }
                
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
