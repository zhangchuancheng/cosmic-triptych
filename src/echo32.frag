#version 330 core
in vec2 power;
in float spread;
out vec2 pressure;
void main(){
    vec2 d=gl_PointCoord-vec2(.5);
    float rr=dot(d,d)*spread;
#ifdef PRINT
    // A fine directional highlight on resolved grains; soft backlit scattering.
    vec2 q=d*sqrt(spread);
    vec2 g=q-vec2(-.32,.37);
    float highlight=exp(-dot(g,g)*11.);
    float body=exp(-rr*rr*.80);
    float shade=exp(-rr*.65)*.25+body*(.588-.153*q.x+.17*q.y)+.345*highlight;
#else
    float shade=exp(-rr);
#endif
    pressure=power*shade;
}
