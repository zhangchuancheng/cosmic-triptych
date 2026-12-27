#version 330 core
in vec3 xyz; // travel coordinate, launch angle, scatter
in vec2 rl;
uniform float phase;
uniform float side;
uniform float W;
const float TAU=6.28318530718;
#ifdef STORE
out vec4 packedPoint;
#else
out vec2 power;
out float spread;
#endif
const vec2 axis=vec2(cos(.604),sin(.604));
const vec2 ortho=vec2(-axis.y,axis.x);
float reach(float s){ return .038+s*(.020+s*(.0009+.00019*s)); }
void main(){
    float amber=.5+side*.5;
    float t=TAU*phase;
    float k=mix(1.65,3.79,amber);
    float j=xyz.x;
    float a=xyz.y;
    float dust=xyz.z;
    float d=reach(j);
    vec2 n=vec2(-cos(a),sin(a));
    vec2 tangent=vec2(n.y,-n.x);
    // A single, closed 360-degree front per voice. Travelling compression
    // carries a crest across the cloud. Its folds increase with distance.
    float fan=.5+.5*n.x;
    float rough=smoothstep(.038,.356,d*(.62+1.25*fan));
    float advance=8.*phase-.52*amber+.22*sin(2.*t-k*.41)+.115*sin(t+k);
    float delays=sin(3.*a+4.5*d+k+.62*sin(t-4.*d))+.58*sin(6.*a-8.*d+k+.63*cos(t));
    float arg=TAU*(j-advance-(.055+.135*rough)*delays);
    float ca=cos(arg);
    float sa=sin(arg);
    float ripple=sin(2.*a+5.*d+k+.34*sin(t));
    float rise=sin(3.*a-8.*d-k+.31*cos(t+k));
    float roll=sin(6.*a+14.*d+rise+.37*cos(2.*t-k));
    float compression=.80-.135*rough+.075*ripple;
    float pos=j-compression*(sa+.060*sin(2.*arg))/TAU;
    // Shear successive lamellae within each crest, keeping a veil of spray.
    float ripples=sin(11.*a+1.72*j+1.4*sin(3.*a+t)-t);
    float stratum=dust-.048*sin(16.*dust+1.72*rise+.8*ripples);
    pos+=stratum*(.044+.165*rough)+.011*ripples;
    pos+=.0064*sin(38.*a-1.91*j+1.2*roll+2.*t);
    float r=reach(pos);
    float elastic=.020+.112*rough;
    r*=1.+elastic*(ripple+.84*rise+.43*roll+.65*n.y);
    float front=smoothstep(.012,.15,d);
    vec2 q=r*(n+tangent*(.010+.074*rough)*sin(3.*a+4.*r+k+.34*cos(t)));
    q.y*=1.04;
    // Nested eddies bend the same material sheet from the source outwards.
    float u=q.x,v=q.y;
    float spin=sin(8.*u+7.*v+k+.36*sin(t));
    float c1=sin(16.*v+4.4*r+k+1.3*spin+.34*sin(2.*t+k));
    float c2=sin(15.*u-6.*v-k+.8*c1+.25*cos(2.*t));
    float z=r*(.13*c1+.087*roll+.142*rise+.06*dust);
    q+=vec2(c1,c2)*(.0026*front+.034*rough);
    float twist=sin(30.*q.x+14.*q.y+k+1.34*c1+.37*cos(t+side));
    float sheet=sin(38.*q.y-19.*q.x+1.12*c2+k+.46*sin(t));
    q+=(.0014*front+.014*rough)*vec2(sheet,twist);
    q+=(.00047+.0042*rough)*vec2(sin(85.*q.x+49.*q.y+sheet*2.+k+.72*sin(t)),
                                 cos(69.*q.y-70.*q.x+twist*2.+.5*sin(t)));
    // Let small vortices form below the scale of the large breakers.
    float helix=sin(108.*q.y-162.*q.x+k+.88*sheet+.6*sin(2.*t+rise));
    float curl=cos(127.*q.x+103.*q.y+k+.7*twist+.6*cos(t+sheet));
    q+=(.00014+.0021*rough)*vec2(helix,curl);
    q+=(.000043+.00056*rough)*vec2(sin(403.*q.x+171.*q.y+curl+.4*sin(2.*t)),
                                        cos(331.*q.y-197.*q.x+helix+.52*cos(3.*t)));
    q+=.0014*dust*rough*tangent;
    q.x+=side*(.27+.072*cos(2.*t+9.*r))*q.y*exp(-q.y*q.y*51.)*smoothstep(.026,.174,r);
    q.x-=.076*smoothstep(.12,.5,abs(q.y));
    // Attenuation at the *other* source, not an aperture around this one.
    float behind=-q.x-.125*tanh(4.4*q.y)+.05*smoothstep(.10,.48,abs(q.y));
    float gate=1.-smoothstep(.136,.280,behind+.043*sheet*rough);
    float inner=smoothstep(.042,.078,d);
    float falloff=1.-.85*smoothstep(.49,1.05,d);
    float weight=.135+1.97*pow(max(0.,1.-fan),3.1);
    float line=.5+.5*ca;
    float envelope=.52+.27*sin(4.*a+2.93*j+k)+.21*sin(2.*a-1.68*j+side);
    float energy=(.058+.038*rough+line*line*(.32+.68*envelope))*(.885+.19*roll+.17*c1+.14*twist);
    float sentence=.78+.32*cos(2.*t-.95*j-.94*amber+.48*rise)+.11*cos(t-j*.43+k);
    float e=rl.y*energy*sentence*gate*falloff*inner;
    e*=mix(weight,1.,smoothstep(.074,.36,d))*(1.11+1.04*rough);
    e*=1.+.25*rough*sin(2.*a+5.*r+k+.7*cos(t));
    e*=.991+.085*ripples+.062*helix+.075*curl;
    float glint=max(0.,sin(680.*z+37.*a+3.*t));
    e*=.972+.21*glint*glint*glint*glint;
    float radius=rl.x*W*(1.+.063*sin(3.*t+z*87.)+.065*ca);
    vec2 p=vec2(0,.063)+side*(axis*(.178+q.x)+ortho*q.y);
    // Conserve projected illumination as the pixel pitch changes.
    e*=pow(W/2160.,.38);
#ifdef STORE
    packedPoint=vec4(vec2(p.x+.5,.75-p.y)*W,radius,side*e);
    gl_Position=vec4(0.,0.,0.,1.);
#else
    gl_Position=vec4(2.*p.x,-p.y/.75,.3*z,1.);
    float sigma=clamp(sqrt(.121+radius*radius*.249),.38,3.45);
    gl_PointSize=ceil(sigma*5.4);
    spread=gl_PointSize*gl_PointSize/(2.*sigma*sigma);
    float flux=pow(radius,1.62)*e/(sigma*sigma);
    power=vec2(1.-amber,amber)*flux;
#endif
}
