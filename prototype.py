from pathlib import Path
import ctypes as ct
import numpy as np
import soundfile as sf
root=Path(__file__).resolve().parent
lib=ct.CDLL(str(root/"builds/Dub.dll"))
lib.createDub.restype=ct.c_void_p
lib.freeDub.argtypes=[ct.c_void_p]
lib.processDub.argtypes=[ct.c_void_p]*3+[ct.c_int,ct.c_double,ct.c_void_p]
defaults=dict(ms=320,feedback=.78,wet=.43,hz=0,resonance=-.6,gain=-6,pre=1,spring=.24,smoke=0)
def render(x,sr=48000,**kw):
    if kw.keys()-defaults.keys(): raise ValueError(kw.keys())
    if not 32000<=sr<=192000: raise ValueError("Use 32 to 192 kHz")
    x=np.ascontiguousarray(x,dtype=np.float32)
    assert x.ndim==2 and x.shape[1]==2
    y=np.zeros_like(x)
    p=np.array(list((defaults|kw).values()),dtype=np.float64)
    d=lib.createDub()
    if not d: raise MemoryError
    try:
        lib.processDub(d,x.ctypes.data,y.ctypes.data,len(x),sr,p.ctypes.data)
    finally: lib.freeDub(d)
    assert np.isfinite(y).all()
    return y

def beat():
    rng=np.random.default_rng(8)
    x=np.zeros((48000*10,2))
    t=np.arange(24000)/48000
    for i in range(8):
        j=i*34560
        noise=rng.normal(size=len(t))
        if i in (0,4,6):
            a=.45*np.sin(2*np.pi*(51*t-2*np.exp(-t*42)))*np.exp(-12*t)
        elif i in (2,7):
            a=(.19*noise+.24*np.sin(2*np.pi*190*t))*np.exp(-24*t)
        else:
            a=sum(.09*np.sin(2*np.pi*f*t) for f in [294,349,440,523,698])*np.exp(-18*t)
        x[j:j+len(t)]+=a[:,None]
        j+=17280
        x[j:j+len(t)]+=(.038*np.diff(noise,prepend=0)*np.exp(-65*t))[:,None]*[.6,1]
    return x

if __name__=="__main__":
    folder=root/"preview"
    folder.mkdir(exist_ok=True)
    x=beat()
    for name,y in [('dry',x)]+[('smoke'+str(s),render(x,smoke=s/100)) for s in [0,50,100]]:
        sf.write(folder/(name+'.wav'),y*.75,48000,subtype='PCM_24')
        print(name,abs(y).max())
