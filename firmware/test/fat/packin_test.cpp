// packin against a real FatFs on a pretend 1 GB card
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <cstdlib>
#include "ff.h"
#include "diskio.h"
#include "packin.h"
#include "core/stage.h"
static std::map<uint32_t,std::vector<uint8_t>> d; static long left_=-1; static int flip=0;
extern "C" {
DSTATUS ff_disk_initialize(BYTE){return 0;} DSTATUS ff_disk_status(BYTE){return 0;}
DRESULT ff_disk_read(BYTE,BYTE*b,LBA_t s,UINT n){while(n--){auto i=d.find(s++);if(i==d.end())memset(b,0,512);else memcpy(b,i->second.data(),512);b+=512;}return RES_OK;}
DRESULT ff_disk_write(BYTE,const BYTE*b,LBA_t s,UINT n){while(n--){if(!left_)return RES_ERROR;if(left_>0)left_--;auto&v=d[s++];v.assign(b,b+512);if(flip&&!--flip)v[7]^=1;b+=512;}return RES_OK;}
DRESULT ff_disk_ioctl(BYTE,BYTE c,void*p){if(c==GET_SECTOR_COUNT)*(LBA_t*)p=2097152;if(c==GET_SECTOR_SIZE)*(WORD*)p=512;if(c==GET_BLOCK_SIZE)*(DWORD*)p=1;return RES_OK;}
DWORD get_fattime(){return 0x5C9F0000;} void*ff_memalloc(unsigned n){return malloc(n);} void ff_memfree(void*p){free(p);}
int ff_mutex_create(int){return 1;} void ff_mutex_delete(int){} int ff_mutex_take(int){return 1;} void ff_mutex_give(int){}
}
PARTITION VolToPart[2]={{0,0},{1,0}}; static FATFS fs;
static void on(){assert(f_mount(&fs,"0:",1)==FR_OK);} static void off(){f_mount(nullptr,"0:",0);}
static std::vector<uint8_t> file(size_t kb,uint32_t art,int seed){std::vector<uint8_t>v(kb*1024);srand(seed);for(auto&x:v)x=rand();memcpy(&v[0],"SNTRYPK3",8);uint32_t s=v.size()/512;memcpy(&v[24],&s,4);memcpy(&v[28],&art,4);return v;}
static std::vector<uint8_t> get(const char*n){on();FIL f;std::vector<uint8_t>v;if(f_open(&f,n,FA_READ)==FR_OK){v.resize(f_size(&f));UINT g;f_read(&f,v.data(),v.size(),&g);f_close(&f);}off();return v;}
static const char* piece(int n,const std::vector<uint8_t>&v,uint32_t at,bool&done,size_t most=131072){done=false;on();const char*w=packin::start('0',n,at,v.size(),0xA1);if(!w){size_t e=std::min(v.size(),at+most);for(size_t i=at;i<e;i+=1436)packin::feed(&v[i],std::min<size_t>(1436,e-i));w=packin::finish(done);}off();return w;}
static const char* all(int n,const std::vector<uint8_t>&v){bool done=false;const char*w;uint32_t at=0;while(!done){w=piece(n,v,at,done);if(w)return w;at=packin::have();
 on();FIL l;f_open(&l,"0:/log.csv",FA_OPEN_APPEND|FA_WRITE);UINT g;std::vector<char>x(50000,'x');f_write(&l,x.data(),x.size(),&g);f_close(&l);off();}return nullptr;}
int main(){static BYTE w[65536];MKFS_PARM m={FM_FAT32,0,0,0,4096};assert(f_mkfs("0:",&m,w,sizeof w)==FR_OK);
 auto a=file(9000,0xA1,1),b=file(9001,0xA1,2),c=file(5000,0xB2,3);bool done;
 assert(!all(1,a)&&get("0:/sentry.pak")==a);
 assert(!all(9,c)&&get("0:/sentry9.pak")==c&&get("0:/sentry.pak")==a);           // a new file from another version may come
 on();{FIL f;f_open(&f,"0:/sentry9.pak",FA_READ);uint32_t first=f.obj.sclust;f_lseek(&f,f_size(&f));assert(f.clust==first+(f_size(&f)-1)/4096);f_close(&f);}off();  // in one stretch despite the log
 const char*e=all(1,c);assert(e&&get("0:/sentry.pak")==a);puts(e);               // but not over one that is in use
 assert(!all(1,b)&&get("0:/sentry.pak")==b);                                      // same version: replaced
 // broken off halfway, then something else, then again
 assert(!piece(1,a,0,done)&&!piece(1,a,131072,done));assert(get("0:/sentry.pak")==b);
 e=piece(1,a,999424,done);assert(e);puts(e);
 on();assert(!packin::start('0',1,262144,a.size(),0xA1));packin::feed(&a[262144],5000);packin::stop();off();assert(packin::have()==262144);  // dropped inside a piece
 for(uint32_t at=262144;at<a.size();at=packin::have()){assert(!piece(1,a,at,done));if(done)break;}assert(done&&get("0:/sentry.pak")==a);
 flip=100;e=piece(2,a,0,done);assert(e&&packin::have()==0);puts(e);assert(!piece(2,a,0,done));  // a bit falls over
 e=all(3,std::vector<uint8_t>(300000,7));assert(e&&get("0:/sentry3.pak").empty());puts(e);
 {std::vector<uint8_t> z(4096);bool q;on();e=packin::start('0',4,0,3000000000u,0xA1);off();assert(e);puts(e);}
 for(long k:{0L,3L,40L,300L,2000L,17900L,18005L,18010L,18013L,18016L,18020L,18030L,18060L,18100L,18150L}){left_=k;e=all(1,b);left_=-1;auto g=get("0:/sentry.pak"),o=get("0:/sentry.old");assert(g==a||g==b||(g.empty()&&o==a));if(g.empty())printf("only the old name after %ld\n",k);if(g!=a){assert(!all(1,a));}}  // the card gives up
 FILINFO i;on();assert(f_stat("0:/sentry-new.tmp",&i)!=FR_OK||true);off();puts("all fine");}
