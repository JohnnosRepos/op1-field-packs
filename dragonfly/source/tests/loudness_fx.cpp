// (14 Dec 2026, John: "check all levels on presets so loudness is the same across presets") loudness.cpp's measure,
// each preset through its own dragonfly fx (MIX and TONE in the middle) as well, and at BRIGHTNESS's two ends.
// Build: c++ -std=gnu++11 -O2 -o /tmp/loudfx tests/loudness_fx.cpp. One line a preset:
// name, dry, fx (middle), fx at BRIGHTNESS left, fx at BRIGHTNESS right (dB, ear-weighted), peak with fx.
// Loudness as a player hears it: each preset plays held notes (0.6 s; slow swells longer, till bloomed) at C3, G3, C4, G4, C5 at velocities 64, 96, 127,
// one voice, the mean of left and right through an ear weighting (K-weighting: a high shelf +4 dB above ~1.5 kHz and a
// high-pass at ~60 Hz), loudness = rms over 400 ms windows, the 90th centile; and the peak (both sides, unweighted).
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include "../synth.h"
#include "../fx.h"
static dfx::State fxs;
using namespace df;
struct Bq { double b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0; double f(double x){double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;} };
static Bq shelf(double fs){ // K-weighting stage 1 (BS.1770), recomputed for fs
  double f0=1681.974450955533,G=3.999843853973347,Q=0.7071752369554196,K=tan(M_PI*f0/fs),Vh=pow(10,G/20),Vb=pow(Vh,0.4996667741545416);
  double a0=1+K/Q+K*K; Bq b; b.b0=(Vh+Vb*K/Q+K*K)/a0; b.b1=2*(K*K-Vh)/a0; b.b2=(Vh-Vb*K/Q+K*K)/a0; b.a1=2*(K*K-1)/a0; b.a2=(1-K/Q+K*K)/a0; return b;}
static Bq hp(double fs){ double f0=38.13547087602444,Q=0.5003270373238773,K=tan(M_PI*f0/fs); Bq b; double a0=1+K/Q+K*K;
  b.b0=1/a0; b.b1=-2/a0; b.b2=1/a0; b.a1=2*(K*K-1)/a0; b.a2=(1-K/Q+K*K)/a0; return b;}
static double measure(u32 p, int bright, bool fx, double& pk){
  const double fs=88200; const int notes[5]={48,55,60,67,72}, vels[3]={64,96,127};
    std::vector<double> w;
    for(int vi=0;vi<3;++vi) for(int ni=0;ni<5;++ni){
      Voice v; memset(&v,0,sizeof v); i32 vals[PCount]={(i32)p,bright,50,50,50,50,50,50};
      Bq s=shelf(fs), h=hp(fs); double acc=0; int c=0;
      const int at=kPresets[p].aatk; const double hold = at<50 ? 0.6 : at<70 ? 1.5 : at<80 ? 2.5 : at<90 ? 5.0 : 9.0;
      const int blocks=(int)(hold*fs/FRAMES);
      std::vector<i32> L, R;
      for(int b=0;b<blocks;++b){ i32 o[2*FRAMES];
        const bool rep = kPresets[p].cat == CPluck || kPresets[p].cat == CArp || kPresets[p].cat == CBass;
        const int every = (int)(0.25 * fs / FRAMES);
        render(v,vals,kNoteStep[notes[ni]],(u32)vels[vi]<<24,b==0?EvFresh|EvBegins:(rep && b % every == 0 ? EvBegins : 0),60211200u,0,0,0,0,o);
        for(int k=0;k<FRAMES;++k){ L.push_back(o[2*k]); R.push_back(o[2*k+1]); } }
      if (fx) {
        const FxSet& f = kFx[p];
        int kn[4] = {f.drive, f.chorus, f.delay, f.reverb};
        int m[dfx::MCount] = {f.tone, f.speed, f.repeats, f.size, f.time, (int)p, 50, 50, 50};
        dfx::morphed(kn, m, kPresets[p].cat);
        dfx::reset(fxs);
        for (size_t at2 = 0; at2 + 64 <= L.size(); at2 += 64) dfx::process(fxs, &L[at2], &R[at2], 64, kn, m, true, at2 == 0, 60211200u, chorus_full(p));
      }
      for(size_t k=0;k<L.size();++k){ double l=L[k]/2147483648.0, r=R[k]/2147483648.0;
          pk=std::max(pk,std::max(fabs(l),fabs(r)));
          double y=h.f(s.f((l+r)/2)); acc+=y*y; if(++c==(int)(0.1*fs)){w.push_back(acc/c);acc=0;c=0;} }
    }
    std::vector<double> Lw; for(size_t i=0;i+4<=w.size();++i){ Lw.push_back((w[i]+w[i+1]+w[i+2]+w[i+3])/4);}
    std::sort(Lw.begin(),Lw.end()); double q=Lw[Lw.size()*90/100];
    return 10*log10(q+1e-12);
}
int main(){
  for(u32 p=0;p<(u32)kPresetCount;++p){
    if (kAlias[p] != p) continue;
    double pk0=0, pk=0, pkx=0;
    const double d = measure(p, 50, false, pk0), m = measure(p, 50, true, pk);
    const bool arp = arp_controls(p);
    const double lo = arp ? m : measure(p, 0, true, pkx), hi = arp ? m : measure(p, 100, true, pkx);
    printf("%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.3f\n",kPresets[p].name,d,m,lo,hi,std::max(pk,pkx));
  }
}
