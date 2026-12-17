#include <math.h>
#include <stdlib.h>
#ifndef VST_BUILD
inline void* operator new(size_t, void* ptr) noexcept {return ptr;}

#endif
constexpr double pi=3.141592653589793;
static double clip(double x,double a=0,double b=1){return x<a?a:x>b?b:x;}
static double pole(double hz,double rate){return 1-exp(-2*pi*hz/rate);}
static double lp(double x,double& z,double k){return z+=k*(x-z);}
static double mix(double x,double y,double w){return x+w*(y-x);}

// Four intermediate samples with a low-pass cascade before decimation.
// The shoulder approaches saturation gradually, with level-dependent drive.
struct TapeHead {
    double prev=0,env=0,z[4]{};
    double run(double x,double drive,double k,double attack,double release){
        lp(fabs(x),env,fabs(x)>env?attack:release);
        // Let the envelope absorb sustained drive before the waveform bends.
        // Previously the output ceiling rose without bound with input level.
        double level=env*drive;
        double compression=1/sqrt(1+.37*level*level);
        double d=drive*compression;
        for(int j=1;j<=4;j++){
            double u=mix(prev,x,.25*j);
            double v=compression*u/sqrt(1+d*d*u*u);
            for(double& a:z)v=lp(v,a,k);
        }
        prev=x;
        return z[3];
    }
};

struct Filter {
    double env=0,field=0,extra=0,click=0,glide=0,previous=-1;
    double colour(double dry,double hz,double wave,double sr,double r,double gain,const double* p){
        double v=dry*pow(10,p[15]/20);
        double amount=clip(fabs(v)*3);
        lp(amount,env,1-exp(-1000/(sr*(amount>env?p[25]:p[26]))));
        lp(amount,field,1-exp(-1000/(sr*(.4+1.5*p[20]))));
        if(previous>=0 && hz!=previous)click=.06*p[21]*.01*(hz>previous?1:-1);
        previous=hz;
        click*=.955;
        if(!hz){glide=0;s1=s2=extra=0;return dry;}
        double f=hz*exp2(.025*(wave*p[23]+env*p[27])+.009*p[18]*field);
        f=clip(f,25,fmin(15000,.42*sr));
        if(!glide)glide=f;
        double g=tan(pi*lp(f,glide,pole(175,sr))/sr);
        double u=run(v+click,g,r,1);
        double low=(extra+g*u)/(1+g);
        extra=2*low-extra;
        if(p[14]>.5)u-=low;
        double drive=p[19]*.045*(1+.01*p[18]*field);
        u=gain*u/sqrt(1+drive*drive*u*u);
        if(p[17]>.5)u=tanh(u);
        return mix(dry,u,p[16]*.01);
    }

    double s1=0,s2=0;
    double run(double x,double g,double r,double gain){
        // Topology-preserving state variable high pass
        double hp=(x-(r+g)*s1-s2)/(1+g*(g+r));
        double bp=g*hp+s1;
        s1=bp+g*hp;
        s2+=2*g*bp;
        return gain*hp;
    }
};

struct Coil {
    double ring[12000]{}, state[112]{}, low=0, bass=0;
    int pos=0;
    double run(double x,int length,double a,double damp,double cut,double decay){
        double v=ring[pos];


        // Every return traverses the dispersive section again.
        for(double &z:state){
            double y=z+a*v;
            z=v-a*y;
            v=y;
        }
        ring[pos]=x+decay*lp(v,low,damp);
        if(++pos>=length)pos=0;
        return v-lp(v,bass,cut);
    }
};

struct Channel {
    Filter filter;
    TapeHead play,print;
    Coil coil[2];
    double tape[1545608]{}; double low=0,high=0,fb1=0,fb2=0,readLow=0,head=0,head2=0,pressure=0;
};
struct Dub {
    Channel ch[2];
    int pos=0;
    unsigned seed=71;
    double oscillator=0;
    double time=-1,wear=-1,phase=0,flutter=0,wander=0,loss=0,target=0;
    int remaining=0;
    double noise(){
        seed=1664525u*seed+1013904223u;
        return double(seed)/2147483648.-1;
    }
    void render(const float* in,float* out,int n,double sr,const double* p,bool extended=false){
        const double sec=clip(p[0],1,8000)*.001,feedback=clip(p[1]),wet=clip(p[2]);
        const double hz=clip(p[3],0,7500),q=13*pow(10,clip(p[4],-1,1)*.65);
        const double gain=1.135*pow(10,clip(p[5],-24,24)/20);
        const bool pre=p[6]!=0;
        const double spring=clip(p[7]),smoke=clip(p[8]);
        const double g=tan(pi*hz/sr),slew=1-exp(-1/(.35*sr));
        const double loop=pow(feedback/.813,1.85);
        const double hp=pole(80,sr),cut=pole(120,sr),damp=pole(14000,sr);
        const double attack=pole(185,sr),release=pole(4,sr);
        const double push=clip((feedback-.55)/.35);
        const double headLP=pole(17000,4*sr);
        const double drift=pole(2,sr),smooth=pole(25,sr),roll=pole(12500,sr);
        const int size=int(8*sr)+int(.05*sr)+8;
        const double dispersion=(1-2*pi*650/sr)/(1+2*pi*650/sr);
        if(time<0){time=sec;wear=smoke;}
        for(int i=0;i<n;i++){
            lp(sec,time,slew);
            double s=lp(smoke,wear,smooth),s2=s*s;
            phase+=2*pi*.71/sr; flutter+=2*pi*6.7/sr;
            lp(noise(),wander,drift);
            if(--remaining<=0){
                remaining=int(sr*(.01+.06*(noise()+1)));
                target=noise()<2*s2*.06-1?.55+.44*noise():0;
            }
            lp(target,loss,smooth);
            double wow=(.00027+.000055*s2)*sin(phase)+(.000015+.000003*s2)*sin(flutter)
                       +.00004*s2*wander;
            double delay=clip((time+.0011+wow)*sr,2,size-3);
            int j=(pos-int(delay)+size)%size;
            double tap[2],back[2],source[2];
            double wave=0;
            if(extended){
                oscillator+=p[22]/sr;
                if(oscillator>=1)oscillator-=1;
                int shape=int(round(p[24]));
                wave=shape==0?sin(2*pi*oscillator):shape==1?1-4*fabs(oscillator-.5):
                     shape==2?2*oscillator-1:oscillator<.5?1:-1;
            }
            auto filter=[&](Channel& a,double x){
                return extended?a.filter.colour(x,hz,wave,sr,1/q,gain,p):
                       hz?a.filter.run(x,g,1/q,gain):x;
            };
            double dark=pole(7200-3200*s-1500*push,sr);

            double drive=1+4*s+4*s2;
            for(int c=0;c<2;c++){
                auto& a=ch[c];
                source[c]=pre?filter(a,in[2*i+c]):in[2*i+c];
                double v=mix(a.tape[j],a.tape[(j+size-1)%size],delay-int(delay));
                v=lp(v,a.readLow,roll);
                v-=lp(v,a.low,hp);
                double weight=clip(4*s+push);
                double playback=weight>0?a.play.run(v,drive,headLP,attack,release):0;
                double saturated=mix(tanh(v),playback,weight);
                // Darken the wet signal before the repeat splits off to the spring
                // and feedback. Hold the damping through short gaps between peaks.
                double strength=clip(2.5*fabs(v));
                lp(strength,a.pressure,strength>a.pressure?attack:release);
                double heat=clip(.48*s+.38*push+.45*a.pressure);
                double cutoff=9600/(1+2.95*heat);
                double k=pole(cutoff,sr);
                double muted=lp(lp(saturated,a.head,k),a.head2,k);
                saturated=mix(saturated,muted,clip(2*heat));
                tap[c]=saturated*(1-.12*s*loss)+s2*.00007*noise();
                double f=lp(lp(tap[c],a.fb1,dark),a.fb2,dark);
                f-=lp(f,a.high,hp);
                double recorded=weight>0?a.print.run(f*loop,1+3*s,headLP,attack,release):0;
                back[c]=mix(tanh(f*loop),recorded,weight);
            }
            for(int c=0;c<2;c++){
                auto& a=ch[c];
                double x=source[c];
                double u=1.68*(x+.102*source[1-c]);
                a.tape[pos]=u+.99*back[c]+.01*back[1-c];
                // Colour only the echo. Keep the dry and loop gains independent.
                double tone=tap[c];
                double y=mix(x,tone*(1+1.55*s)*(1+.58*a.pressure+.32*s),wet);
                double reverb=.40*(a.coil[0].run(y,int(.0327*sr),dispersion,damp,cut,.941)
                                  -a.coil[1].run(y,int(.0431*sr),dispersion*.97,damp,cut,.929));
                y=mix(y,reverb,spring);
                if(!pre)y=filter(a,y);
                out[2*i+c]=float(y);
            }
            if(++pos>=size)pos=0;
        }
    }
};
#ifndef VST_BUILD
#define API extern "C" __declspec(dllexport)
API Dub* createDub(){void* m=malloc(sizeof(Dub));return m?new(m) Dub():nullptr;}
API void freeDub(Dub* d){if(d){d->~Dub();free(d);}}
API void processDub(Dub* d,const float* x,float* y,int n,double rate,const double* p){
    if(d && rate>=32000 && rate<=192000)d->render(x,y,n,rate,p);
}




#endif



