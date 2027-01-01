// Packs one clip: g++ -Ofast -march=native -o encode encode.cpp
// stdin: 6 ints (width, height, coats, pictures, pictures a second, 1 for a background), then RGBA pictures, for every picture all coats
// one below the other. stdout: x, y, w, h, pictures, rate, palettes, bytes (8 ints), the palettes (242 colours of RGB565, high byte
// first), then the pictures. See src/core/stage.h for the layout.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <algorithm>
#include <unordered_map>
using namespace std;
typedef uint8_t u8;
static int kColours=241;
int main(){if(getenv("COL"))kColours=atoi(getenv("COL"));
  int h[6];if(fread(h,4,6,stdin)!=6)return 1;
  int W=h[0],H=h[1],K=h[2],N=h[3],rate=h[4],bg=h[5];
  size_t px=size_t(W)*H,fr=px*4*K;vector<u8> in(fr);
  int D=3*K,DP=(D+7)/8*8;
  vector<vector<int>> code(N,vector<int>(px));   // <0: a mark, otherwise a number of a colour vector
  unordered_map<uint64_t,int> seen;vector<u8> vec;vector<double> weight;vector<double> glow(D,0);double gw=0;
  vector<u8> v(D);
  for(int n=0;n<N;n++){
    size_t got=0;while(got<fr){size_t r=fread(in.data()+got,1,fr-got,stdin);if(!r)return 2;got+=r;}
    for(size_t i=0;i<px;i++){
      int a=in[i*4+3];
      if(!bg&&a<18){code[n][i]=-1;continue;}
      if(!bg&&a<238){
        double lum=0;for(int k=0;k<K;k++){const u8*q=&in[(size_t(k)*px+i)*4];lum+=(q[0]*.3+q[1]*.6+q[2]*.1)*255./a;}
        lum/=K;int lv=max(1,min(7,(a*8+127)/255));
        if(lum<92)code[n][i]=-10-lv;
        else{code[n][i]=-20-lv;gw+=a;for(int k=0;k<K;k++)for(int c=0;c<3;c++)glow[k*3+c]+=in[(size_t(k)*px+i)*4+c]*255.;}
        continue;}
      uint64_t hh=1469598103934665603ull;
      for(int k=0;k<K;k++)for(int c=0;c<3;c++){int x=in[(size_t(k)*px+i)*4+c];if(a<255&&!bg)x=min(255,x*255/a);x&=0xFC;x|=x>>6;v[k*3+c]=x;hh=(hh^x)*1099511628211ull;}
      auto it=seen.find(hh);int id;
      if(it==seen.end()){id=weight.size();seen[hh]=id;weight.push_back(0);vec.insert(vec.end(),v.begin(),v.end());}else id=it->second;
      weight[id]++;code[n][i]=id;
    }
  }
  int U=weight.size();
  // colours: start with the most used ones that differ, then move them to the middle of what they stand for
  vector<float> X(size_t(U)*DP,0),C;vector<int> order(U);
  for(int i=0;i<U;i++){order[i]=i;for(int d=0;d<D;d++)X[size_t(i)*DP+d]=vec[size_t(i)*D+d];}
  sort(order.begin(),order.end(),[&](int a,int b){return weight[a]>weight[b];});
  auto dist=[&](const float*a,const float*b){float s=0;for(int d=0;d<DP;d++){float q=a[d]-b[d];s+=q*q;}return s;};
  int M=0;
  for(float lim=K*(bg?140.f:900.f);M<min(kColours,U)&&lim>.5f;lim*=.45f)for(int i=0;i<min(U,20000)&&M<kColours;i++){const float*x=&X[size_t(order[i])*DP];bool ok=true;for(int m=0;m<M&&ok;m++)ok=dist(x,&C[size_t(m)*DP])>lim;if(ok){C.insert(C.end(),x,x+DP);M++;}}
  if(!M){C.assign(DP,0);M=1;}
  vector<int> as(U,0);
  int T=min(U,24000);
  for(int it=0;it<9;it++){
    int lim=it==8?U:T;
    #pragma omp parallel for schedule(static)
    for(int q=0;q<lim;q++){int i=it==8?q:order[q];const float*x=&X[size_t(i)*DP];float best=1e30f;int b=0;for(int m=0;m<M;m++){float s=dist(x,&C[size_t(m)*DP]);if(s<best){best=s;b=m;}}as[i]=b;}
    if(it==8)break;
    vector<double> sum(size_t(M)*DP,0),w(M,0);
    for(int q=0;q<T;q++){int i=order[q];double wt=pow(weight[i],.75);w[as[i]]+=wt;for(int d=0;d<D;d++)sum[size_t(as[i])*DP+d]+=wt*X[size_t(i)*DP+d];}
    for(int m=0;m<M;m++)if(w[m]>0)for(int d=0;d<D;d++)C[size_t(m)*DP+d]=sum[size_t(m)*DP+d]/w[m];
  }
  vector<vector<u8>> ix(N,vector<u8>(px));
  int x0=W,x1=-1,y0=H,y1=-1;
  for(int n=0;n<N;n++)for(size_t i=0;i<px;i++){int c=code[n][i];u8 r=c>=0?as[c]:c==-1?255:c>-20?247-10-c:240-20-c;ix[n][i]=r;if(r!=255){int x=i%W,y=i/W;x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);}}
  if(bg){x0=y0=0;x1=W-1;y1=H-1;}if(x1<0){x0=x1=y0=y1=0;}
  int w=x1-x0+1,hh=y1-y0+1;vector<u8> out;
  vector<u8> above(w);
  int nb=(hh+15)/16,top=0;  // bands of 16 rows, so the board can leave out those where nothing moved
  for(int n=0;n<N;n++){
    size_t at=out.size();out.resize(at+5+2*nb);uint32_t moved=0;
    const vector<u8>&now=ix[n],&old=ix[(n+N-1)%N];
    for(int y=0;y<hh;y++){
      if(y%16==0){fill(above.begin(),above.end(),bg?0:255);size_t p=out.size()-at-5-2*nb;if(p>65535)return 3;out[at+5+y/8]=p;out[at+6+y/8]=p>>8;}
      const u8*r=&now[size_t(y+y0)*W+x0],*o=&old[size_t(y+y0)*W+x0];
      int a=0,b=w-1;while(a<w&&r[a]==o[a])a++;while(b>a&&r[b]==o[b])b--;
      if(a>=w||N==1)out.push_back(255);else{out.push_back(a);out.push_back(b);moved|=1u<<(y/16);}
      int x=0;
      auto same=[&](int p){int k=0;while(p+k<w&&r[p+k]==above[p+k])k++;return k;};
      auto run=[&](int p){int k=1;while(p+k<w&&r[p+k]==r[p])k++;return k;};
      while(x<w){
        int s=same(x),q=run(x);
        if(x+s==w){out.push_back(0x3F);break;}
        if(s>=q&&s>=2||s>=3){int k=min(s,63);out.push_back(k-1);x+=k;continue;}
        if(q>=3){int k=min(q,129);out.push_back(0x80+k-2);out.push_back(r[x]);x+=k;continue;}
        int k=1;while(x+k<w&&k<64&&same(x+k)<3&&run(x+k)<3&&x+k+same(x+k)!=w)k++;
        out.push_back(0x40+k-1);out.insert(out.end(),r+x,r+x+k);x+=k;
      }
      memcpy(above.data(),r,w);
    }
    size_t len=out.size()-at-3;out[at]=len;out[at+1]=len>>8;out[at+2]=len>>16;out[at+3]=moved;out[at+4]=moved>>8;top=max(top,int(len));
  }
  // MIX: "palettes weights...". The first coat is then drawn with some colours black, each of the others with one of them white, and every
  // palette is made from those: 3 weights, red to blue, for each of the others.
  vector<double> mix;if(const char*e=getenv("MIX")){char*q;for(double x=strtod(e,&q);q!=e;x=strtod(e,&q)){mix.push_back(x);e=q;}}
  const int KP=mix.empty()?K:int(mix[0]);if(!mix.empty()&&mix.size()!=size_t(1+KP*(K-1)*3))return 4;
  int o[8]={x0,y0,w,hh,N,rate,KP,int(out.size())};fwrite(o,4,8,stdout);
  for(int k=0;k<KP;k++)for(int m=0;m<242;m++){double c[3]={0,0,0};auto of=[&](int a,int d){return m<M?double(C[size_t(m)*DP+a*3+d]):m==241&&gw>0?min(255.,glow[a*3+d]/gw):0;};
    for(int d=0;d<3;d++){if(mix.empty())c[d]=of(k,d);else{c[d]=of(0,d);for(int a=1;a<K;a++)c[d]+=(of(a,d)-of(0,d))*mix[size_t(1+(k*(K-1)+a-1)*3+d)];c[d]=max(0.,min(255.,c[d]));}}
    int p=(int(min(31.,c[0]*31/255+.5))<<11)|(int(min(63.,c[1]*63/255+.5))<<5)|int(min(31.,c[2]*31/255+.5));fputc(p>>8,stdout);fputc(p&255,stdout);}
  fwrite(out.data(),1,out.size(),stdout);
  fprintf(stderr,"%d vectors, %d x %d at %d,%d, %.0f bytes a picture, %d at most\n",U,w,hh,x0,y0,double(out.size())/N,top);
}
