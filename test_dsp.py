from prototype import *
def db(a): return 20*np.log10(np.maximum(abs(a),1e-12))
x=np.zeros((48000*6,2))
x[24000,0]=.25
for kw in [dict(wet=0,spring=1),dict(wet=0,spring=0,hz=500,resonance=0,gain=0)]:
    y=render(x,**kw)[24000:,0]*4
    d=db(np.sqrt(np.cumsum(y[::-1].astype(float)**2)[::-1]))
    print('energy',d[0],'decay',[(d<d[0]-k).argmax()/48000 for k in [5,25,45]])
    a=db(np.fft.rfft(y[:48000]))
    print('peak',a.argmax(),a.max())
    if kw['spring']:
        assert abs((d<d[0]-45).argmax()/48000-2.406)<.15
        assert abs(d[0])<1
    else:
        assert abs(int(a.argmax())-501)<3 and abs(a.max()-23.36)<.5
for f in [.5,.85,.9,1]:
    y=render(x,wet=1,ms=160,spring=0,feedback=f)
    assert abs(y).max()<2
    z=y[24000:,0]
    assert abs(abs(z[:12000]).argmax()/48-161.1)<.5
    print(f,abs(z[:12000]).argmax()/48,db(np.linalg.norm(z.reshape(-1,4800),axis=1)[:10]/.25).round(1),db(np.sqrt(np.mean(z[-48000:]**2))))
for rate in [32000,44100,48000,96000,192000]:
    for smoke in [0,.5,1]:
        y=render(x[:rate],rate,feedback=1,smoke=smoke,hz=500,pre=0,ms=1)
        assert 0<abs(y).max()<30

