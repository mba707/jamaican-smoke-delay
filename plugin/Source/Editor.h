#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

namespace Panel {
constexpr int W=940,H=594;
using Color=COLORREF;
constexpr Color ink=RGB(18,22,19),ivory=RGB(250,232,184),gold=RGB(246,180,67),
    red=RGB(244,94,59),mint=RGB(145,210,160),grey=RGB(171,182,152);
struct Dial {int id,x,y,r;const char* name;Color accent;};
constexpr Dial knobs[]={
    {3,254,137,38,"CUTOFF",mint},{4,416,137,38,"EMPHASIS",mint},
    {5,578,137,38,"TRIM",mint},{8,799,137,48,"SMOKE",gold},
    {0,157,335,50,"HIGH",gold},{1,318,335,50,"FEEDBACK",red},
    {2,808,335,50,"ECHO BLEND",gold},{7,317,515,38,"SPRING",mint}
};
struct Button{int id,x,y,w;};
constexpr Button buttons[]={{9,841,27,106},{6,110,139,102},{10,157,513,124},{11,524,513,156}};
struct Paint{
    HDC dc;
    void rect(int x,int y,int w,int h,Color c){
        RECT r{2*x,2*y,2*(x+w),2*(y+h)};
        SetDCBrushColor(dc,c);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void disc(int x,int y,int r,Color c){
        SetDCBrushColor(dc,c);Ellipse(dc,(x-r)*2,(y-r)*2,(x+r)*2,(y+r)*2);
    }
    void line(double x,double y,double a,double b,int width,Color c){
        auto pen=CreatePen(PS_SOLID,2*width,c);auto old=SelectObject(dc,pen);
        MoveToEx(dc,lround(2*x),lround(2*y),nullptr);LineTo(dc,lround(2*a),lround(2*b));
        SelectObject(dc,old);DeleteObject(pen);
    }
    void text(int x,int y,const char* s,int size,Color c,const char* family="Segoe UI",int weight=700){
        auto f=CreateFontA(-size*2,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,family);
        auto old=SelectObject(dc,f);SetTextColor(dc,c);
        RECT r{2*x-800,2*y-55,2*x+800,2*y+55};
        DrawTextA(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        SelectObject(dc,old);DeleteObject(f);
    }
    void knob(const Dial& k,double v,const char* value,bool active){
        int x=k.x,y=k.y,r=k.r;
        Color c=k.accent;
        auto ray=[&](double t,int a,int b,int w,Color color){
            double angle=pi*(.75+1.5*t),dx=cos(angle),dy=sin(angle);
            line(x+a*dx,y+a*dy,x+b*dx,y+b*dy,w,color);
        };
        for(int i=0;i<=40;i++)ray(i/40.,r+5,r+(i%5?8:12),i%5?1:2,i/40.<=v?c:RGB(106,118,97));
        if(k.id==1){
            // Approximate onset of sustained repeats, measured with Smoke off.
            ray(.85,r+2,r+23,6,ink);
            ray(.85,r+2,r+23,3,gold);
            text(x+70,y+28,"85%",13,gold,"Consolas");
        }
        disc(x+2,y+4,r+2,RGB(12,17,13));disc(x,y,r,active?ivory:RGB(125,124,98));
        disc(x,y+1,r-2,ink);
        for(int i=0;i<36;i++)ray(i/27.,r-9,r-4,2,RGB(59,62,53));
        disc(x,y,r-9,RGB(90,90,74));disc(x,y+1,r-10,RGB(37,40,34));
        disc(x,y,r-14,RGB(45,47,40));ray(v,8,r-3,4,c);
        text(x,y-r-(k.id==8?20:25),k.name,15,k.id==8?gold:ivory);
        text(x,y+r+17,value,16,c,"Consolas");
    }
    void meter(double level,const double* pk){
        rect(419,252,258,172,RGB(93,93,70));rect(421,254,254,168,ink);
        for(int y=0;y<104;y++)rect(430,263+y,236,1,RGB(255-y/8,235-y/5,177-y/4));
        auto ray=[&](double t,int start,int end,int w,Color c){
            double a=(t-.5)*1.6;
            line(548+sin(a)*start,412-cos(a)*start,548+sin(a)*end,412-cos(a)*end,w,c);
        };
        for(int i=0;i<=100;i++)ray(.03+.94*i*.01,108,111,2,i>=75?RGB(181,48,23):ink);
        for(int i=0;i<=20;i++)ray(.03+.94*i*.05,112,i%5?116:120,1,i>=15?RGB(181,48,23):ink);
        const char* marks[]={"-36","-27","-18","-9","0"};
        for(int i=0;i<5;i++)text(548+int(130*sin((i-2)*.4)),412-int(130*cos((i-2)*.4)),marks[i],12,i>=3?RGB(161,38,25):ink);
        text(548,236,"OUTPUT    /    RMS   dBFS",13,ivory);
        ray(.03+.94*clip((level+36)/36),45,123,2,RGB(147,45,23));
        rect(425,367,246,52,ink);
        for(int j=0;j<2;j++){
            int y=383+j*18;
            text(441,y,j?"R":"L",12,ivory);
            for(int i=0;i<24;i++)rect(455+i*8,y-4,6,8,pk[j]>-48+i*2?(i>=21?red:i>=17?gold:mint):RGB(54,62,51));
            disc(655,y,4,pk[j]>-1?red:RGB(83,47,32));
        }
    }
};
struct Editor final:IPlugView {
    Effect* fx;
    HWND win=nullptr;
    WNDPROC original=nullptr;
    std::atomic<uint32> refs{1};
    int drag=-1,lastY=0;
    double values[N]{},level=-48,pk[2]={-60,-60};
    ULONGLONG tap=0;
    bool detail=false;
    unsigned lastBlock=0;double shownTempo=-1;
    Editor(Effect* e):fx(e){fx->addRef();}
    ~Editor(){removed();fx->release();}
    uint32 addRef() override{return ++refs;}
    uint32 release() override{auto n=--refs;if(!n)delete this;return n;}
    tresult queryInterface(const TUID id,void** obj) override{
        *obj=nullptr;
        if(!same(id,FUnknown_iid)&&!same(id,IPlugView_iid))return kNoInterface;
        *obj=this;addRef();return kResultOk;
    }
    void paint(HDC out){
        HDC dc=CreateCompatibleDC(out);
        auto bitmap=CreateCompatibleBitmap(out,2*W,2*H);
        auto old=SelectObject(dc,bitmap);
        SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
        SetBkMode(dc,TRANSPARENT);Paint p{dc};
        p.rect(0,0,W,H,ink);
        for(int x=0;x<26;x++){
            int b=int(17*sin(x*3.7)+7*cos(x));
            Color c=RGB(111+b,63+b/2,34+b/3);
            p.rect(x,0,1,H,c);p.rect(W-1-x,0,1,H,c);
        }
        for(int y:{25,H-25})for(int x:{13,W-13}){
            p.disc(x,y,7,ink);p.disc(x,y,5,grey);p.line(x-3,y+3,x+3,y-3,2,ink);
        }
        for(int y=0;y<3;y++){
            int top=y==0?55:y==1?220:439;
            int h=y==0?161:y==1?215:149;
            for(int i=0;i<h;i++){
                int b=13-22*i/h;
                p.rect(31,top+i,W-62,1,y==1?RGB(37+b,50+b,44+b):RGB(53+b,66+b,49+b));
            }
            p.rect(31,top,W-62,1,RGB(112,119,86));
        }
        p.text(206,26,"JAMAICAN SMOKE",26,ivory,"Georgia");
        p.text(420,27,"D U B   D E L A Y",14,gold);
        p.rect(543,12,204,30,detail?gold:mint);
        p.text(645,27,detail?"BACK TO DELAY":"FILTER CONTROLS",14,ink);
        p.text(110,98,"FILTER",14,mint);
        p.text(110,178,"ROUTING",11,grey);
        p.rect(681,75,1,122,grey);
        p.text(157,477,"TAP TEMPO",13,gold);
        p.text(157,553,"2 TAPS   /   1 s MAX",11,grey);
        p.text(524,477,"FEEDBACK",13,ivory);
        p.text(524,553,"SETS FEEDBACK TO ZERO",11,grey);
        p.rect(649,459,1,107,grey);
        for(int i=0;i<N;i++)values[i]=fx->getParamNormalized(i);
        shownTempo=fx->bpm.load();
        bool sync=values[10]>=.5;
        p.rect(673,454,205,34,sync?mint:ink);
        p.text(775,471,sync?"DAW SYNC   ON":"DAW SYNC   OFF",15,sync?ink:ivory);
        p.rect(673,497,80,35,ink);p.rect(760,497,118,35,ink);
        p.text(713,514,notes[int(round(values[11]*5))],17,gold);
        p.text(819,514,feels[int(round(values[12]*2))],16,gold);
        char tempo[64];
        snprintf(tempo,64,"%.2f BPM",shownTempo);
        p.text(775,557,shownTempo>0?tempo:"120 BPM DEFAULT",15,grey,"Consolas");
        for(auto k:knobs){
            double v=values[k.id],a=fx->normalizedParamToPlain(k.id,v);
            char buf[48];snprintf(buf,48,"%.1f %s",a,specs[k.id].unit);
            if(k.id==3){
                if(values[13]>=.25)v=round(11*v)/11;
                snprintf(buf,48,"%.0f Hz",stepped(v,2*values[13]));
            }
            if(k.id==0&&sync){
                v=values[11];
                double ms=fx->syncedMs(shownTempo,v,values[12]);
                snprintf(buf,48,ms>8000?"8000 ms MAX":"%.1f ms",ms);
            }
            p.knob(k,v,k.id==3&&v==0?"OFF":buf,drag==k.id||(k.id==0&&drag==11));
        }
        p.meter(level,pk);
        for(auto b:buttons){
            const char* s=b.id==9?(values[9]>=.5?"BYPASS":"ACTIVE"):b.id==6?(values[6]>=.5?"FIRST":"LAST"):b.id==10?"TAP":"CUT FEEDBACK";
            Color c=b.id==9?(values[9]>=.5?grey:mint):b.id==6?ivory:b.id==10?gold:red;
            int x=b.x-b.w/2,h=b.id==9?15:22;
            p.rect(x-2,b.y-h-2,b.w+4,h*2+6,ink);
            p.rect(x,b.y-h,b.w,h*2,c);
            if(b.id==10&&GetTickCount64()-tap<1000)p.rect(x,b.y+h-4,b.w,4,ivory);
            p.text(b.x,b.y,s,15,ink);
        }
        if(detail){
            p.rect(31,220,W-62,368,RGB(34,48,42));
            const char* heads[]={"FILTER PATH","COIL RESPONSE","MOVEMENT"};
            for(int row=0;row<3;row++){
                int y=239+row*108;
                p.text(470,y,heads[row],14,mint);
                p.rect(54,y,299,1,grey);p.rect(587,y,299,1,grey);
                for(int col=0;col<5;col++){
                    int id=13+row*5+col,x=130+170*col;
                    double v=values[id];
                    p.text(x,y+26,specs[id].name,15,ivory);
                    p.rect(x-75,y+42,150,34,ink);
                    char buf[48];
                    if(choice(id)>=0)snprintf(buf,48,"< %s >",choices[choice(id)][int(round(v*specs[id].hi))]);
                    else {
                        snprintf(buf,48,id==22?"%.2f %s":"%.1f %s",fx->normalizedParamToPlain(id,v),specs[id].unit);
                        p.rect(x-75,y+73,int(150*v),3,drag==id?ivory:mint);
                    }
                    p.text(x,y+57,buf,15,gold,"Consolas");
                }
            }
            p.text(470,564,"Click to cycle    /    Drag values vertically    /    Shift for fine control    /    Set Cutoff above OFF",14,grey);
        }
        int mode=SetStretchBltMode(out,HALFTONE);
        StretchBlt(out,0,0,W,H,dc,0,0,2*W,2*H,SRCCOPY);
        SetStretchBltMode(out,mode);SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
    }
    void tick(){
        unsigned block=fx->blockIndex.load();
        double next=block==lastBlock?-60:10*log10(fmax(1e-6,fx->power.load()));
        lastBlock=block;
        double before=level;
        level=fmax(next,level-1.25);
        bool dirty=level!=before||shownTempo!=fx->bpm.load();
        for(int i=0;i<2;i++){
            double v=fmax(pk[i]-1.5,20*log10(fmax(.001,fx->peaks[i].exchange(0))));
            dirty|=v!=pk[i];pk[i]=v;
        }
        for(int i=0;i<N;i++)dirty|=values[i]!=fx->getParamNormalized(i);
        if(tap&&GetTickCount64()-tap>1000){tap=0;dirty=true;}
        if(dirty)InvalidateRect(win,nullptr,FALSE);
    }
    void begin(int id){drag=id;if(fx->handler)fx->handler->beginEdit(id);}
    void change(double v){
        if(drag==11)v=round(5*clip(v))/5;
        fx->setParamNormalized(drag,clip(v));
        if(fx->handler)fx->handler->performEdit(drag,clip(v));
        InvalidateRect(win,nullptr,FALSE);
    }
    void end(){
        if(drag<0)return;
        int id=drag;drag=-1;
        if(fx->handler)fx->handler->endEdit(id);
        if(win)InvalidateRect(win,nullptr,FALSE);
    }
    void once(int id,double v){begin(id);change(v);end();}
    void click(int x,int y,bool reset,int wheel,bool fine){
        if(drag>=0)return;
        if(x>=543&&x<747&&y>=12&&y<42&&!wheel){
            detail=!detail;InvalidateRect(win,nullptr,FALSE);return;
        }
        if(detail&&y>=220){
            for(int id=13;id<N;id++){
                int cx=130+170*((id-13)%5),cy=296+108*((id-13)/5);
                if(abs(x-cx)>75||abs(y-cy)>20)continue;
                double v=fx->getParamNormalized(id);
                if(choice(id)>=0){
                    int n=int(specs[id].hi);
                    once(id,((int(round(v*n))+(wheel<0||fine?n:1))%(n+1))/double(n));
                }else if(reset)once(id,fx->plainParamToNormalized(id,specs[id].initial));
                else if(wheel)once(id,v+(wheel>0?1:-1)*(fine?.001:.01));
                else{lastY=y;begin(id);SetCapture(win);}
                return;
            }
            return;
        }
        if(x>=673&&x<878){
            if(y>=454&&y<488&&!wheel){once(10,fx->getParamNormalized(10)<.5);return;}
            if(y>=497&&y<532){
                int id=x<757?11:12,n=id==11?5:2;
                int index=int(round(fx->getParamNormalized(id)*n));
                once(id,double((index+(wheel<0||fine?n:1))%(n+1))/n);
                return;
            }
        }
        for(auto k:knobs)if(abs(k.x-x)<=k.r+15&&abs(k.y-y)<=k.r+20){
            if(k.id==3&&wheel&&fx->getParamNormalized(13)>=.25){
                once(3,(round(fx->getParamNormalized(3)*11)+(wheel>0?1:-1))/11);return;
            }
            if(k.id==0&&fx->getParamNormalized(10)>=.5){
                if(reset)once(11,.4);
                else if(wheel)once(11,fx->getParamNormalized(11)+(wheel>0?.2:-.2));
                else{lastY=y;begin(11);SetCapture(win);}
                return;
            }
            if(reset)once(k.id,fx->plainParamToNormalized(k.id,specs[k.id].initial));
            else if(wheel)once(k.id,fx->getParamNormalized(k.id)+wheel/120.*(fine?.001:.01));
            else{lastY=y;begin(k.id);SetCapture(win);}
            return;
        }
        if(wheel)return;
        for(auto b:buttons)if(abs(b.x-x)<=b.w/2&&abs(b.y-y)<=22){
            if(b.id==10){
                auto now=GetTickCount64();auto ms=now-tap;
                if(tap&&ms>=50&&ms<=1000){once(10,0);once(0,fx->plainParamToNormalized(0,double(ms)));}
                tap=now;InvalidateRect(win,nullptr,FALSE);
            }else if(b.id==11)once(1,0);
            else once(b.id,fx->getParamNormalized(b.id)<.5);
        }
    }
    static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
        auto self=(Editor*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(!self)return DefWindowProcW(w,m,a,b);
        POINT pt{GET_X_LPARAM(b),GET_Y_LPARAM(b)};
        switch(m){
        case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);self->paint(dc);EndPaint(w,&ps);return 0;}
        case WM_PRINTCLIENT:self->paint((HDC)a);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_TIMER:self->tick();return 0;
        case WM_MOUSEWHEEL:
            ScreenToClient(w,&pt);self->click(pt.x,pt.y,false,GET_WHEEL_DELTA_WPARAM(a),a&MK_SHIFT);return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
            self->click(pt.x,pt.y,m==WM_LBUTTONDBLCLK,0,false);return 0;
        case WM_MOUSEMOVE:
            if(self->drag==11){
                int steps=(self->lastY-pt.y)/26;
                if(steps){self->change(self->fx->getParamNormalized(11)+.2*steps);self->lastY-=26*steps;}
            }else if(self->drag>=0){
                self->change(self->fx->getParamNormalized(self->drag)+(self->lastY-pt.y)/(a&MK_SHIFT?1800.:180.));
                self->lastY=pt.y;
            }return 0;
        case WM_LBUTTONUP:if(GetCapture()==w)ReleaseCapture();self->end();return 0;
        case WM_CAPTURECHANGED:self->end();return 0;
        case WM_NCDESTROY:self->end();self->win=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);break;
        }
        return CallWindowProcW(self->original,w,m,a,b);
    }
    tresult isPlatformTypeSupported(FIDString t) override{return t&&!strcmp(t,kPlatformTypeHWND)?kResultOk:kResultFalse;}
    tresult attached(void* parent,FIDString type) override{
        if(win||!parent||isPlatformTypeSupported(type)!=kResultOk)return kResultFalse;
        win=CreateWindowExW(0,L"STATIC",L"Smoke Panel",WS_CHILD|SS_NOTIFY,0,0,W,H,(HWND)parent,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!win)return kResultFalse;
        SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)this);
        original=(WNDPROC)SetWindowLongPtrW(win,GWLP_WNDPROC,(LONG_PTR)proc);
        SetTimer(win,1,40,nullptr);ShowWindow(win,SW_SHOW);return kResultOk;
    }
    tresult removed() override{if(win){KillTimer(win,1);DestroyWindow(win);}return kResultOk;}
    tresult getSize(ViewRect* s) override{*s=ViewRect(0,0,W,H);return kResultOk;}
    tresult onSize(ViewRect*) override{return kResultOk;}
    tresult setFrame(IPlugFrame*) override{return kResultOk;}
    tresult onFocus(TBool) override{return kResultOk;}
    tresult canResize() override{return kResultFalse;}
    tresult checkSizeConstraint(ViewRect* s) override{return getSize(s);}
    tresult onWheel(float) override{return kResultFalse;}
    tresult onKeyDown(char16,int16,int16) override{return kResultFalse;}
    tresult onKeyUp(char16,int16,int16) override{return kResultFalse;}
};
}
IPlugView* Effect::createView(FIDString name){
    return name&&!strcmp(name,ViewType::kEditor)?new(std::nothrow) Panel::Editor(this):nullptr;
}

