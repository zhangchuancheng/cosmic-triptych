#pragma once
// The distance between successive cut-back galleries decreases toward the
// centre of a furrow. Geometry is defined by iso-values, independent of the
// local raster band, and only small lighting details use Cartesian coordinates.
namespace sunken {
inline float peak(float x,float sharp){return sat(1.f-fabsf(x)*sharp);}
inline float streetlight(float u,float z,int tier,float strength) {
    // Each architectural bay occupies a stretch of wall. Curved service lines
    // and rows of light share the same landing but have independent spacing.
    float bay=u*(.068f+.012f*tier)+331.3f+tier*13.34f;
    int b=int(bay);
    float f=bay-b;
    unsigned key=unsigned(b)*79187u+unsigned(tier)*63541u;
    unsigned pattern=hash32(key);
    float office=.46f+((pattern>>7)&31)*.031f;
    int n=5+int(pattern&3);
    float p=f*n;
    int column=int(p);
    float q=p-column;
    float edge=min(f,1.f-f);
    float result=0;
    // Sharp leading lip, deep recessed shop windows, followed by a lower
    // parapet partly obscured by the ceiling of the next terrace.
    if(z<.22f){
        float parapet=peak(z-.128f,12.2f);
        float arch=peak(z-.038f,28.f);
        result+=parapet*(edge<.028f?2.f:13.f*office)+arch*6.f;
        if(edge<.04f)result+=peak(z-.133f,8.8f)*34.f;
    }else if(z<.815f){
        float slot=peak(q-.5f,2.4f);
        float recess=sat((.5f-fabsf(q-.5f))*10.f);
        float row=peak(z-.392f,6.75f)+.72f*peak(z-.665f,7.25f);
        result+=(.4f+recess)*office;
        if(edge<.037f)result+=4.7f*office;
        if(row>.04f&&slot>.04f){
            unsigned i=column+(z>.537f?n:0);
            float emission=((pattern>>(i+7))&3)==3?45.f:1.85f;
            if(i==3&&((pattern>>25)&7)==3)emission=75.f;
            result+=emission*row*sat(slot*2.8f)*office;
        }
    }else{
        // Isolated trains. Empty dark stretches between passing cars.
        float route=peak(z-.889f,10.f);
        if((pattern&31)<6){
            float head=peak(f-.194f,27.5f);
            result+=route*(head*72.f+sat((.87f-f)*1.55f)*sat((f-.16f)*38.f)*26.f);
        }else result+=route*(edge<.051f?10.f:2.3f);
    }
    return result*strength;
}
}
inline C undercity(float x,float y,float t,float dx,float dy,float alpha,C street) {
    using sunken::peak;
    const float s=-t;
    if(s>=.961f)return street*(1.f-.96f*alpha);
    // Orientations are blended near a diagonal tangent to keep the galleries
    // closed as they bend around a hairpin turn.
    float a=.956f*dx+.296f*dy,b=.956f*dy-.296f*dx;
    float m=fabsf(a)+fabsf(b);
    float u=.956f*x+.296f*y+1800.f,v=.956f*y-.296f*x+1700.f;
    float blend=smooth((fabsf(b)-.33f*m)/(.34f*m+.0005f));
    float facing=.47f+.53f*sat(.54f+(dx*.43f+dy*.65f)/(m+.0008f));
    if(s<.707f){
        float influence=smooth((s-.37f)*6.4f)*alpha;
        float lip=peak(s-.563f,54.f)+.75f*peak(s-.583f,71.f);
        float lamp=peak(s-.505f,45.f)+peak(s-.632f,56.f);
        float tics=0;
        if(lamp>0){
            int i=int(u*.49f),j=int(v*.49f);
            tics=mix(j%7==0?1.f:.08f,i%7==0?1.f:.08f,blend);
        }
        return street*(1.f-.18f*influence)+C{27,4.1f,2.8f}*((lip+lamp*tics)*facing*influence);
    }
    float d=1.58f*(s-.707f)/(1.049f-s);
    int tier=int(d);float z=d-tier;
    float fade=smooth((s-.707f)*11.5f);
    float remain=1.f-smooth((s-.903f)*17.24f);
    float envelope=smooth(m*51.f);
    float mask=alpha*remain*envelope;
    float trans=1.f-alpha*(.18f+.78f*fade);
    float occlusion=1.f/(1.f+.41f*d+.10f*d*d);
    float light=0;
    if(blend>.001f)light+=sunken::streetlight(u,z,tier,blend);
    if(blend<.999f)light+=sunken::streetlight(v+312.7f,z,tier,1.f-blend);
    float lip=peak(z-.122f,14.f);
    float wall=light+lip*3.5f+1.55f*(1.f-z);
    C emission=C{1.f,.14f,.061f}*wall+C{0,.082f,.076f}*max(light-21.f,0.f);
    return street*trans+emission*(mask*occlusion*facing*6.1f);
}

