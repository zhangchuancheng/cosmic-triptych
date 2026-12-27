"""Echo | a pair of folded wavefronts sampled in orthographic camera space."""
from pathlib import Path
import numpy as np
from numpy import sin,cos,exp,sqrt,pi
import sys
work=Path(__file__).resolve().parents[1]/'work'
ang=.604
height=.063
src=.178
def project(u,v,sign):
    return sign*(u*cos(ang)-v*sin(ang)),height+sign*(u*sin(ang)+v*cos(ang))
def smooth(t):
    t=t.clip(0,1)
    return t*t*(3-2*t)
def fold(a,b,k):
    return (.6*sin(a*2.1+sin(b*2.6+k)+k)*cos(b*1.5+sin(a+k))+
            .285*sin(a*4.52+b*1.52+k)*cos(b*3.51-a*2.1+k)+
            .13*cos(a*7.93-b*2.2-k)*sin(b*7.55+a*3.11-k)+
            .07*sin(a*15.5+b*2.4+k)*cos(b*17.11-a*5.9+k)+
            .032*sin(a*33.3-b*14.1+k)*cos(b*40.55-a*10.1-k))
def wave(sign,n,seed,scale):
    rng=np.random.default_rng(seed)
    def R():return rng.random(n,dtype=np.float32)
    def G():return rng.standard_normal(n,dtype=np.float32)
    k=3.79 if sign>0 else 1.65
    # Different energies and radii for each of the large waves.
    rad=np.array([.072,.087,.110,.147,.202,.286,.412,.54,.73,.93],np.float32)
    ener=np.array([.1,.18,.44,1.36,.67,1.6,1.18,1.35,.56,.2],np.float32)
    j=rng.choice(len(rad),n,p=(rad*ener/np.sum(rad*ener)).astype('f'))
    ri=rad[j]
    t=R()*6.283-pi+.12
    front=(.5+.5*cos(t-1.04))
    thickness=.15+.85*front
    # The volume inside each crest is folded up into many secondary lamellae.
    r0=ri*(1+.097*sin(t*2-k)+.085*cos(t*3+ri*4.7+k)+.11*sin(t*1.0+.35))
    h=R()
    m=np.where(R()<.16,G()*1.8,(h-.54)*2)
    strand=np.floor(m*11)/11
    m+=.81*(strand-m)+G()*.003
    r=r0*(1.+m*.134)
    a=r*cos(t)
    b=r*sin(t)
    z=ri*(.15*cos(m*2)+.033*sin(m*5.+j*1.7)+.099*sin(t*3+ri*12+k))
    # Radial and azimuthal turbulence with the same coarse phase for neighbouring crests.
    f=fold(a*3.55,b*4.3,k)
    g=fold(a*5.55,b*5.55,k+1.82)
    r1=r*(1+.25*f+.093*g)
    theta=t + r*2.2 + .23*g + .19*f + .23*sin(7*r-1.2)
    u=src+r1*cos(theta)
    v=r1*sin(theta)*1.07
    u+=.040*sin(10*v+5*r+k)*smooth(r/.27)
    u+=.037*sin(v*14+3.6*r+k)*smooth(r/.27)
    z+=.12*r*(g+f)
    # Curled breakers and turbulent strands.
    xx=fold(u*14,v*14,k-.43)
    yy=fold(u*13,v*17,k+.55)
    ve=smooth((r-.07)/.32)
    u+=.029*(xx+.18*fold(u*85,v*72,k))*(.12+.88*ve)
    v+=.032*(yy+.18*fold(u*68,v*81,k))*(.12+.88*ve)
    v+=.026*ve*sin(28*u+2.8*sin(18*v+k)+k)
    # Spray is strongest along the outward-facing edges.
    spray=R()**5
    scatter=r*(.0018+.021*spray+.19*(R()**17))+.00036
    # Shear the periphery toward the other voice.
    u-=smooth((abs(v)-.08)/.42)*(.111+.08*ve)
    v+=.06*sin(14*u+5*v+k)*ve
    u+=G()*scatter
    v+=G()*scatter
    z+=G()*scatter*1.3
    light=(.52+.6*sin(3*t+9*r+k)**2)*(.6+front*.6)*(.8+.49*f+.17*g)
    light*=(1.44-.92*smooth(np.abs(m)))*(.35+.65*ener[j]**.6)
    # A caustic rolling rim at the break.
    light*=.76+1.8*exp(-((m-.1)/.165)**2)+.7*exp(-((m+.7)/.082)**2)
    w=G()
    radius=(.00031+ri*.00012)*exp(w*.422)*(1+1.65*R()**64)*scale
    light*=exp(.51*G())*(.62+.18*spray)*(.78+.3*xx+.23*g+.15*yy)
    gate=smooth((u+.139*np.tanh(6*v)+.159*smooth((abs(v)-.12)/.31)+.065*xx*smooth(r/.28)-.04)/(.057+.25*r))
    light*=gate*(1.-.32*smooth((r-.30)/.43))
    x,y=project(u,v,sign)
    keep=(abs(x)<.505)&(abs(y)<.76)&(R()<.08+.92*gate)&(light>.02)
    return np.column_stack((x[keep],y[keep],z[keep],radius[keep],light[keep])).astype('f')
def signal(sign,n,seed,scale):
    rng=np.random.default_rng(seed)
    def R():return rng.random(n,dtype=np.float32)
    def G():return rng.standard_normal(n,dtype=np.float32)
    t=R()*2-1
    i=np.floor((R()**.8)*9)
    w=R()
    r=(.047+.014*i+.001*i*i)
    phi=t*(1.51-.089*i)
    u=src-r*cos(phi)
    v=r*sin(phi)
    s=.00025+.00021*i
    u+=.012*sin(33*v+1.43*sign+7*r)*smooth(r/.17)+G()*s*(.22+5*w**5)
    v+=G()*s
    z=.2+.034*sin(v*80+36*r)+G()*s
    x,y=project(u,v,sign)
    radius=.000225*exp(G()*.51)*scale
    light=(1.1+.7*sin(34*v+12*r))*(1-t*t)**2*(.56+.05*i)*exp(.38*G())
    return np.column_stack((x,y,z,radius,light)).astype('f')
def points(sign,detail):
    rng=np.random.default_rng(112212+sign)
    s=detail**(-.29)
    p=[wave(sign,int(detail*360000),909+25*i+sign,s) for i in range(12)]
    p.append(signal(sign,int(detail*120000),441+sign,s))
    return np.concatenate(p,axis=0)
def mock():
    from PIL import Image
    w=960
    canvas=np.zeros((3*w//2,w,3))
    for sign in (1,-1):
        x,y,z,r,l=points(sign,.35).T
        print(sign,len(x),flush=True)
        i=((x+.5)*w).astype(int)
        j=((.75-y)*w).astype(int)
        ok=(i>=0)&(i<w)&(j>=0)&(j<1.5*w)
        val=np.bincount((j*w+i)[ok],(l*(r*w)**1.35)[ok],minlength=w*w*3//2).reshape(-1,w)
        col=[1.,.42,.09] if sign>0 else [.068,.55,1.]
        canvas+=val[:,:,None]*col
        u,v=project(src,0,sign)
        i,j=int((u+.5)*w),int((.75-v)*w)
        canvas[j-15:j+15,i-6:i+6,:]=5
    out=np.power(1-np.exp(-canvas*.45),.76)
    Image.fromarray(np.uint8(254*out)).resize((700,1050),Image.Resampling.LANCZOS).save(work/'echo_sketch.png')
if __name__=='__main__': mock()
