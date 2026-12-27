"""Generate a synthetic, anisotropic ridge field from two cores and two delta points."""
import numpy as np
from pathlib import Path
from PIL import Image
base=Path(__file__).resolve().parent.parent
def gen(n=700):
    h,w=3*n//2,n
    R=np.random.default_rng(267)
    v,u=np.mgrid[:h,:w].astype(np.float32)
    X,Y=(u-w*.5)*2/w,(v-h*.450)*2/w
    x=.956*X+.296*Y
    y=.956*Y-.296*X
    r=np.hypot(x/.914,y/1.25)
    x+=.13*y*y+.032*np.sin(y*6+2*x)+.016*np.sin(10*x+4*y)
    y+=.055*np.sin(4*x+2*y)+.06*x**2+.018*np.sin(11*x-8*y)
    angle=lambda a,b:np.arctan2(y-b,x-a)
    theta=(angle(.08,-.32)+angle(-.115,.21)-angle(-.57,.44)-angle(.58,.565))*.5
    theta+=x*(.50+.24*np.sin(3.4*y+1.55))/(1+np.exp(7*(y-.62))) - x*.30*np.clip(3*y-2,0,1)
    theta+=.296+.060*np.sin(12*x+9*y)+.052*np.sin(17*x-5*y)+.04*np.sin(21*y+14*x)
    t1,t2=np.cos(theta),np.sin(theta)
    rnd=R.normal(0,1,(h,w)).astype(np.float32)
    def ids(a,b):
        return np.rint(np.clip(v+b,0,h-1)).astype(np.int32)*w+np.rint(np.clip(u+a,0,w-1)).astype(np.int32)
    y0=.97+.055*np.sin(6*x+5*y)+.05*np.cos(y*9-x*4)
    a=t1*y0*n/400;b=t2*y0*n/400
    near=[ids(a*j,b*j) for j in (-5,-2,2,5)]
    far=[ids(a*j-k*b,b*j+k*a) for j in (-2,0,2) for k in (-5,5)]
    inner=[ids(a*j-k*b,b*j+k*a) for j in (-2,0,2) for k in (-1.25,1.25)]
    for i in range(38):
        rnd=(rnd*3+np.roll(rnd,-1,axis=1)+np.roll(rnd,1,axis=1)+np.roll(rnd,-1,axis=0)+np.roll(rnd,1,axis=0))/7
        f=rnd.ravel()
        rnd=np.tanh(.68*rnd+.95*sum(f[j] for j in near)/4+
                    .72*sum(f[j] for j in inner)/6-1.17*sum(f[j] for j in far)/6)
    for i in range(10):
        rnd=(rnd*2+np.roll(rnd,-1,axis=1)+np.roll(rnd,1,axis=1)+np.roll(rnd,-1,axis=0)+np.roll(rnd,1,axis=0))/6
    return rnd,r
if __name__=='__main__':
    f,r=gen()
    f.astype(np.float32).tofile(base/"work"/"cityfield.f32")
    Image.fromarray(((f*.5+.5)*np.clip((1-r)*8,0,1)*255).astype(np.uint8)).save(base/'work'/'cityflow.png')


