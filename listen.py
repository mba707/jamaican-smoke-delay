import tkinter as tk
from tkinter import filedialog, messagebox
import winsound
from prototype import *

bg,cream,gold="#1c2923","#f3e7c1","#f1b549"
app=tk.Tk()
app.title("Jamaican Smoke Delay | Listening bench")
app.configure(bg=bg,padx=24,pady=20)
def label(text,row,col,span=1,size=11):
    w=tk.Label(app,text=text,font=("Consolas",size,"bold"),fg=cream,bg=bg)
    w.grid(row=row,column=col,columnspan=span,pady=6)
    return w
label("J A M A I C A N   S M O K E",0,0,4,18)
source=label("Studio test beat",1,0,4)
x,sr=beat(),48000
controls={}
for i,(key,title,lo,hi,step) in enumerate([
    ("ms","High / ms",1,1000,1),("feedback","Feedback",0,1,.01),
    ("wet","Echo blend",0,1,.01),("spring","Spring",0,1,.01),
    ("hz","Filter / Hz   (0 off)",0,7500,10),("resonance","Resonance",-1,1,.01),
    ("gain","Filter / dB",-24,24,.5)]):
    label(title,i+2,0)
    w=tk.Scale(app,from_=lo,to=hi,resolution=step,orient="horizontal",length=230,
        highlightthickness=0,bg=bg,fg=cream,troughcolor="#101710",activebackground=gold)
    w.set(defaults[key])
    w.grid(row=i+2,column=1)
    controls[key]=w
pre=tk.IntVar(value=1)
tk.Checkbutton(app,text="Filter first (off = last)",variable=pre,bg=bg,fg=cream,
    selectcolor=bg,activebackground=bg,activeforeground=gold).grid(row=8,column=2,columnspan=2)
dial=tk.Canvas(app,width=196,height=215,bg=bg,highlightthickness=0)
dial.grid(row=2,column=2,columnspan=2,rowspan=6)
def draw(value):
    global smoke
    smoke=float(np.clip(value,0,1))
    dial.delete("all")
    dial.create_arc(25,20,171,166,start=225,extent=-270,style="arc",width=7,outline="#586353")
    dial.create_arc(25,20,171,166,start=225,extent=-270*smoke,style="arc",width=7,outline=gold)
    dial.create_oval(36,31,160,155,fill="#131914",outline=cream,width=2)
    a=np.deg2rad(225-270*smoke)
    dial.create_line(98,93,98+56*np.cos(a),93-56*np.sin(a),fill=gold,width=5)
    dial.create_text(98,178,text=f"SMOKE  {smoke:.0%}",fill=gold,font=("Consolas",15,"bold"))
    dial.create_text(98,202,text="Drag up or down",fill=cream)
def press(e):
    global anchor
    anchor=e.y,smoke
dial.bind("<Button-1>",press)
dial.bind("<B1-Motion>",lambda e:draw(anchor[1]+(anchor[0]-e.y)/150))
dial.bind("<MouseWheel>",lambda e:draw(smoke+.05*np.sign(e.delta)))
draw(0)
def stop():
    winsound.PlaySound(None,0)
def load():
    global x,sr
    path=filedialog.askopenfilename(filetypes=[("Audio","*.wav *.flac *.aiff")])
    if not path:return
    with sf.SoundFile(path) as f:
        if not 32000<=f.samplerate<=192000 or f.channels>2:
            return messagebox.showerror("Format","Use mono or stereo, 32 to 192 kHz.")
        sr=f.samplerate
        data=f.read(20*sr,always_2d=True)
    if data.shape[1]==1:data=np.repeat(data,2,axis=1)
    x=np.pad(data,((0,5*sr),(0,0)))
    source.config(text=Path(path).name[:42]+" | first 20 s max + 5 s tail")
def play(dry=False):
    stop()
    y=x if dry else render(x,sr,pre=pre.get(),smoke=smoke,**{k:w.get() for k,w in controls.items()})
    path=root/"builds"/"listen.wav"
    sf.write(path,y*(.38/max(1,abs(y).max())),sr,subtype="PCM_16")
    winsound.PlaySound(str(path),winsound.SND_FILENAME|winsound.SND_ASYNC)
for i,(title,cmd) in enumerate([("Load audio",load),("Dry",lambda:play(True)),("Render + play",play),("Stop",stop)]):
    tk.Button(app,text=title,command=cmd,bg=gold if i==2 else cream,padx=10,pady=6).grid(row=9,column=i,pady=14)
label("Changes apply on Render + play. Start with monitor volume low.",10,0,4,10)
app.protocol("WM_DELETE_WINDOW",lambda:(stop(),app.destroy()))
app.mainloop()
