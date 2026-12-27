#pragma once
// The roads exist on the same surface as the neighbouring district. Close to
// the centre the apparent azimuth runs ahead of the physical azimuth.
namespace event {
const V heart{2012,2621};
const C obsidian{6,1.5f,3},shade{17,2,4},oxideRed{63,3.4f,5},copper{137,24,9},silver{170,122,93},iron{42,9,10},amber{247,78,21},ruby{221,7,9};
const float tau=6.2831853f, throat=72;
inline V vec(float a){return {cosf(a),sinf(a)};}
inline float sq(float a){return a*a;}
inline float exp2n(float a){return expf(-a*a);}
inline float frac(float a){return a-floorf(a);}
inline V at(float r,float a,float h){
    return project(heart+vec(a)*r,h);
}
void trace(V a,V b,float w,float z,C col){
    V k=b-a;line(a-k*.036f,b+k*.036f,w,z,col);
}
void spiral(float r0,float a0,float slope,float z,float from,float len,float width,C c){
    int n=max(2,int(len*(r0+.3f*len*slope)*.81f));
    V p=at(r0+from*slope,from+a0,z);
    for(int j=1;j<=n;j++){
        float t=from+len*j/n;
        V q=at(r0+t*slope,t+a0,z);
        trace(p,q,width,z,c);p=q;
    }
}
void balconies(float ri,float ro,float a,float angle,float z,float top,unsigned id){
    int n=max(3,int(angle*ro/3.9f));
    float step=angle/n;
    float glow=.27f+.77f*rnd(id+33);
    C plate=(rnd(id+13)<.28f?iron:oxideRed)*glow;
    for(int i=0;i<n;i++){
        float t=a+i*step,half=t+.5f*step;
        float sun=.45f+.49f*cosf(half+1.24f);
        for(float r:{ri,ro}){
            V pos=at(r,t,z),x=at(r,t+step,z)-pos,y=at(r,half,top)-at(r,half,z);
            if(cross(x,y)*(r==ri?-1:1)>0)continue;
            // Recessed galleries across the cliff wall
            quad(pos-x*.012f,x*1.025f,y,z,top-z,[&](float u,float v,C){
                float xx=u*4.08f,yy=v*(top-z)/1.83f;
                float edge=frac(yy),slot=frac(xx);
                float lit=rnd(id+(4*i+int(xx))*711u+int(yy)*1069u);
                C color=iron*(.35f+.46f*v);
                if(edge<.24f)color=obsidian;
                if(edge>.69f&&int(yy)%5==0)color+=copper*.76f;
                if(slot>.13f&&slot<.79f&&edge>.23f&&edge<.66f&&lit>.53f){
                    color+=(lit>.92f?silver:amber)*((lit-.51f)*1.77f);
                }
                if(slot<.06f)color+=oxideRed*.66f;
                return color*(.42f+.51f*glow+.23f*sun);
            });
            if(i%3==0)trace(pos,pos+y,.51f,top,copper*glow);
        }
        int nrad=max(4,int(ro*step*2.6f));
        for(int b=0;b<nrad;b++){
            float u=t+step*(b+.5f)/nrad;
            V p=at(ri,u,top),l=at(ro,u,top)-p;
            V v=vec(u).rotate()*(ro*step*1.08f/nrad);
            quad(p-v*.5f,v,l,top,0,[&](float,float x,C){
                float h=x*(ro-ri);
                C c=plate*(.57f+.85f*sun);
                if(i%3==0)c=c*.48f;
                if(h<.64f||ro-ri-h<.61f)c+=copper*glow;
                if(x>.2f&&x<.62f)c=frac(h*.8f)<.54f?iron:shade;
                if(b==0)c+=copper*(sun*.55f);
                return c;
            });
        }
        for(float r:{ri+.28f,ro-.28f}){
            trace(at(r,t,top+.18f),at(r,t+step,top+.18f),.49f,top+.2f,(i%7==0?silver:amber)*(glow*.71f));
        }
        if(i%3==0){
            trace(at(ri,t,top+.25f),at(ro,t,top+.25f),.41f,top+.31f,copper*glow);
            V q=at(ri+.88f,t+.002f,top+.51f);
            trace(q,q+vec(t)*.77f,.71f,top+.55f,(i%6==0?light:ruby)*glow);
        }
    }
}
void city(){
    if(bandY>(heart.y+356)*scale||bandY+SH<(heart.y-356)*scale)return;
    // Disjoint stepped tiers; sight lines into the fissures remain open.
    for(int j=0;j<11;j++){
        float orbit=10.5f+j*11.8f;
        int N=9+2*j;
        float start=rnd(998+j)*tau;
        for(int i=0;i<N;i++){
            unsigned id=13972+j*9151+i*47;
            if(rnd(id+1)<.19f)continue;
            float a=start+i*tau/N;
            float inner=orbit+rnd(id+4)*2.3f;
            float extent=tau/N*(.68f+.29f*rnd(id+8));
            float h=7+4.2f*j+17*rnd(id)+26*powf(rnd(id+67),3);
            float outer=inner+6.f+4.38f*rnd(id+33);
            balconies(inner,outer,a,extent,0,h,id);
            if(rnd(id+222)>.61f&&j>1)
                balconies(inner+1.43f,outer-1.39f,a+.22f*extent,extent*.65f,h,h+24*rnd(id+33)+7,id*54);
        }
    }
    // Swept causeways descend into the well. There is no freestanding ring.
    for(int k=0;k<7;k++){
        float a=-1.6f+k*tau/7+.231f*rnd(k*48);
        float slope=22.6f+21*rnd(k*179+66);
        float len=3.51f+1.12f*rnd(k*16+252);
        float r=8+6*rnd(k+95);
        float z=43+5.6f*k;
        int n=int(len*57);
        for(int i=0;i<n;i++){
            float t=len*i/n,u=len*(i+1)/n;
            float w=1.4f+3.7f*sinf(PI*t/len);
            float br=(1.f-smooth((t/len-.72f)*3.57f))*(.43f+.54f*rnd(i/12+k*13+879));
            float h=z*(1-.68f*smooth((t/len-.56f)*2.3f));
            auto ray=[&](float x,float d,float layer){return at(r+x*slope+d,a+x,h+layer);};
            if(i%7==0){
                V v=ray(t,0,0);
                trace(at(r+t*slope,a+t,1),v,1.38f,h-.81f,iron);
                trace(ray(t,-w,.08f),ray(t,w,.08f),.83f,h+.04f,copper*br);
            }
            trace(ray(t,0,0),ray(u,0,0),w*2.71f,h,shade);
            trace(ray(t,0,.1f),ray(u,0,.1f),w*1.85f,h+.1f,oxideRed*(br*.57f));
            for(int side:{-1,1}){
                float lat=w*side;
                trace(ray(t,lat,.35f),ray(u,lat,.35f),.7f,h+.4f,(side<0?amber:copper)*br);
                float f=rnd((i/4+8)*728u+41*k+side);
                if(f>.52f){
                    trace(ray(t,lat*.55f,.61f),ray(u,lat*.55f,.61f),.55f,h+.69f,(side==1?lava:light)*(br*f));
                }
            }
        }
    }
    // Fine filaments break into groups of bays, service bridges and dark gaps.
    for(int i=0;i<31;i++){
        float a=rnd(i*14287+1139)*tau;
        float z=71+.83f*i;
        float r=4+56*rnd(219+i*47);
        float slope=6+12*rnd(161+i*196);
        float len=1.2f+3*rnd(73+i*81);
        float q=.25f+.46f*rnd(i*381+937);
        spiral(r,a,slope,z,0,len,.51f,copper*q);
        for(int j=0;j<13;j++){
            float t=rnd(i*134+253*j)*len;
            spiral(r,a,slope,z+.17f,t,.05f+.16f*rnd(i*23+73*j),.33f,(j%4?amber:light)*q);
        }
    }
}
// Ray map is the identity (including its first derivative) outside the
// central district. Sources for all pixels are sampled from the same pass.
void lens(){
    const float bound=362;
    const int ox=roundf(heart.x*scale)-bandX,oy=roundf(heart.y*scale)-bandY;
    int L=int((bound+4)*scale);
    if(ox+L<=0||oy+L<=0||ox-L>=SW||oy-L>=SH)return;
    int x0=max(0,ox-L),x1=min(SW,ox+L),y0=max(0,oy-L),y1=min(SH,oy+L);
    int pitch=x1-x0;
    vector<Pixel> src(size_t(pitch)*(y1-y0));
    for(int j=y0;j<y1;j++)memcpy(src.data()+(j-y0)*pitch,pix.data()+j*SW+x0,sizeof(Pixel)*pitch);
    auto ray=[&](float x,float y){
        float u=min(float(pitch-2),max(0.f,x*scale+ox-x0-.5f)),v=min(float(y1-y0-2),max(0.f,y*scale+oy-y0-.5f));
        int i=u,j=v;u-=i;v-=j;
        auto* m=src.data()+j*pitch+i;
        return (m[0].col()*(1.f-u)+m[1].col()*u)*(1.f-v)+(m[pitch].col()*(1.f-u)+m[pitch+1].col()*u)*v;
    };
    #pragma omp parallel for schedule(dynamic,12)
    for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
        float x=(i-ox+.5f)/scale,y=(j-oy+.5f)/scale;
        float radius=sqrtf(x*x+y*y);
        if(radius>=bound)continue;
        Pixel& px=pix[j*SW+i];
        float r=radius-throat;
        if(r<0){px.set({0,0,0},0);continue;}
        float u=atan2f(y,x);
        float s=1-smooth(r/(bound-throat));
        float a=u-s*(.45f+.72f*logf(1+162.f/(r+7.5f)));
        float t=radius-throat*s;
        float ag=a-.5f*s*s*sinf(2*u+1.18f+.006f*t);
        float w=s*min(1.f,t*.015f);
        t+=w*(11*sinf(u*3-.64f+t*.009f)+6*cosf(2.0f*u-.007f*t));
        C c=ray(t*cosf(ag),t*sinf(ag));
        // The bright arc recedes into the darkness instead of a closed disk.
        float ph=u+.825f+.011f*r;
        float crest=exp2n(1.92f*sinf(ph))*(.79f+.31f*cosf(ph));
        float spark=exp2n(6.82f*sinf(u+.73f))*(.91f+.61f*cosf(ph));
        float bright=.26f+.69f*crest+.53f*spark;
        c=c*mix(1.f,.22f+bright*(.77f+.52f*exp2n(r/90)),s);
        if(r<114){
            float lightfall=expf(-r*.05f);
            float density=.34f+.56f*noise(x,y,9)+.36f*noise(x,y,1.18f);
            float near=expf(-r/6.7f);
            float drift=.55f+.5f*cosf(u+.63f);
            float band=frac(r*.47f+1.83f*cosf(u*2-r*.072f)+.78f*sinf(u*4+.06f*r));
            float grain=frac(u*42.66f-r*.36f+3*cosf(3*u+r*.09f));
            float line=exp2n((band-.6f)*9.8f);
            float heat=(.28f+.61f*line+.41f*grain+.41f*noise(x,y,3.8f))*density;
            c+=C{305,11,5}*(heat*lightfall*bright);
            c+=C{430,25,11}*(near*bright*density*(.48f+.54f*line));
            float thin=exp2n((r-.42f)/.41f);
            float rift=exp2n((r-2.1f-.56f*cosf(3*u))/.23f);
            c+=C{679,149,31}*((.54f+1.55f*bright)*thin*(.76f+.22f*drift));
            c+=C{764,86,30}*(rift*density*bright);
            float f=.11f+.89f*exp2n(3*sinf(2*u+1.33f));
            c+=C{254,16,4}*(1.4f*lightfall*heat*bright*f);
            // A sparse, secondary image of the streets at the rim.
            if(r<9){
                float m=186-34*logf(.5f+r);
                c+=ray(m*cosf(u-.97f),m*sinf(u-.97f))*(.37f*near*bright);
            }
            for(float ang:{-.739f,2.53f}){
                float p=sinf(u-ang)*radius,q=r-.86f;
                if(cosf(u-ang)<0)continue;
                float power=(ang<0?1.f:.39f);
                c+=C{940,470,283}*(power*(3.7f*exp2n(p/1.46f)*exp2n(q/1.33f)+1.3f*exp2n(p/6.f)*exp2n(q/2.15f)));
                c+=C{450,62,19}*(power*.76f*exp2n(p/10.2f)*exp2n(q/8.1f));
            }
        }
        // Very thin stellar diffraction flare, attenuated outside the caustic.
        float d=x-54.43f,e=y+49.06f;
        c+=C{485,143,55}*(expf(-fabsf(d)*.031f)*exp2n((e+d*.065f)/.47f)+.54f*expf(-fabsf(e)*.075f)*exp2n(d/.42f));
        px.set(c,px.h);
    }
}
}
namespace event {
// A counterprint, embedded at 1:115 scale in a dark roof that follows the
// angle of the local bend. Relit by the same environment as its neighbours.
inline void cameo(){
    V site{1742,3016},D{.79f,-.6131068f},N=D.rotate();
    auto axis=[&](float a,float r){return site+D*(r*28.f*cosf(a))+N*(r*18.4f*sinf(a));};
    if((site.y+51)*scale<bandY||(site.y-57)*scale>bandY+SH)return;
    for(int j=0;j<116;j++){
        float a=tau*j/116,b=tau*(j+1)/116;
        V p=axis(a,1),q=axis(b,1);
        for(int z=3;z<38;z+=2){
            V u=project(p,z),v=project(p,z+2);
            trace(u,v,1.54f,z+1,shade);
            if(j%5==0)trace(u,v,.34f,z+1.1f,copper);
            if(rnd(j*6381u+z*329u)>.55f)trace(v,project(q,z+2),.29f,z+2,(j%8?ruby:silver)*.48f);
        }
        for(float ratio:{1.f,1.046f,1.14f}){
            V u=project(axis(a,ratio),38.7f),v=project(axis(b,ratio),38.7f);
            trace(u,v,.27f,39.3f,(j%9==1?silver:copper)*(ratio>1.1f?.58f:.9f));
        }
        if(j%3==0)trace(project(axis(a,1.04f),39),project(axis(a+.024f,1.143f),39),.29f,39.4f,copper*.63f);
    }
    V center=project(site,39);
    V span1=D*56.1f,span2=N*36.9f;
    // Shade an elliptical recess without a rectangular cutout.
    int x0=max(0,int((center.x-30)*scale)-bandX),x1=min(SW,int((center.x+30)*scale)-bandX);
    int y0=max(0,int((center.y-30)*scale)-bandY),y1=min(SH,int((center.y+30)*scale)-bandY);
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
        V v=V{(x+bandX+.5f)/scale,(y+bandY+.5f)/scale}-center;
        float u=v.dot(D)/28.12f,w=v.dot(N)/18.49f,m=u*u+w*w;
        if(m>1)continue;
        Pixel& px=pix[y*SW+x];if(px.h>39.1f*32)continue;
        float X=2000+(w*.954f-u*.296f)*2210,Y=2621+(w*.296f+u*.954f)*2740;
        float a=sample(X,Y);
        float n=rand2(floorf(X/26),floorf(Y/19));
        C c=shade*.49f;
        if(a>.04f)c+=oxideRed*(.71f+.44f*n);
        float glint=sat(1-fabsf(a+.09f)*2.8f);
        c+=amber*(glint*(.46f+.44f*n));
        if(a>.23f&&n>.91f)c+=copper*.73f;
        if(sq(X-2012)+sq(Y-2621)<110.f*110)c=obsidian;
        if(m>.94f)c=copper*(m>.978f?.93f:.14f);
        px.set(c,39*32);
    }
    for(int j=0;j<2;j++)for(int k:{-1,1}){
        V p=axis(.83f+j*PI,1.f);
        V q=p+D*(34*k)+N*((j==0?1:-1)*9.f);
        trace(project(p,37),project(q,15),1.6f,35,iron);
        trace(project(p,37),project(q,15),.28f,35.2f,copper*.84f);
    }
}
}

