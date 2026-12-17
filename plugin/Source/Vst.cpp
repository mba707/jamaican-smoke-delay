#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include <atomic>
#include <new>
#include <cstdio>
#define VST_BUILD
#include "DSP/Dub.cpp"
using namespace Steinberg;
using namespace Steinberg::Vst;
constexpr TUID uid=INLINE_UID(0x8B3ACE41,0xF138416B,0x985DA6F7,0x93D126CF);
constexpr char title[]="Jamaican Smoke Delay";
struct Spec {const char *name,*unit; double lo,hi,initial;};
constexpr Spec specs[]={
    {"High","ms",1,1000,320},{"Feedback","%",0,100,78},{"Echo Blend","%",0,100,100},
    {"Cutoff","Hz",0,7500,0},{"Emphasis","%",-100,100,-60},{"Filter Trim","dB",-24,24,-6},
    {"Filter First","",0,1,1},{"Spring","%",0,100,24},{"Smoke","%",0,100,0},
    {"Bypass","",0,1,0},{"DAW Sync","",0,1,0},{"Note","",0,5,2},{"Feel","",0,2,1},
    {"Bank","",0,2,1},{"Slope","",0,1,1},{"Push","dB",-18,18,0},
    {"Filter Blend","%",0,100,100},{"Round","",0,1,0},
    {"Flux","%",0,100,0},{"Colour","%",0,100,0},{"Inertia","%",0,100,30},
    {"Switch Noise","%",0,100,0},{"Pulse Rate","Hz",.05,12,1},{"Pulse Depth","%",0,100,0},
    {"Shape","",0,3,0},{"Rise","ms",1,300,10},{"Fall","ms",5,1500,180},{"Follow","%",-100,100,0}
};
constexpr int N=sizeof(specs)/sizeof(Spec);
static void label(TChar* d,const char* s){
    while(*s)*d++=*s++;
    *d=0;
}
static bool same(const char* a,const char* b){return !memcmp(a,b,16);}
constexpr const char* notes[]={"1/32","1/16","1/8","1/4","1/2","1/1"};
constexpr const char* feels[]={"Straight","Dotted","Triplet"};
constexpr double factors[]={1.,1.5,2./3.};
constexpr double banks[][12]={
    {0,70,100,150,250,500,1000,2000,3000,4000,5000,7500},
    {0,70,120,180,300,450,700,1200,1800,2700,4800,7500}
};
constexpr const char* choices[][4]={{"Free","Roots","Island"},{"12 dB/oct","18 dB/oct"},
    {"Off","On"},{"Sine","Triangle","Ramp","Square"}};
static int choice(int i){return i==13?0:i==14?1:i==17?2:i==24?3:-1;}
static double stepped(double norm,double bank){
    int b=int(round(bank));
    return b?banks[b-1][int(round(11*clip(norm)))]:7500*norm*norm;
}
struct Effect final: IProcessContextRequirements, IComponent, IAudioProcessor, IEditController {
    std::atomic<uint32> refs{1};
    std::atomic<double> param[N];
    double current[N]{},rate=48000;
    bool first=true;
    std::atomic<double> bpm{0};
    uint32 getProcessContextRequirements() override{return kNeedTempo;}
    double syncedMs(double tempo,double note,double feel){
        return 7500.*(1<<int(round(5*clip(note))))*factors[int(round(2*clip(feel)))]/(tempo>0?tempo:120.);
    }
    Dub engine;
    Effect(){for(int i=0;i<N;i++)param[i]=plainParamToNormalized(i,specs[i].initial);}
    uint32 addRef() override{return ++refs;}
    uint32 release() override{auto r=--refs;if(!r)delete this;return r;}
    tresult queryInterface(const TUID id,void** obj) override{
        *obj=nullptr;
        if(same(id,FUnknown_iid)||same(id,IPluginBase_iid)||same(id,IComponent_iid))*obj=static_cast<IComponent*>(this);
        else if(same(id,IProcessContextRequirements_iid))*obj=static_cast<IProcessContextRequirements*>(this);
        else if(same(id,IAudioProcessor_iid))*obj=static_cast<IAudioProcessor*>(this);
        else if(same(id,IEditController_iid))*obj=static_cast<IEditController*>(this);
        else return kNoInterface;
        addRef();return kResultOk;
    }
    tresult initialize(FUnknown*) override{return kResultOk;}
    tresult terminate() override{return setComponentHandler(nullptr);}
    tresult getControllerClassId(TUID) override{return kResultFalse;}
    tresult setIoMode(IoMode) override{return kResultOk;}
    int32 getBusCount(MediaType t,BusDirection) override{return t==kAudio?1:0;}
    tresult getBusInfo(MediaType t,BusDirection d,int32 i,BusInfo& b) override{
        if(t!=kAudio||i)return kInvalidArgument;
        b={};b.mediaType=t;b.direction=d;b.channelCount=2;b.busType=kMain;b.flags=BusInfo::kDefaultActive;
        label(b.name,d==kInput?"Stereo In":"Stereo Out");return kResultOk;
    }
    tresult getRoutingInfo(RoutingInfo&,RoutingInfo&) override{return kNotImplemented;}
    tresult activateBus(MediaType t,BusDirection,int32 i,TBool) override{return t==kAudio&&!i?kResultOk:kResultFalse;}
    tresult setActive(TBool active) override{
        if(active){new(&engine) Dub(); first=true;}
        return kResultOk;
    }
    tresult getState(IBStream* stream) override{
        double data[N+1]={27103};
        for(int i=0;i<N;i++)data[i+1]=param[i];
        int32 bytes=0;
        return stream && stream->write(data,sizeof data,&bytes)==kResultOk && bytes==sizeof data?kResultOk:kResultFalse;
    }
    tresult setState(IBStream* stream) override{
        double data[N+1]={};int32 bytes=0;
        if(!stream||stream->read(data,8,&bytes)!=kResultOk||bytes!=8)return kResultFalse;
        int count=data[0]==27101?10:data[0]==27102?13:data[0]==27103?N:0;
        if(!count||stream->read(data+1,count*8,&bytes)!=kResultOk||bytes!=count*8)return kResultFalse;
        for(int i=count;i<N;i++)data[i+1]=plainParamToNormalized(i,specs[i].initial);
        for(int i=1;i<=N;i++)if(!(data[i]>=0&&data[i]<=1))return kResultFalse;
        for(int i=0;i<N;i++)param[i]=data[i+1];
        if(count<14){param[13]=0;param[14]=0;}
        return kResultOk;
    }
    tresult setComponentState(IBStream* s) override{return setState(s);}
    int32 getParameterCount() override{return N;}
    tresult getParameterInfo(int32 i,ParameterInfo& info) override{
        if(i<0||i>=N)return kInvalidArgument;
        info={};info.id=i;label(info.title,specs[i].name);label(info.shortTitle,specs[i].name);
        label(info.units,specs[i].unit);info.stepCount=choice(i)>=0?int(specs[i].hi):i==11?5:i==12?2:(i==6||i==9||i==10);
        info.defaultNormalizedValue=plainParamToNormalized(i,specs[i].initial);
        info.flags=ParameterInfo::kCanAutomate|(i==9?ParameterInfo::kIsBypass:0);return kResultOk;
    }
    double normalizedParamToPlain(ParamID i,double v) override{
        return i<N?mix(specs[i].lo,specs[i].hi,i==3?v*v:v):0;
    }
    double plainParamToNormalized(ParamID i,double v) override{
        if(i>=N)return 0;
        double a=clip((v-specs[i].lo)/(specs[i].hi-specs[i].lo));
        return i==3?sqrt(a):a;
    }
    tresult getParamStringByValue(ParamID i,double v,String128 str) override{
        if(i>=N)return kInvalidArgument;
        char buf[48];
        snprintf(buf,sizeof buf,"%.2f",normalizedParamToPlain(i,v));
        if(i==3)snprintf(buf,48,"%.1f",stepped(v,param[13]*2));
        if(choice(i)>=0){label(str,choices[choice(i)][int(round(clip(v)*specs[i].hi))]);return kResultOk;}
        label(str,i==11?notes[int(round(5*clip(v)))]:i==12?feels[int(round(2*clip(v)))]:i==6||i==9||i==10?(v>=.5?"On":"Off"):buf);return kResultOk;
    }
    tresult getParamValueByString(ParamID i,TChar* str,double& v) override{
        if(i>=N||!str)return kInvalidArgument;
        char buf[48]={};for(int j=0;j<47&&str[j];j++)buf[j]=char(str[j]);
        if(choice(i)>=0){
            for(int k=0;k<=specs[i].hi;k++)if(!strcmp(buf,choices[choice(i)][k])){v=k/specs[i].hi;return kResultOk;}
            return kResultFalse;
        }
        if(i==11||i==12){
            int n=i==11?5:2;
            for(int j=0;j<=n;j++)if(!strcmp(buf,i==11?notes[j]:feels[j])){v=double(j)/n;return kResultOk;}
            return kResultFalse;
        }
        if(!strcmp(buf,"On")||!strcmp(buf,"Off"))v=buf[1]=='n';
        else {char* end;double x=strtod(buf,&end);if(end==buf||!isfinite(x))return kResultFalse;v=plainParamToNormalized(i,x);
            if(i==3&&param[13]>=.25){
                double best=1e10;
                for(int k=0;k<12;k++){
                    double err=fabs(stepped(k/11.,param[13]*2)-x);
                    if(err<best){v=k/11.;best=err;}
                }
            }}
        return kResultOk;
    }
    double getParamNormalized(ParamID i) override{return i<N?param[i].load():0;}
    tresult setParamNormalized(ParamID i,double v) override{
        if(i>=N||!isfinite(v))return kInvalidArgument;
        param[i]=clip(v);return kResultOk;
    }
    IComponentHandler* handler=nullptr;
    double rmsPower=0;
    std::atomic<float> power{0};
    std::atomic<unsigned> blockIndex{0};
    std::atomic<float> peaks[2]{{0},{0}};
    tresult setComponentHandler(IComponentHandler* h) override{
        if(h)h->addRef();
        if(handler)handler->release();
        handler=h;return kResultOk;
    }
    ~Effect(){setComponentHandler(nullptr);}
    IPlugView* createView(FIDString) override;
    tresult setBusArrangements(SpeakerArrangement* a,int32 n,SpeakerArrangement* b,int32 m) override{
        return n==1&&m==1&&*a==SpeakerArr::kStereo&&*b==*a?kResultOk:kResultFalse;
    }
    tresult getBusArrangement(BusDirection,int32 i,SpeakerArrangement& a) override{
        a=SpeakerArr::kStereo;return i?kInvalidArgument:kResultOk;
    }
    tresult canProcessSampleSize(int32 s) override{return s==kSample32||s==kSample64?kResultOk:kResultFalse;}
    uint32 getLatencySamples() override{return 0;}
    uint32 getTailSamples() override{return uint32(rate*30);}
    tresult setupProcessing(ProcessSetup& s) override{
        if(!(s.sampleRate>=32000&&s.sampleRate<=192000))return kResultFalse;
        rate=s.sampleRate;return kResultOk;
    }
    tresult setProcessing(TBool) override{return kResultOk;}
    template<class T> void audio(T** input,T** output,int count){
        double target[N];float maxima[2]={};double sum=0;
        for(int i=0;i<N;i++)target[i]=normalizedParamToPlain(i,param[i]);
        for(int i:{1,2,4,7,8})target[i]*=.01;
        if(target[10]>=.5)
            target[0]=clip(syncedMs(bpm.load(),target[11]/5,target[12]/2),2.1,8000.)-1.1;
        target[3]=stepped(param[3],target[13]);
        target[6]=target[6]>=.5;
        for(int offset=0;offset<count;offset+=32){
            int len=count-offset<32?count-offset:32;
            double k=1-exp(-len/(.006*rate));
            for(int i=0;i<N;i++){
                if(first||i==3||choice(i)>=0||i==0||i==6||i==8||i==9||fabs(target[i]-current[i])<.001)current[i]=target[i];
                else lp(target[i],current[i],k);
            }
            first=false;
            float x[64],y[64];
            for(int i=0;i<2*len;i++)x[i]=float(input[i%2][offset+i/2]);
            engine.render(x,y,len,rate,current,true);
            for(int i=0;i<2*len;i++){
                // Keep extreme resonance bounded while leaving normal peaks unchanged.
                double z=y[i];
                if(fabs(z)>.9)z=copysign(.9+.1*tanh((fabs(z)-.9)*10),z);
                output[i%2][offset+i/2]=target[9]>=.5?input[i%2][offset+i/2]:T(z);
                double sample=output[i%2][offset+i/2];
                sum+=sample*sample;
                maxima[i%2]=fmaxf(maxima[i%2],fabs(output[i%2][offset+i/2]));
            }
        }
        rmsPower=mix(rmsPower,sum/(2*count),1-exp(-count/(.12*rate)));
        power.store(float(rmsPower));
        ++blockIndex;
        for(int i=0;i<2;i++)if(maxima[i]>peaks[i].load())peaks[i].store(maxima[i]);
    }
    tresult process(ProcessData& data) override{
        auto ctx=data.processContext;
        if(ctx && (ctx->state & ProcessContext::kTempoValid) && isfinite(ctx->tempo) && ctx->tempo>0)
            bpm.store(ctx->tempo);
        if(auto changes=data.inputParameterChanges){
            for(int i=0;i<changes->getParameterCount();i++){
                auto q=changes->getParameterData(i);int32 offset;double v;
                if(q&&q->getPointCount()&&q->getPoint(q->getPointCount()-1,offset,v)==kResultOk)
                    setParamNormalized(q->getParameterId(),v);
            }
        }
        if(!data.numSamples||!data.numInputs||!data.numOutputs)return kResultOk;
        auto& in=data.inputs[0];auto& out=data.outputs[0];
        if(in.numChannels!=2||out.numChannels!=2)return kResultFalse;
        out.silenceFlags=0;
        if(data.symbolicSampleSize==kSample64)audio(in.channelBuffers64,out.channelBuffers64,data.numSamples);
        else audio(in.channelBuffers32,out.channelBuffers32,data.numSamples);
        return kResultOk;
    }
};
struct Factory final:IPluginFactory2 {
    std::atomic<uint32> refs{1};
    uint32 addRef() override{return ++refs;}
    uint32 release() override{return --refs;}
    tresult queryInterface(const TUID id,void** obj) override{
        *obj=nullptr;
        if(!same(id,FUnknown_iid)&&!same(id,IPluginFactory_iid)&&!same(id,IPluginFactory2_iid))return kNoInterface;
        *obj=this;addRef();return kResultOk;
    }
    int32 countClasses() override{return 1;}
    tresult getFactoryInfo(PFactoryInfo* info) override{
        *info=PFactoryInfo("Smoke Workshop","","",0);return kResultOk;
    }
    tresult getClassInfo(int32 i,PClassInfo* info) override{
        if(i)return kInvalidArgument;
        *info=PClassInfo(uid,PClassInfo::kManyInstances,kVstAudioEffectClass,title);return kResultOk;
    }
    tresult getClassInfo2(int32 i,PClassInfo2* info) override{
        if(i)return kInvalidArgument;
        *info=PClassInfo2(uid,PClassInfo::kManyInstances,kVstAudioEffectClass,title,0,"Fx|Delay","Smoke Workshop","0.5.1",kVstVersionString);return kResultOk;
    }
    tresult createInstance(FIDString cls,FIDString id,void** obj) override{
        if(!same(cls,uid))return kNoInterface;
        auto e=new(std::nothrow) Effect;
        if(!e)return kOutOfMemory;
        auto result=e->queryInterface(id,obj);e->release();return result;
    }
};
static Factory factory;
extern "C" __declspec(dllexport) IPluginFactory* GetPluginFactory(){factory.addRef();return &factory;}
extern "C" __declspec(dllexport) bool InitDll(){return true;}
extern "C" __declspec(dllexport) bool ExitDll(){return true;}
#include "Editor.h"



