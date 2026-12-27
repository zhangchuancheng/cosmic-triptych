#pragma once
// High plateau radio array. All distances are in plan units; the paraboloids,
// tilted feed struts and open steel bull gears share the city's depth buffer.
namespace plateau {
constexpr V origin{2972,1341},north{.935897f,.352274f};
constexpr C brick{86,13,9}, pitch{13,4,6}, copper{181,49,22}, zinc{131,76,52},
            flood{600,382,175}, cold{135,224,296}, rim{315,133,48};
constexpr float gain=1.42f;
struct P {
    float x,y,z;
    P operator+(P b)const{return {x+b.x,y+b.y,z+b.z};}
    P operator*(float v)const{return {x*v,y*v,z*v};}
    V img()const{return project(origin+north*x+north.rotate()*y,z);}
};
void panel(P a,P b,P c,P d,C colour){
    V v[4]={a.img()*scale,b.img()*scale,c.img()*scale,d.img()*scale};
    for(auto& vertex:v)vertex.y-=bandY;
    const float h[4]={a.z,b.z,c.z,d.z};
    for(int t=1;t<=2;t++){
        V x=v[t]-v[0],y=v[t+1]-v[0];float det=cross(x,y);
        if(fabsf(det)<.0001f)continue;
        int l=max(0,int(min({v[0].x,v[t].x,v[t+1].x})));
        int r=min(SW-1,int(max({v[0].x,v[t].x,v[t+1].x})));
        int up=max(0,int(min({v[0].y,v[t].y,v[t+1].y})));
        int down=min(SH-1,int(max({v[0].y,v[t].y,v[t+1].y})));
        for(int j=up;j<=down;j++)for(int i=l;i<=r;i++){
            V delta=V{i+.5f,j+.5f}-v[0];
            float f=cross(delta,y)/det,g=cross(x,delta)/det;
            if(f<-.0002f||g<-.0002f||f+g>1.0002f)continue;
            Pixel& q=pix[size_t(j)*SW+i];
            float height=32*(h[0]*(1-f-g)+h[t]*f+h[t+1]*g);
            if(q.h<=height)q.set(colour*gain,height);
        }
    }
}
void rod(P a,P b,float w,C c,float lift=.22f){
    V x=a.img(),y=b.img();
    int n=1+int(fabsf(b.z-a.z)*.64f);
    V step=(y-x)*(1.f/n);
    for(int i=0;i<n;i++){
        V p=x+step*i;
        line(p,p+step*1.08f,w,mix(a.z,b.z,(i+.5f)/n)+lift,c*gain);
    }
}
void dot(P p,float w,C col){rod(p+P{-w*.47f,0,0},p+P{w*.47f,0,0},w,col,.47f);}
void deck(float x,float y,float w,float d,float h,C col){
    V p=P{x,y,h}.img();
    quad(p,P{x+w,y,h}.img()-p,P{x,y+d,h}.img()-p,h,0,[&](float,float,C){return col*gain;});
}
P ring(P p,float r,float a){return p+P{cosf(a)*r,sinf(a)*r,0};}
void drum(P p,float r,float h,C c){
    float step=2*PI/60;
    P cap=p+P{0,0,h};
    for(int i=0;i<60;i++){
        float t=step*i;
        P l=ring(p,r,t),b=ring(p,r,t+step),s=ring(cap,r,t),a=ring(cap,r,t+step);
        panel(l,b,a,s,c*(.21f+.55f*sat(-cosf(t))+.16f*rand2(i,43)));
        panel(s,a,cap,cap,c);
        rod(s,a,.56f,i%10==0?flood*.81f:rim*.81f);
        if(i%4==0)rod(l,s,.68f,brick*1.36f);
    }
}
void dish(float x,float y,float r,float az,float tilt){
    P seat{x,y,19.5f};
    drum(seat,r*.79f,3.1f,brick*.69f);
    drum(seat+P{0,0,3.3f},r*.59f,4.2f,{31,8,8});
    drum(seat+P{0,0,7.6f},r*.227f,r*.81f,{75,21,12});
    P drive{x,y,27.2f},base{x,y,27.2f+.93f*r};
    for(int j=0;j<12;j++){
        float a=j*PI/6;P low=ring(drive,r*.54f,a),high=ring(base,r*.16f,a);
        rod(low,high,r*.052f,pitch);
        rod(low,high,r*.024f,zinc);
        rod(low,ring(base,r*.18f,a+.97f),.51f,copper);
        dot(low,1.31f,j%2?flood:lava);
        P brace=ring(drive+P{0,0,r*.36f},.411f*r,a);
        rod(brace,ring(drive+P{0,0,r*.36f},.411f*r,a+PI/6),.78f,light*.94f);
        rod(brace,ring(drive,.54f*r,a+PI/6),.57f,zinc);
        rod(brace,ring(base,r*.16f,a-PI/6),.55f,copper);
    }
    // Parabolic reflector with metallized facets, split seams and a raised focal head.
    P n{cosf(az)*sinf(tilt),sinf(az)*sinf(tilt),cosf(tilt)};
    P u{-sinf(az),cosf(az),0},v{-cosf(az)*cosf(tilt),-sinf(az)*cosf(tilt),sinf(tilt)};
    auto skin=[&](float a,float f,float z=0.f){
        return base+u*(r*f*cosf(a))+v*(r*f*sinf(a))+n*(r*(.31f*f*f+z));};
    const int segments=r>32?48:32,rings=r>32?10:7;
    float da=2*PI/segments;
    for(int j=0;j<segments;j++){
        float a=j*da;
        for(int k=0;k<rings;k++){
            float t=float(k)/rings,s=float(k+1)/rings;
            P A=skin(a,t),B=skin(a+da,t),D=skin(a,s),F=skin(a+da,s);
            float l=(.52f+.48f*cosf(a+1.05f))*s;
            float sheen=powf(l,3.5f)+.53f*powf(sat(-cosf(a+1.22f)*s),5.f);
            C tin=C{45,14,11}+C{165,97,55}*(l+.34f*s)+C{275,227,172}*sheen;
            tin=tin*(.66f+.45f*rand2(j+12,k+3));
            panel(A,B,F,D,tin);
            if(k>=1&&k%2==1)rod(A,B,.31f,pitch*.9f,1.28f);
            if(k>0)rod(A,D,j%4==0?.65f:.31f,j%4==0?zinc*(.92f+l*1.12f):pitch*.94f,1.33f);
            if(k>=3&&j%2==1)rod(B,D,.21f,zinc*(.86f+.72f*l));
        }
        P p=skin(a,1),q=skin(a+da,1),b=skin(a,.97f,-.117f),d=skin(a+da,.97f,-.117f);
        panel(p,q,d,b,C{26,7,9});rod(p,b,.56f,copper);rod(p,d,.33f,zinc);
        rod(b,d,.63f,copper);rod(p,q,.85f,light*(.62f+.84f*sat(-sinf(a))),1.48f);
        if(j%8==0)dot(p+P{0,0,1.88f},1.25f,flood);
    }
    P focus=base+n*(r*1.01f);
    for(int j=0;j<4;j++){
        float a=PI*.5f*j+.39f;
        for(float k:{-.075f,.075f}){
            P b=skin(a+k,.91f, .053f);
            rod(b,focus,1.35f,pitch,.66f);
            rod(b,focus,.56f,j%2?light:copper,1.33f);
            dot(b,.97f,cold);
        }
    }
    rod(focus+n*(-.12f*r),focus+n*(.132f*r),r*.159f,pitch,2);
    rod(focus,focus+n*(.125f*r),r*.115f,copper,2.4f);
    rod(focus+n*(.095f*r),focus+n*(.15f*r+1.9f),.63f,light,3.4f);
    dot(focus+n*(.15f*r+1.7f),1.83f,cold*2.45f);
}
void science(float x,float y,float w,float d,float h){
    panel({x,y+d,19},{x+w,y+d,19},{x+w,y+d,h},{x,y+d,h},{37,6,7});
    panel({x,y,19},{x,y+d,19},{x,y+d,h},{x,y,h},brick*.77f);
    for(float l=21;l<h-1;l+=3.1f)for(float j=1;j<w;j+=2.32f){
        P p{x+j,y+d,l};
        rod(p,p+P{1.51f,0,0},.82f,rand2(int(l),int(j))>.28f?light*1.30f:brick);
    }
    deck(x,y,w,d,h,brick);
    deck(x+.66f,y+.66f,w-1.32f,d-1.32f,h+.35f,pitch);
    deck(x+1.4f,y+1.4f,w-2.8f,d-2.8f,h+.66f,copper*.58f);
    rod({x,y,h},{x+w,y,h},.91f,light);
    for(int j=0;j<int((w-2)/5);j++){
        float a=x+2.f+j*5;
        deck(a,y+2,4,d-4,h+1.f,{34,7,9});
        for(float k=2.36f;k<d-2;k+=1.75f)deck(a,y+k,2.89f,.68f,h+1.24f,zinc);
    }
    dot({x+.65f,y+.65f,h+2.f},1.41f,flood);
}
void solar(float x,float y){
    for(int j=0;j<4;j++){
        float a=x+9.21f*j;
        deck(a,y,8.61f,14,20.44f,pitch);
        deck(a,y,8.61f,12.51f,21.53f,{37,40,46});
        for(int m=0;m<3;m++)for(int k=0;k<5;k++){
            C tint=C{9,16,26}*(.75f+rand2(j*7+m,k));
            deck(a+.33f+m*2.73f,y+.35f+2.39f*k,2.32f,2.03f,21.94f,tint);
        }
        rod({a,y,22},{a+8.61f,y,22},.55f,zinc);
    }
}
void campus(){
    // Three stepped service terraces, central transit spine and runway inset lighting.
    for(int t=-1;t<=1;t++){
        float y=t*57.f,w=t==0?117:93;
        deck(-w,y-28.5f,w*2,57.f,18,{48,9,8});
        deck(-w+1.31f,y-27.3f,w*2-2.62f,54.6f,18.32f,{25,6,8});
        for(int i=int(-w)+2;i<w;i+=6){
            for(int j=-26;j<23;j+=6)deck(i,y+j,5.65f,5.59f,18.61f,brick*(.23f+.15f*rand2(i,j)));
            dot({float(i),y-27.71f,19},.86f,i%5?copper:flood*.69f);
        }
    }
    for(float v:{-48.f,39.f}){
        deck(-93,v-3,186,6,18.9f,{11,5,7});
        for(int j=-23;j<=23;j++){
            float u=j*4.f;
            rod({u,v,19},{u+1.7f,v,19},.48f,light*.48f);
            if(j%3==0)dot({u,v+3.26f,19.12f},.93f,light*1.69f);
        }
    }
    for(int a=0;a<4;a++){
        solar(-85.f+a*42.f,63);
        solar(-85.f+a*42.f,-78);
    }
    for(float s:{-1.f,1.f}){
        for(int t=0;t<7;t++){
            float x=s*(43+4*t);
            deck(x,-37.5f,2.26f,12,19.3f,brick);
            deck(x,-37.5f,2.26f,1.28f,19.6f,t%3?copper:light);
        }
        deck(s*90.f-2,-50,4,93,19.1f,pitch);
        for(int k=0;k<14;k++)dot({s*90.f,-46.f+k*6.f,19.2f},.85f,k%3?copper:light);
        deck(s*40.f-1,-42,2.4f,78,19.2f,{12,4,3});
        for(int k=0;k<17;k++)dot({s*40.f,-41.f+k*4.5f,19.4f},.7f,k%2?copper:light);
        for(int l=0;l<5;l++){
            float x=s*(6.f+l*8.f);
            deck(x,-62,6,9,19.7f,brick);
            deck(x+.4f,-61.5f,5.2f,8.1f,20.f,pitch);
            deck(x+.9f,-61.f,4.2f,7.1f,20.3f,zinc*.6f);
            dot({x,-62,20.4f},.88f,light);
        }
    }
    science(-85,45,19,11,32);
    science(-60,45,28,12,33);
    science(18,45,22,11,29);
    science(46,45,39,12,36);
    science(-105,-21,14,33,29);
    science(95,-17,15,30,34);
    dish(-62,9,22.6f,-.31f,.89f);
    dish(64,4,23.8f,-.72f,1.01f);
    dish(0,0,38.8f,-.47f,.801f);
    dish(-19,51,11.3f,-.57f,.73f);
    dish(4,51,10.3f,-.51f,.78f);
}
}
inline void skywatch(){plateau::campus();}

