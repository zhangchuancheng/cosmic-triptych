#pragma once
// A strip of inhabited land turns over. The datum is a spline through a ridge
// of the original field. All coordinates, including depth, are in city units.
namespace other_side {
const C abyss{6,2,4}, iron{23,6,6}, wine{47,7,6}, kiln{112,18,9}, umber{120,45,18},
    bronze{182,65,21}, gold{250,133,55}, shell{230,172,119}, frost{164,152,148}, coal{26,13,16};
float sqr(float x){return x*x;}
float pulse(float x){return expf(-x*x);}
float frac(float x){return x-floorf(x);}
struct P{V p;float z;};
P lerp(P a,P b,float w){return {a.p+(b.p-a.p)*w,mix(a.z,b.z,w)};}
P lift(P a,float dz){return {a.p,a.z+dz};}
void rod(P a,P b,float w,C c,float bias=0){
    V m=b.p-a.p; float l=m.len();
    if(l<.012f)return;
    V u=m*(1.f/l),v=u.rotate()*w;
    float d=min(l*.04f,w*.43f);
    quad(a.p-u*d-v*.5f,v,m+u*(2*d),a.z+bias,b.z-a.z,[&](float,float,C){return c;});
}
void pin(P a,float w,C c){
    V u{w*.5f,0};rod({a.p-u,a.z},{a.p+u,a.z},w,c,.21f);
}
// Two triangles avoid the affine distortion of a quadrilateral at a fold.
template<class S> void panel(P a,P b,P c,P d,S color,float bias=0,float opacity=1){
    auto half=[&](P p,P e,P f,bool opposite){
        V o=p.p*scale; o.y-=bandY; o.x-=bandX;
        V s=(e.p-p.p)*scale,t=(f.p-p.p)*scale;
        float det=cross(s,t);if(fabsf(det)<.0001f)return;
        float inv=1.f/det;
        int x0=max(0,int(o.x+min({0.f,s.x,t.x}))),x1=min(SW,int(o.x+max({0.f,s.x,t.x}))+1);
        int y0=max(0,int(o.y+min({0.f,s.y,t.y}))),y1=min(SH,int(o.y+max({0.f,s.y,t.y}))+1);
        for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
            V delta=V{x+.5f,y+.5f}-o;
            float u=cross(delta,t)*inv,v=cross(s,delta)*inv;
            if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
            float h=32*(bias+p.z+u*(e.z-p.z)+v*(f.z-p.z));
            Pixel &px=pix[y*SW+x];
            if(h>=px.h){
                C covers=color(opposite?1-u:u,opposite?1-v:v);
                if(opacity<1)covers=covers*opacity+px.col()*(1-opacity);
                px.set(covers,h);
            }
        }
    };half(a,b,d,false);half(c,d,b,true);
}
struct Frame{
    V p,n;float fold,z,r,amp;
    P at(float lateral,float vertical,float extra=0)const{
        float c=cosf(fold),s=sinf(fold);
        float h=z+s*lateral+c*vertical+extra;
        V q=p+n*(lateral*c-vertical*s);
        return {project(q,h),h};
    }
    P radial(float radius,float angle,float extra=0)const{
        return at(radius*cosf(angle),radius*sinf(angle),extra);
    }
};
struct Vein{
    vector<V> points;
    float width,alt,turn,exposure;
    int style;
    unsigned seed;
    float length=0;
    vector<float> arc;
    Vein(initializer_list<V> path,float width,float alt,float turn,float exposure,int style,unsigned seed):
        points(path),width(width),alt(alt),turn(turn),exposure(exposure),style(style),seed(seed){
        arc.push_back(0);
        for(size_t i=1;i<points.size();i++){length+=(points[i]-points[i-1]).len();arc.push_back(length);}
    }
    V along(float t)const{
        float s=length*t;
        int count=int(points.size());
        int k=0;
        while(k<count-2&&arc[k+1]<s)k++;
        float span=arc[k+1]-arc[k],x=(s-arc[k])/span;
        V a=points[k],b=points[k+1];
        V u=k==0?b-a:(b-points[k-1])*(span/(arc[k+1]-arc[k-1]));
        V v=k==count-2?b-a:(points[k+2]-a)*(span/(arc[k+2]-arc[k]));
        return a+(b-a)*(x*x*(3-2*x))+u*(x*(1-x)*(1-x))-v*(x*x*(1-x));
    }
    Frame frame(float t)const{
        V p=along(t),ax=along(t+.003f)-along(t-.003f);
        V n=ax.rotate()*(1.f/max(.001f,ax.len()));
        float s=max(0.f,sinf(PI*t)),w=smooth(s*1.29f);
        float f=smooth((t-.16f)/.68f);
        float a=PI*turn*f;
        float r=width*(.07f+.93f*powf(s,.77f));
        float height=4+alt*w*(.81f+.19f*s);
        if(style==0){r*=.89f+.24f*cosf(4*PI*t+.61f);a+=.32f*sinf(2*PI*t)*s;}
        if(style==1){a=PI*turn*smooth((t-.21f)/.54f);r*=.87f+.21f*cosf(4*PI*t-1);}
        if(style==2){a=PI*turn*(f-.11f*sinf(t*4*PI)*s);height+=s*13*cosf(4*PI*t);}
        if(style==3){a=PI*turn*(f+.129f*sinf(4*PI*t)*s);r*=.94f+.20f*sinf(5*PI*t);}
        // Correct for optical displacement over the northern arc.
        float back=style==2?.6f:style==4?.55f:.16f;
        p=p+(V{2440,5070}-p)*(height*back/7700.f);
        return {p,n,a,height,r,(.23f+.77f*smooth(s*1.36f))*exposure};
    }
    // A radial cluster of thin inhabited towers on each face of each deck.
    void houses()const{
        unsigned id=seed;
        for(int side:{-1,1})for(int up:{-1,1}){
            for(float u=length*.108f;u<length*.89f;){
                float len=3.1f+8.14f*rnd(id+46);
                float t=(u+.5f*len)/length;
                u+=len+.85f;id+=421;
                Frame center=frame(t);
                float v=rnd(id+615);
                if(v<.185f || (style==1&&v<.61f))continue;
                float w=center.r*(.19f+.149f*rnd(id+88));
                float h=(.19f+.86f*powf(rnd(id+30),2.7f))*center.r;
                if(style==0)h*=1.43f+.51f*pulse((t-.505f)*9.f);
                if(style==3)h*=.67f;
                float lat=side*center.r*(.535f+rnd(id+44)*.14f);
                float l=1.68f;
                Frame f[2]={frame(t-len*.5f/length),frame(t+len*.5f/length)};
                int layers=1+int(h>13)+int(h>25);
                for(int k=0;k<layers;k++){
                    float high=1.68f+h*(k+1)/layers;
                    float ratio=1-.18f*k;
                    P lo[4],hi[4];
                    for(int j=0;j<4;j++){
                        int e=(j==1||j==2);
                        float x=lat+(j<2?-.5f:.5f)*w*ratio;
                        Frame g=f[e];
                        g.p=g.p+(center.p-g.p)*(.14f*k);
                        lo[j]=g.at(x,up*l);hi[j]=g.at(x,up*high);
                    }
                    unsigned key=id+217*k;
                    float br=(.48f+.72f*rnd(key+52))*center.amp;
                    for(int j=0;j<4;j++){
                        int i=(j+1)%4;
                        int nx=max(2,int((j%2?w:len)*.93f*ratio));
                        int ny=max(2,int((high-l)/1.56f));
                        int group=1+int(rnd(key+2)*3);
                        float sun=.69f+.36f*cosf(j*1.57f+center.fold+up);
                        panel(lo[j],lo[i],hi[i],hi[j],[&](float x,float y){
                            float a=x*nx,b=y*ny;int m=int(a),n=int(b);
                            float R=rnd(key+991*(m/group)+71*n);
                            C c=wine*(.36f+.6f*y)+coal*(.59f*sun);
                            if(frac(a)<.16f||frac(b)<.29f)c=c*.32f;
                            else if(R<.49f)c+=(R<.1f?frost:R<.33f?gold:kiln)*(.39f+1.24f*rnd(key+347*n+m));
                            if(n%4==0&&frac(b)<.23f)c+=bronze*.54f;
                            return c*(br*sun);
                        });
                        rod(lo[j],hi[j],.33f,bronze*(br*sun),.19f);
                        rod(hi[j],hi[i],.37f,(k==layers-1?gold:bronze)*(.74f*br),.2f);
                    }
                    panel(hi[0],hi[1],hi[2],hi[3],[&](float x,float y){
                        float d=min(min(x,1-x),min(y,1-y));
                        C c=(v<.51f?kiln:iron)*(.51f+.42f*rnd(key));
                        if(d<.067f)c+=gold*.68f;
                        if(d>.19f&&d<.27f)c=abyss;
                        if(d>=.27f)c=frac(x*9)>.48f?umber*.84f:coal;
                        return c*br;
                    },.02f);
                    if(style==0&&k==layers-1&&h>26){
                        for(int jj=0;jj<4;jj++){
                            int ii=(jj+1)%4;
                            P a=lerp(lo[jj],hi[jj],.72f),b=lerp(lo[ii],hi[ii],.72f);
                            rod(a,b,.81f,iron*br,.23f);
                            rod(a,b,.34f,(jj%2?gold:bronze)*br,.37f);
                        }
                        P crown=center.at(lat,up*(high+4.18f));
                        P antenna=center.at(lat,up*(high+7.28f));
                        for(int jj=0;jj<4;jj++)rod(hi[jj],crown,.39f,bronze*(.88f*br),.03f);
                        rod(crown,antenna,.33f,gold*br);pin(antenna,.62f,light*br);
                    }
                    if(k==layers-1&&v>.74f&&h<27){
                        auto p=hi[up==1?2:1];
                        auto q=f[1].at(lat+(up==1?.5f:-.5f)*w*ratio,up*(high+3.5f));
                        rod(p,q,.41f,gold*br);pin(q,.82f,shell*(br*2.8f));
                    }
                    l=high;
                }
            }
        }
    }
    // The silver edge of each face follows the same rail through the inversion.
    void skin()const{
        int seg=ceilf(length/1.6f);
        for(int i=0;i<seg;i++){
            float t=i/float(seg);
            Frame a=frame(t),b=frame((i+1.f)/seg);
            float env=.5f*(a.amp+b.amp);
            float shimmer=.55f+.4f*cosf(t*21+seed);
            for(int s:{-1,1}){
                float inside=style==1?.61f:style==3?.38f:.23f;
                float outside=style==1?.91f:.88f;
                auto corners=[&](Frame g,float r,float z){return g.at(g.r*r*s,z);};
                for(int k:{-1,1}){
                    P p=corners(a,inside,k*1.65f),q=corners(b,inside,k*1.65f);
                    P r=corners(b,outside,k*1.65f),u=corners(a,outside,k*1.65f);
                    float beam=pulse(5.f*sinf(a.fold+.91f*s+sin(t*8)*.33f));
                    panel(p,q,r,u,[&](float x,float y){
                        float f=(i+x)*length/seg, l=y*6.f;
                        int j=int(l),bay=int(f*.174f);
                        C c=(j%2?iron:wine)*(.45f+.45f*rnd(31*bay+j+seed));
                        if(frac(l)<.17f || frac(f*.174f)<.037f)c+=umber*.83f;
                        if(frac(f*.73f)<.15f)c=c*.41f;
                        if(j==1&&frac(f*.33f)<.29f)c+=bronze*.74f;
                        return (c+shell*(beam*.57f*sqr(y)))*env;
                    });
                    rod(p,q,.75f,bronze*(env*.93f),.16f);
                    rod(r,u,.92f,gold*(env*(.51f+.9f*beam)),.16f);
                    // Intermittent signal bars embedded in the platform.
                    if(i%5<2)rod(lerp(p,u,.14f),lerp(q,r,.14f),.52f,shell*(env*1.62f),.16f);
                }
                for(float f:{outside,inside}){
                    P p=corners(a,f,-1.65f),q=corners(b,f,-1.65f);
                    P r=corners(b,f,1.65f),u=corners(a,f,1.65f);
                    panel(p,q,r,u,[&](float x,float y){
                        float k=frac((x+i)*1.89f);
                        return (y<.12f||y>.87f?bronze:(k<.21f?iron:umber))*env;
                    });
                    if(i%2)rod(p,r,.39f,shell*(env*.78f),.18f);
                    else rod(q,u,.39f,shell*(env*.88f),.18f);
                }
                // Two independent edge lines pass behind, then above the houses.
                for(int j=0;j<2;j++){
                    float S=s*(.932f+j*.096f);
                    auto rail=[&](Frame g){return g.at(g.r*S,1.87f*s);};
                    P p=rail(a),q=rail(b);
                    float sun=pulse(4.f*sinf(a.fold-.72f*s+.46f*j));
                    rod(p,q,1.9f,iron*env,.11f);
                    rod(p,q,.87f,(j?gold:bronze)*(env*(.49f+shimmer*.56f+.97f*sun)),.28f);
                    int code=(i*3+int(seed)*29+3*j+33*s+3171)%(j?79:37);
                    if(code<10)rod(p,q,.84f,(s>0?light:lava)*(env*(1.33f+sun)),.42f);
                    if(code==1||code==2)pin(q,1.03f,shell*(env*2.23f));
                    if(i%4==0)rod(corners(a,.79f,s),p,.64f,bronze*(env*.83f));
                }
            }
        }
    }
    void vault()const{
        const int n=int(length/(style==1?3.38f:4.23f));
        for(int k=1;k<n;k++){
            float t=k/float(n);
            Frame f=frame(t);
            float wave=.5f+.5f*cosf(t*15.3f+seed*.17f);
            float dist=f.r,env=f.amp;
            // Spaced ribs spring up from two diverging rails. Every few spans
            // a finer secondary rib supports a walkway or anchored tension cable.
            if(k%4==0 || (style==1&&k%2==0)){
                float r=dist*(style==1?.72f:.42f);
                rod(f.at(-r,0),f.at(r,0),1.35f,wine*env);
                rod(f.at(-r,0),f.at(r,0),.46f,bronze*env,.15f);
            }
            for(int s:{-1,1}){
                if((k%3==0||style==1) && k%4!=0){
                    P a=f.at(dist*s,0);
                    V anchor=f.p+f.n*(dist*s*.82f);
                    P b={project(anchor,2),2};
                    rod(a,b,1.24f,iron*env);
                    rod(a,b,.42f,(k%6==0?gold:kiln)*env,.16f);
                    P c=f.at((style==1?.58f:.32f)*dist*s,0);
                    rod(c,lerp(a,b,.52f),.76f,umber*(env*.78f));
                }
                bool fin=style==1||style==2||style==3;
                int times=fin?16:11;
                auto profile=[&](float u){
                    float shift=(style==1?.042f:.029f)*sin(PI*u)*s;
                    Frame g=frame(t+shift*wave);
                    float theta=u*PI;
                    float c=g.r*(style==1?.75f:style==2?.74f:style==3?.79f:.249f);
                    float arch=(style==1?.73f:style==2?1.11f:style==3?.96f:.43f);
                    float ht=arch*(.64f+.58f*wave)*g.r;
                    float rise=ht*sinf(theta);
                    return g.at(c*cosf(theta),s*(rise+.17f*dist*sin(2*theta+PI*t)*sin(theta)));
                };
                if(style>=4&&k%3)continue;
                P last=profile(0);
                for(int d=1;d<=times;d++){
                    float u=d/float(times);
                    P pt=profile(u);
                    float spec=.5f+.5f*sinf(f.fold+s*u*PI+.84f);
                    C hue=k%6==0?shell:bronze;
                    float val=(.17f+.55f*spec+.61f*powf(spec,9))*env;
                    rod(last,pt,k%6==0?1.32f:.86f,wine*(env*.95f));
                    rod(last,pt,k%6==0?.67f:.43f,hue*val,.14f);
                    if(d==times/2&&k%8==0) pin(pt,.83f,light*env);
                    last=pt;
                }
            }
        }
        // Suspended filament bundles. Their ends enter the regular fabric of
        // the adjacent district. Hangers are fine enough to see through.
        int count=style==1?10:style==2?12:style==3?7:style==0?4:2;
        for(int side:{-1,1})for(int j=0;j<count;j++){
            int seg=int(length*.58f);
            float phase=float(j)/(count-1);
            auto course=[&](float t){
                Frame f=frame(t);
                float s=sinf(t*PI);
                float a=s*s*((phase-.5f)*(style==2?1.52f:1.15f)+.5f*sinf(PI*t*3+seed*.45f));
                float rad=1.07f+phase*(style==0?.15f:.32f);
                if(style==1){a+=.3f*sinf(2*PI*t);rad=1.03f+.34f*phase;}
                if(style==3){a+=.58f*sinf(t*4*PI);rad=1.04f+.56f*phase;}
                return f.radial(side*f.r*rad,a);
            };
            P prev=course(0);
            for(int i=1;i<=seg;i++){
                float t=i/float(seg);
                P q=course(t);
                Frame f=frame(t);
                float flare=pulse(sinf(t*8+phase*.59f+seed*.83f+side*1.74f)*6.7f);
                float shine=.4f+.5f*frac(j*.4571f)+1.09f*flare;
                C color=(j==count-1||j==1?shell:(j%3?bronze:kiln))*(f.amp*shine);
                if(j==count-1||j==0)rod(prev,q,1.37f,iron*f.amp);
                rod(prev,q,j==0?.68f:j==count-1?.48f:.31f,color,.12f);
                if(i%8==0&&(j==count-1||j==0)){
                    rod(q,f.at(side*f.r*.91f,0),.39f,bronze*(f.amp*.84f));
                    if(i%32==0)pin(q,.91f,light*(f.amp*1.75f));
                }
                prev=q;
            }
        }
    }
    // An access line from the street face to the neighbouring urban fabric.
    // Let each of its two outer tracks settle into the nearest lane of lights.
    void join()const{
        if(style==1||style==3)for(int dir:{-1,1}){
            const Frame origin=frame(dir>0?1.f:0.f);
            V ray=origin.n.rotate()*(-dir);
            for(int k:{-1,1}){
                P p=origin.at(k*origin.r*(dir==1?-1:1),0);
                float r=origin.r;
                for(int i=1;i<=62;i++){
                    float s=i/62.f;
                    V base=origin.p+ray*(s*126.f);
                    float x=r;
                    if(i>9){
                        float score=10000;
                        for(float d=16;d<=41;d+=1.f){
                            V near=base+origin.n*(d*k);
                            float w=fabsf(sample(near.x,near.y)+.62f)+.01f*fabsf(d-26.f);
                            if(w<score){score=w;x=d;}
                        }
                    }
                    r=mix(r,x,.14f*smooth(s*2));
                    V pt=base+origin.n*(k*r);
                    P q{project(pt,4.1f-2.95f*s),4.1f-2.95f*s};
                    float val=(.31f+.27f*sinf(PI*s))*(1.f-smooth(s*1.1f))*.76f*exposure;
                    rod(p,q,1.9f*(1-.8f*s),wine*.68f,.3f);
                    rod(p,q,.62f*(1-.64f*s),(i%7==0?light:bronze)*val,.51f);
                    p=q;
                }
            }
        }
        for(int dir:{-1,1})for(int side:{-1,1}){
            const bool outer=(style==1||style==3);
            float start=dir<0?.37f:.66f;
            float extent=outer?.63f:.52f;
            V last; P prev{};float shift=0;
            const int M=118;
            for(int i=0;i<=M;i++){
                float a=i/float(M),t=start+dir*extent*a;
                float tc=sat(t),len=(t-tc)*length;
                Frame f=frame(tc);
                float swap=dir==1?-1.f:1.f;
                float g=smooth(a*1.77f);
                V tangent=f.n.rotate()*(-1);
                V p=f.p+tangent*len;
                float lat=side*(outer?28.f:23.f);
                if(i>0){
                    float best=1e7f,goal=lat;
                    for(int j=-9;j<=10;j++){
                        float u=lat+j;
                        V q=p+f.n*u;
                        float val=fabsf(sample(q.x,q.y)+.17f)+fabsf(j)*.013f+fabsf(shift-u)*.026f;
                        if(val<best){best=val;goal=u;}
                    }
                    shift=mix(shift,goal,.21f);
                }else shift=lat;
                P root=f.at(side*swap*f.r*1.028f,1.87f*side*swap);
                float h=3+(1-smooth((a-.27f)/.56f))*(18+11*sinf(PI*a));
                V q=p+f.n*shift;
                P target={project(q,h),h};
                P cur=lerp(root,target,g);
                float br=(1-smooth((a-.48f)*1.93f))*(.45f+.54f*smooth(a*5))*exposure;
                if(i){
                    V diff=cur.p-prev.p;
                    V normal=diff.rotate()*(1.45f/max(.01f,diff.len()));
                    if(i==1)last=normal;
                    float w=1-.8f*smooth((a-.5f)*2);
                    if(outer || i<80){
                        rod(prev,cur,3.15f*w,iron*(.6f+.35f*br));
                        for(int s:{-1,1}){
                            rod({prev.p+last*(s*w),prev.z},{cur.p+normal*(s*w),cur.z},.48f*w,
                                (s==side?bronze:kiln)*br,.25f);
                        }
                    }
                    rod(prev,cur,.66f*w,((i+seed+side)%11<3?shell:bronze)*(br*1.1f),.44f);
                    if(i%8==2){
                        rod(cur,{q,1},.81f,wine*br);
                        pin(cur,.79f*w,gold*(1.5f*br));
                    }
                    last=normal;
                }
                prev=cur;
            }
        }
    }
    // The carriage floor, side windows and overhead collectors are attached to the
    // local street frame, not to the image plane. The roof gives way to a profile
    // of the windows, followed by the illuminated observation deck on the belly.
    void nighttrain()const{
        const C hull{196,88,54},charcoal{10,4,7},warm{251,167,121};
        for(int track:{-1,1}){
            const float gain=track<0?1.04f:.68f;
            auto seat=[&](Frame f,float y,float v){
                return f.at((1.31f*f.r+2.95f)*track+y,v*float(-track));
            };
            // Each short stretch of girder actually inverts at the same rate
            // as the cabins. The upper and lower lines exchange sides.
            int n=int(length/.99f);
            for(int j=0;j<n;j++){
                float t=float(j)/n;
                Frame f=frame(t),g=frame(float(j+1)/n);
                float taper=smooth((.5f-fabsf(t-.5f))/.16f);
                float br=f.amp*gain*(.70f+.30f*taper);
                float hw=.65f*taper+.21f;
                P a=seat(f,-hw,0),b=seat(g,-hw,0),c=seat(g,hw,0),d=seat(f,hw,0);
                panel(a,b,c,d,[&](float x,float y){
                    return (j%3==0?iron:charcoal)*br;
                });
                for(int k:{-1,1}){
                    P p=seat(f,hw*k,0),q=seat(g,hw*k,0);
                    rod(p,q,.39f,(k==track?bronze:kiln)*(br*.86f),.13f);
                    if(j%14==1)pin(p,.72f,(k==track?warm:lava)*br);
                }
                if(j%7==0){
                    P p=seat(f,0,0),q=f.at(track*f.r*.89f,0);
                    rod(p,q,1.31f,iron*br);
                    rod(p,q,.4f,bronze*br,.21f);
                    rod(q,seat(frame(sat(t+.014f)),0,0),.51f,umber*br,.05f);
                    if(j%28==0)pin(p,.95f,light*br);
                }
            }
            int cars=track<0?11:4;
            float direction=track<0?1.f:-1.f;
            float pitch=track<0?21.85f:19.6f;
            float first=track<0?.19f:.851f;
            for(int k=0;k<cars;k++){
                float start=first+direction*k*pitch/length;
                float body=pitch-1.44f;
                bool cab=k==cars-1;
                float lum=gain*(.91f+.13f*rnd(2342+k));
                // A chamfered section with a tapered observation nose.
                auto point=[&](float s,float y,float z){
                    Frame f=frame(start+direction*body*s/length);
                    float head=cab?smooth((s-.57f)/.44f):0;
                    float shoulder=1-.055f*powf(fabsf(2*s-1.f),8);
                    return seat(f,direction*y*shoulder*(1-.87f*head),z*(1-.49f*head)+.77f*head);
                };
                const float u[8]={-2.47f,2.47f,3.41f,3.41f,2.51f,-2.51f,-3.41f,-3.41f};
                const float h[8]={.66f,.66f,1.64f,5.18f,6.35f,6.35f,5.18f,1.64f};
                for(int j=0;j<20;j++){
                    float s=j/20.f,t=(j+1)/20.f;
                    for(int m=0;m<8;m++){
                        int l=(m+1)%8;
                        P a=point(s,u[m],h[m]),b=point(t,u[m],h[m]);
                        P c=point(t,u[l],h[l]),d=point(s,u[l],h[l]);
                        panel(a,b,c,d,[&](float x,float y){
                            float f=mix(s,t,x),bay=f*(cab?6:7);
                            int index=int(bay);
                            float window=rnd(k*8197u+index*77u);
                            float sun=.78f+.19f*cosf(PI*(2*f+1))+.24f*(m<5);
                            C colour=hull*sun;
                            if(m==2||m==6||m==4||m==0){
                                float pane=(m==2||m==6)?.19f:m==0?.14f:.28f;
                                if(y>pane-.09f&&y<1-pane+.09f){
                                    colour=charcoal;
                                    if(y>pane&&y<1-pane&&frac(bay)>.16f&&frac(bay)<.81f){
                                        colour=(window>.82f?frost:light)*(.73f+window*1.11f);
                                        if(window<.094f)colour=umber;
                                        if(frac(bay)<.24f)colour=wine;
                                    }
                                }else if(y<.09f||y>.91f)colour=warm*(sun*1.18f);
                                if(cab&&f>.655f){
                                    colour=hull*1.16f;
                                    if(f>.66f+.24f*fabsf(y-.5f)&&f<.83f&&y>.06f&&y<.94f)colour=charcoal;
                                }
                                if(!cab&&f>.86f&&f<.95f)colour=y>.38f&&y<.61f?warm:kiln;
                            }else colour=(m<4?bronze:lava)*(.57f+.48f*y);
                            if(f<.04f||(!cab&&f>.971f))colour=wine;
                            if(m==0&&y<.09f)colour=light;
                            return colour*lum;
                        });
                        if(m==2||m==5||m==7)
                            rod(a,b,.32f,(m==5?shell:lava)*lum,.18f);
                    }
                }
                for(int end:{0,1}){
                    P p=point(end,0,3.1f);
                    for(int m=0;m<8;m++){
                        int j=(m+1)%8;
                        panel(p,point(end,u[m],h[m]),point(end,u[j],h[j]),p,
                            [&](float,float){return (end&&cab?bronze:iron)*lum;});
                    }
                }
                if(!cab){
                    P a=point(1,0,3.05f),b=point(pitch/body,0,3.05f);
                    rod(a,b,3.86f,charcoal); rod(a,b,1.7f,kiln*lum,.19f);
                    pin(lerp(a,b,.55f),.6f,bronze*lum);
                }
                for(int s:{-1,1}){
                    if(k==0)pin(point(.045f,s*2.39f,6.14f),.98f,lava*(2.7f*lum));
                    if(cab){
                        pin(point(.854f,s*3.1f,1.7f),1.13f,light*(2.83f*lum));
                        pin(point(.854f,s*3.1f,5.6f),1.13f,light*(2.83f*lum));
                    }
                }
            }
        }
    }
    // Offset canopies hug the outer ribs. Their surfaces transmit the
    // already shaded lamp strips and apart from a few edges remain dark.
    void foil()const{
        int count=(style==1?84:style==0?67:style==2?78:style==3?63:41);
        for(int j=0;j<count;j++){
            float t=.086f+.828f*(j+.5f)/count;
            Frame a=frame(t);
            for(int k:{-1,1}){
                float f=.5f+.5f*sinf(13*t+seed*.35f+k*.82f);
                if(style==0&&fabsf(t-.51f)<.195f)continue;
                float val=f*(.4f+.6f*sin(PI*t))*(style>=4?.65f:1.f);
                if(val<.045f)continue;
                float x0=t-.367f/count,x1=t+.367f/count;
                float slope=(.045f+.033f*val)*k;
                auto canopy=[&](float s,float u){
                    Frame g=frame(s+slope*u);
                    float angle=(style==1?.18f:.32f)+u*(style==1?.59f:.95f)*val;
                    float rad=(.94f+.046f*sinf(t*31.f+float(seed))*u)*g.r;
                    return g.radial(k*rad,k*angle);
                };
                P p=canopy(x0,0),q=canopy(x1,0);
                for(int i=1;i<=7;i++){
                    float v=i/7.f;
                    P r=canopy(x1,v),s=canopy(x0,v);
                    float ref=pulse(8*sinf(7.9f*t+seed+v*.91f+.21f*k));
                    float intensity=(.17f+.51f*ref)*a.amp;
                    panel(p,q,r,s,[&](float x,float y){
                        C c=coal*.69f+wine*(.47f*val+.64f*sqr(x));
                        if(x<.096f||x>.95f)c+=bronze*.31f;
                        if(y<.135f&&i%3==0)c+=gold*.22f;
                        c+=shell*(.61f*ref*(.59f+.41f*x));
                        return c*a.amp;
                    },0,.46f+.29f*ref);
                    if(j%3==0)rod(p,s,.38f,bronze*intensity,.12f);
                    if(i==7){
                        rod(r,s,.52f,(j%8==0?shell:bronze)*intensity,.14f);
                        if(j%7==0&&style<3)pin(s,.77f,light*intensity);
                    }
                    p=s;q=r;
                }
            }
        }
    }

    void build()const{
        float lo=10000,hi=0;
        for(V p:points){lo=min(lo,p.y);hi=max(hi,p.y);}
        if((hi+212)*scale<bandY||(lo-212)*scale>bandY+SH)return;
        if(style<4)join();
        skin();
        vault();
        houses();
        foil();
        if(style==1)nighttrain();
    }
};
inline void streets(){
    Vein({{467,4128},{543,4153},{618,4181},{656,4194},{731,4220},{808,4243},{887,4262}},31,78,1,1.03f,0,84).build();
    Vein({{810,3493},{880,3532},{952,3568},{1025,3599},{1102,3625},{1179,3648}},29,73,-1,1.13f,1,85).build();
    Vein({{2815,1205},{2884,1247},{2950,1293},{2982,1320},{3009,1356},{3035,1396},{3064,1427},{3124,1489}},24,67,1,.78f,2,86).build();
    Vein({{3224,3587},{3234,3507},{3251,3429},{3271,3351},{3282,3272},{3290,3192}},28,84,-1,1.5f,3,87).build();
    Vein({{2017,826},{1961,814},{1903,805},{1845,803},{1788,809},{1731,822},{1674,834},{1617,845},{1562,865}},14,40,.73f,.93f,4,46).build();
    Vein({{1147,1197},{1091,1214},{1036,1232},{983,1255},{931,1281},{882,1311},{835,1346},{791,1384},{751,1425}},18,50,-1,.87f,4,47).build();
    Vein({{594,2501},{588,2559},{568,2614},{544,2667},{518,2719},{491,2770},{463,2821},{433,2871}},15,42,1,.84f,4,65).build();
    Vein({{1791,3107},{1737,3127},{1679,3137},{1622,3130},{1568,3108},{1524,3070},{1493,3020},{1475,2965},{1461,2909}},19,58,1,.89f,4,48).build();
    Vein({{2803,3752},{2778,3804},{2745,3853},{2704,3893},{2662,3934},{2616,3969},{2568,4001},{2515,4026},{2461,4045}},15,48,-1,.98f,4,40).build();
    Vein({{1805,4224},{1747,4231},{1689,4230},{1631,4224},{1574,4215},{1517,4203},{1461,4187},{1407,4166},{1358,4135}},11,36,1,.91f,4,81).build();
}
}
