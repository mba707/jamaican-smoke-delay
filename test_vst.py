import sys
import numpy as np
from pedalboard import load_plugin
path=sys.argv[1] if len(sys.argv)>1 else r'builds\release\JamaicanSmokeDelay.vst3'
v=load_plugin(path)
def setparams(**params):
    for k,val in params.items():
        v.parameters[k].raw_value=val
def state(v):
    return [round(a.raw_value,5) for a in v.parameters.values()]
assert len(state(v))==28
assert v.parameters["echo_blend"].raw_value==1
setparams(high_ms=159/999,echo_blend=1,spring=0,feedback=.5)
x=np.zeros((2,96000),np.float32)
x[0,0]=.25
y=v.process(x,48000,buffer_size=127)
print('peak ms',abs(y[0]).argmax()/48, 'max',abs(y).max())
assert 159<abs(y[0]).argmax()/48<163
setparams(smoke=.73,spring=.4,cutoff_hz=.25,filter_first=0)
w=load_plugin(path)
w.raw_state=v.raw_state
print('restored',state(w))
assert state(w)==state(v)
for sr in (32000,44100,48000,96000,192000):
    y=w.process(x,sr,buffer_size=512)
    print(sr,abs(y).max())
    assert np.isfinite(y).all() and 0<abs(y).max()<=1
setparams(bypass=1)
assert np.array_equal(v.process(x,48000),x)
print('pass')


