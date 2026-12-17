"""Exercise the actual VST3 editor with an invisible Win32 parent."""
import ctypes as c,uuid,sys
from pathlib import Path
from PIL import Image
P,I,D=c.c_void_p,c.c_int,c.c_double
def fn(lib,name,r,*args):
    f=getattr(lib,name);f.restype=r;f.argtypes=args;return f
def call(obj,n,r=I,*args):
    ptr=c.cast(obj,c.POINTER(c.POINTER(P)))[0][n]
    return c.CFUNCTYPE(r,P,*[a for a,b in args])(ptr)(obj,*[b for a,b in args])
def uid(s):return uuid.UUID(s).bytes_le
u,g=c.windll.user32,c.windll.gdi32
v=c.CDLL(str(Path(sys.argv[1] if len(sys.argv)>1 else 'builds/release/JamaicanSmokeDelay.vst3').resolve()))
assert v.InitDll()
factory=fn(v,'GetPluginFactory',P)()
e=P()
assert not call(factory,6,I,(P,uid('8B3ACE41-F138-416B-985D-A6F793D126CF')),(P,uid('DCD7BBE3-7742-448D-A874-AACC979C759E')),(P,c.byref(e)))
assert not call(e,3,I,(P,None))
view=call(e,17,P,(P,b'editor'))
assert view
host=fn(u,'CreateWindowExW',P,I,c.c_wchar_p,c.c_wchar_p,I,I,I,I,I,P,P,P,P)(0,'STATIC','Test',0,0,0,960,640,None,None,None,None)
assert host and not call(view,4,I,(P,host),(P,b'HWND'))
w=fn(u,'GetWindow',P,P,I)(host,5)
assert w
send=fn(u,'SendMessageW',P,P,I,P,P)
dc=fn(u,'GetDC',P,P)(None)
mem=fn(g,'CreateCompatibleDC',P,P)(dc)
bmp=fn(g,'CreateCompatibleBitmap',P,P,I,I)(dc,940,594)
select=fn(g,'SelectObject',P,P,P)
old=select(mem,bmp)
send(w,792,mem,4)
select(mem,old)
buf=c.create_string_buffer(940*594*4)
assert fn(g,'GetBitmapBits',I,P,I,P)(bmp,len(buf),buf)
Image.frombytes('RGB',(940,594),buf.raw,'raw','BGRX').save('builds/editor.png')
# Feed a stereo constant through a dry path to check the RMS and peak display.
import numpy as np
audio=P()
assert not call(e,0,I,(P,uid("42043F99-B7DA-453C-A569-E79D9AAEC33D")),(P,c.byref(audio)))
class Bus(c.Structure):
    _fields_=[("channels",I),("silence",c.c_uint64),("data",P)]
class Data(c.Structure):
    _fields_=[("mode",I),("size",I),("samples",I),("ins",I),("outs",I),("input",P),("output",P),("rest",P*5)]
a=np.full((2,48000),.125,np.float32)
b=np.zeros_like(a)
ip=(P*2)(*[z.ctypes.data for z in a])
op=(P*2)(*[z.ctypes.data for z in b])
ib=Bus(2,0,c.addressof(ip))
ob=Bus(2,0,c.addressof(op))
data=Data(0,0,48000,1,1,c.addressof(ib),c.addressof(ob))
for i in [2,7]:assert not call(e,15,I,(I,i),(D,0))
assert not call(audio,9,I,(P,c.byref(data)))
assert np.allclose(b,a)
send(w,275,1,0)
select(mem,bmp)
send(w,792,mem,4)
select(mem,old)
assert g.GetBitmapBits(bmp,len(buf),buf)
image=Image.frombytes('RGB',(940,594),buf.raw,'raw','BGRX')
image.save('builds/meter-test.png')
assert image.getpixel((548,333))[0]<210

def val(n):return call(e,14,D,(I,n))
def click(x,y,dy=0):
    send(w,513,1,x+(y<<16))
    send(w,512,1,x+((y+dy)<<16))
    send(w,514,0,x+((y+dy)<<16))
click(645,27)
select(mem,bmp)
send(w,792,mem,4)
select(mem,old)
assert g.GetBitmapBits(bmp,len(buf),buf)
Image.frombytes("RGB",(940,594),buf.raw,"raw","BGRX").save("builds/filter.png")
click(130,296)
assert val(13)==1
click(300,296)
assert val(14)==0
click(130,404,-90)
assert abs(val(18)-.5)<.001
click(645,27)
click(799,137,-90)
print('smoke',val(8))
assert abs(val(8)-.5)<.001
click(524,513)
assert val(1)==0
click(110,139)
assert val(6)==0
click(775,471)
assert val(10)==1
click(819,514)
assert val(12)==1
click(713,514)
assert abs(val(11)-.6)<.001
class Context(c.Structure):
    _fields_=[("state",I),("rate",D),("padding",D*7),("tempo",D),("other",D*10)]
ctx=Context(1024,48000)
data.rest[4]=c.addressof(ctx)
component=P()
assert not call(e,0,I,(P,uid("E831FF31-F2D5-4301-928E-BBEE25697802")),(P,c.byref(component)))
def setp(i,v):assert not call(e,15,I,(I,i),(D,v))
setp(2,1)
setp(8,0)
for bpm,n,f in [(120,2,0),(120,2,1),(120,2,2),(73.5,1,1),(90,4,1),(60,5,1)]:
    ctx.tempo=bpm
    setp(11,n/5)
    setp(12,f/2)
    assert not call(component,11,I,(I,1))
    ms=7500*2**n*[1,1.5,2/3][f]/bpm
    blocks=[]
    a.fill(0)
    a[0,0]=.1
    for _ in range(int(ms/1000)+1):
        assert not call(audio,9,I,(P,c.byref(data)))
        blocks.append(b[0].copy())
        a.fill(0)
    peak=abs(np.concatenate(blocks)).argmax()/48
    print(bpm,n,f,'expected',round(ms,2),'measured',round(peak,2))
    assert abs(peak-ms)<.6
    assert not call(component,11,I,(I,0))
call(component,2)
call(audio,2)
assert not call(view,5)
call(view,2)
call(e,4)
call(e,2)
call(factory,2)
assert v.ExitDll()
print('Editor OK')



