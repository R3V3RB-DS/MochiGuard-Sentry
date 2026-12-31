// card.cpp itself, with FatFs on a pretend card: the logs, their older halves, downloading, a full or broken card
#include <Arduino.h>
#define main packin_main
#include "t.cpp"
#undef main
#include "app.h"
#include "around.h"
#include "bootguard.h"
#include "card.h"
#include "core/clock.h"
#include "sd_diskio.h"
App app; uint64_t hostMicros=200000000; time_t hostClock=1767170000; HostSerial Serial; HostEsp ESP;
static std::vector<around::Item> items;
namespace around{void unnoted(bool(*fn)(const Item&)){while(!items.empty()){if(!fn(items.back()))return;items.pop_back();}}}
namespace bootguard{void alive(){}}
uint8_t sdcard_init(uint8_t,SPIClass*,int){return 0;}uint8_t sdcard_uninit(uint8_t){return 0;}uint8_t sdcard_unmount(uint8_t){f_mount(nullptr,"0:",0);return 0;}
static std::string down(bool found){uint32_t b;std::string s;if(!card::open(b,found))return s;uint8_t t[700];int n;while((n=card::read(t,700))>0)s.append((char*)t,n);card::close();assert(s.size()==b);return s;}
static size_t lines(const std::string&s){size_t n=0;for(char c:s)n+=c=='\n';return n;}
int main(){static BYTE w[65536];MKFS_PARM m={FM_FAT32,0,0,0,4096};assert(f_mkfs("0:",&m,w,sizeof w)==FR_OK);
 card::begin(true);assert(down(true).empty());
 auto add=[&](int n){for(int i=0;i<n;i++){around::Item it;snprintf(it.name,33,"Thing %d",i);it.rssi=-50;items.push_back(it);}};
 for(int r=0;r<50;r++){add(40);card::flush();assert(items.empty());}
 auto s=down(true);assert(lines(s)==2001);printf("%s",s.substr(0,240).c_str());
 mc::Event e;e.threat=mc::Threat::Flipper;for(int r=0;r<30;r++){uint8_t b[6]={2,1,1,1,1,uint8_t(r)};e.mac=mc::Mac(b);app.alerts.tick(r*100000+1,1767170000+r*100);app.alerts.report(e);card::flush();}
 s=down(false);assert(lines(s)==31);
 auto&st=card::check();assert(st.present&&!st.full&&st.freeMb>1000&&st.found==down(true).size());printf("%u MB free\n",st.freeMb);
 {auto a=file(3000,0xA1,1);on();FIL f;UINT g;f_open(&f,"0:/sentry.pak",FA_CREATE_ALWAYS|FA_WRITE);f_write(&f,a.data(),a.size(),&g);f_close(&f);off();
  assert(card::hold(25000000));card::File p;assert(card::find(0,p)==card::Found::Yes&&p.pieces==1);std::vector<uint8_t>b(a.size());assert(p.read(0,b.data(),a.size()/512)&&b==a);
  add(3);card::flush();assert(items.empty()&&p.read(0,b.data(),a.size()/512)&&b==a);assert(card::find(3,p)==card::Found::No);card::release();}
 // the diary of feelings: its own file, a heading once, and gone when someone deletes it. The words for the cat are found like a card file
 {const char*l="\"2026-12-31\",\"12:00\",\"Good\"\r\n";for(int k=0;k<300;k++)assert(card::diary(l,uint32_t(strlen(l))));on();FILINFO i;assert(f_stat("0:/mochiguard-feelings.csv",&i)==FR_OK&&i.fsize==strlen(mc::kDiaryHead)+300*strlen(l));
  auto a=file(100,0xB2,1);FIL f;UINT g;f_open(&f,"0:/words.pak",FA_CREATE_ALWAYS|FA_WRITE);f_write(&f,a.data(),a.size(),&g);f_close(&f);off();
  assert(card::hold(25000000));card::File p;assert(card::find(card::kWords,p)==card::Found::Yes);card::release();
  assert(card::eraseDiary());on();assert(f_stat("0:/mochiguard-feelings.csv",&i)!=FR_OK&&f_stat("0:/words.pak",&i)==FR_OK);off();
  left_=2;card::diary(l,uint32_t(strlen(l)));left_=-1;assert(card::diary(l,uint32_t(strlen(l)))&&card::eraseDiary());}
 for(long k=0;k<8;k++){left_=k;add(5);card::flush();left_=-1;items.clear();add(1);card::flush();assert(items.empty()&&card::check().present&&down(true).size()>100000);}  // a card that fails for a moment
 for(int r=0;r<8000;r++){add(40);card::flush();if(r%500==0)d.size();}                                                        // past 20 MB: the older half moves away
 on();FILINFO i;assert(f_stat("0:/mochiguard-found-old.csv",&i)==FR_OK&&i.fsize>20000000);off();
 assert(card::erase()&&down(true).empty()&&down(false).empty());puts("the card is fine");}
