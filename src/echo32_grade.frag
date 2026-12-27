#version 330 core
uniform sampler2D field;
uniform float phase;
#ifdef PRINT
uniform vec2 offsetPx;
uniform vec2 sampleSpan;
uniform float edge;
uniform sampler2D humanMap;
uniform sampler2D mineralMap;
uniform sampler2D titleMap;
uniform vec4 humanRect, mineralRect, titleRect;
vec4 part(sampler2D img,vec4 rect,vec2 px){
    vec2 f=(px-rect.xy)/rect.zw;
    if(any(lessThanEqual(f,vec2(0)))||any(greaterThanEqual(f,vec2(1))))return vec4(0);
    return textureLod(img,f,0.);
}
const float sharpness=3.89;
const float scalePower=1.;
#else
uniform sampler2D art;
const float sharpness=1.;
const float scalePower=.5;
#endif
in vec2 uv;
out vec4 result;
vec2 samplePoint;
vec2 at(float lod){return textureLod(field,samplePoint,lod).rg*scalePower;}
vec3 color(vec2 v){
    vec3 rgb=vec3(.056,.455,1.01)*v.x+vec3(1.02,.344,.062)*v.y;
    rgb+=vec3(.056,.075,.06)*min(v.x,v.y);
    return 1.-exp(-rgb);
}
// In the curved visor the incoming gold field compresses into a family of
// arcs. They are small, local highlights on the glass, locked to its normal.
vec3 visor(vec2 px,float t){
    vec2 d=px-vec2(11377.34,24081.75);
    vec2 q=vec2(dot(d,vec2(.422618,.906308))/232.,dot(d,vec2(.906308,-.422618))/149.);
    float mask=1.-smoothstep(.64,.967,dot(q,q));
    if(mask<=0.)return vec3(0);
    float y=q.x, x=q.y;
    float a=2.7*y-.6*x+.88*x*x+.33*y*y;
    float wave=cos(13.3*a-8.*t+1.4*sin(t)-.7*sin(2.*t));
    float flare=pow(max(0.,wave),3.)+.29*pow(max(0.,cos(13.3*a-8.*t-1.52)),5.);
    float rim=exp(-5.*(y+.27)*(y+.27)-2.5*(x-.19)*(x-.19));
    float blue=exp(-17.*(y-.4)*(y-.4)-3.*x*x);
    return mask*(vec3(1.,.565,.157)*rim*(.06+.32*flare)*(.77+.23*sin(2.*t))+
        vec3(.037,.24,.49)*blue*(.36+.26*cos(5.*y-2.*t)));
}
void main(){
#ifdef PRINT
    vec2 flatPx=offsetPx+gl_FragCoord.xy;
    vec2 coord=flatPx/vec2(32000.,48000.);
    vec4 layer=part(humanMap,humanRect,flatPx)+part(mineralMap,mineralRect,flatPx)+part(titleMap,titleRect,flatPx);
    samplePoint=(gl_FragCoord.xy+edge)/sampleSpan;
#else
    vec2 coord=uv;
    vec2 flatPx=coord*vec2(32000.,48000.);
    vec4 layer=texture(art,uv);
    samplePoint=uv;
#endif
    vec2 pos=(coord-.5)*vec2(1.,1.5);
    float t=phase*6.28318530718;
    vec2 bands=(at(0.)+.066*at(.94+.40*sharpness)+.10*at(1.37+sharpness))*.506;
    vec2 nearGlow=(.53*at(2.6+sharpness)+.47*at(3.7+sharpness))*.445;
    vec2 farGlow=(.54*at(5.+sharpness)+.46*at(min(10.,6.65+sharpness)))*.36;
    float overlap=sqrt(max(0.,nearGlow.x*nearGlow.y));
    vec3 c=color(bands)+.229*color(nearGlow)+.171*color(farGlow);
    c+=.16*(1.-exp(-overlap*1.5))*vec3(.95,.945,1.);
    c*=1.-.52*pow(dot(pos,pos),1.65);
    c*=1.-.962*smoothstep(.773,.964,coord.y);
    c=min(c,vec3(.675))+.325*(1.-exp(-max(c-.675,vec3(0.))/.325));
    c+=vec3(.0065,.009,.019);
    if(layer.a>.001 && coord.y<.78){
        vec2 reflected=at(5.85+sharpness);
        vec3 bounce=vec3(.05,.48,1.)*reflected.r+vec3(1.,.48,.09)*reflected.g;
        layer.rgb=layer.rgb*(1.+.033*sin(2.*t+coord.x*7.))+.064*(1.-exp(-bounce));
        if(coord.x<.5){
            layer.rgb+=visor(flatPx,t)*(1.-layer.rgb);
        }else{
            vec2 q=(flatPx-vec2(20530.,18810.))/1150.;
            float back=exp(-2.*(q.x+.71)*(q.x+.71)-1.6*(q.y-.34)*(q.y-.34));
            float val=layer.g;
            float pulse=.55+.45*cos(2.*t+1.1*q.x-.6*q.y);
            float spec=pow(max(0.,cos(4.3*q.x+6.4*q.y-2.*t)),7.);
            layer.rgb+=vec3(.18,.51,1.)*back*pulse*val*.49;
            layer.rgb+=vec3(.88,.67,.38)*(.195*spec*smoothstep(.36,.89,val));
        }
    }
    result=vec4(mix(c,layer.rgb,layer.a),1.);
}
