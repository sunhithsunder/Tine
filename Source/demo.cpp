#define main runChecks
#include "check.cpp"
#undef main
// Original two-bar sequence, followed by the same passage through Tine.
int main(){
 Host host;const int fs=48000,step=6000,n=32*step;
 int delay=host.start(fs,0,1);
 host.ctrl->set(Key,2./11);host.ctrl->set(Scale,.25);
 std::vector<float> dry(n+fs/2);
 std::mt19937 rng(1234);
 for(int k=0;k<32;k++){
  bool kick=k==0||k==6||k==10||k==16||k==19||k==23||k==26;
  bool snare=k%8==4;
  bool tom=k==14||k==15||k==29||k==30||k==31;
  double f=k==14||k==29?198:k==30?133:102;
  double prev=0;
  for(int j=0;j<fs*.7&&k*step+j<n;j++){
   double t=double(j)/fs,u=double(rng())/2147483648.-1,h=u-prev;prev=u;
   double a=(k%2?.027:.061)*h*exp(-t*(k%8==6?26:98));
   if(kick)a+=.60*exp(-t*5.5)*sin(tau*(61*t+1.5*(1-exp(-t*95))))+.105*u*exp(-t*225);
   if(snare)a+=.32*exp(-t*15)*sin(tau*(187*t+.42*(1-exp(-t*110))))+.24*h*exp(-t*23);
   if(tom)a+=.42*exp(-t*10)*sin(tau*(f*t+.56*(1-exp(-t*60))));
   dry[k*step+j]+=float(a*(1-exp(-t*2200)));
  }
 }
 for(int j=0;j<1500;j++)dry[n-j-1]*=float(j)/1500;
 auto wet=dry;host.play(wet);host.stop();
 FILE* fp=fopen("Listen.wav","wb");CHECK(fp);
 auto put=[&](int v,int bytes=4){fwrite(&v,bytes,1,fp);};
 fwrite("RIFF",4,1,fp);put(36+4*n);fwrite("WAVEfmt ",8,1,fp);put(16);put(1,2);put(1,2);put(fs);put(2*fs);put(2,2);put(16,2);
 fwrite("data",4,1,fp);put(4*n);
 for(int i=0;i<2*n;i++){
  float x=i<n?dry[i]:wet[i-n+delay];CHECK(abs(x)<1.25);
  put(int(25000*x),2);
 }
 fclose(fp);return 0;
}
