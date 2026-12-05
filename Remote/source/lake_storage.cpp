#include "lake_storage.h"
#include "boat_state.h"
#include <SD.h>
#include <cstring>
#include <cstdio>
static uint8_t active = 0;
static bool ready = false;
// Build the SD root directory for a numbered lake profile.
static String root(uint8_t n) {
    char path[16];
    snprintf(path,sizeof(path),"/Lake_%02u",(unsigned)n+1);
    return String(path);
}
// Ensure a lake profile directory exists, creating it only when needed.
static bool ensure(uint8_t n) {
    String p=root(n);
    return SD.exists(p.c_str()) || SD.mkdir(p.c_str());
}
// Read and validate a two-byte lake selector with its inverted-byte integrity check.
static bool readSelection(const char *path,uint8_t &n) {
    File f=SD.open(path,FILE_READ);
    if(!f || f.size()!=2) return false;
    int a=f.read(), c=f.read(); f.close();
    if(a<0 || a>=LAKE_COUNT || c!=(a^0xff)) return false;
    n=(uint8_t)a; return true;
}
// Initialize lake storage, create profile directories, and recover the active selector from backup.
bool lakeStorage_begin(bool sdReady) {
    ready=false; active=0;
    if(!sdReady || SD.cardType()==CARD_NONE) return false;
    for(uint8_t i=0;i<LAKE_COUNT;++i) if(!ensure(i)) return false;
    if(!readSelection("/active_lake.bin",active)) {
        if(!readSelection("/active_lake.bak",active) &&
           (SD.exists("/active_lake.bin") || SD.exists("/active_lake.bak"))) return false;
    }
    ready=true; return true;
}
// Return the in-memory active lake profile index.
uint8_t lakeStorage_active(){return active;}
// Report whether storage was initialized and the SD card remains present.
bool lakeStorage_ready(){return ready && SD.cardType()!=CARD_NONE;}
// Resolve an absolute profile-relative path while rejecting traversal and unavailable storage.
String lakeStorage_path(const char *relative){
    if(!lakeStorage_ready() || !relative || relative[0]!='/' || strstr(relative,"..")) return String();
    return root(active)+relative;
}
// Switch active profiles only with confirmed STOP, manual mode, idle motors and healthy radio.
bool lakeStorage_select(uint8_t n){
    if(!lakeStorage_ready() || n>=LAKE_COUNT || boatState.mode!=MODE_MANUAL ||
       !boatState.emergencyStop || !boatState.emergencyStopConfirmed ||
       !boatState.radioConnected || boatState.motorLeftActive || boatState.motorRightActive ||
       boatState.failsafeActive) return false;
    if(n==active) return true;
    const char *tmp="/active_lake.tmp", *dst="/active_lake.bin", *bak="/active_lake.bak";
    if(SD.exists(tmp)&&!SD.remove(tmp))return false;
    File f=SD.open(tmp,FILE_WRITE); if(!f) return false;
    uint8_t bytes[2]={n,(uint8_t)(n^0xff)};
    size_t count=f.write(bytes,2); f.flush(); f.close();
    uint8_t check;
    if(count!=2 || !readSelection(tmp,check) || check!=n) return false;
    if(SD.exists(dst)){
        uint8_t old;
        if(!readSelection(dst,old)) { if(!SD.remove(dst)) return false; }
        else {
            if(SD.exists(bak) && !SD.remove(bak)) return false;
            if(!SD.rename(dst,bak)) return false;
        }
    }
    // Preserve the implicit initial selection if the first promotion fails.
    if(!SD.exists(dst)&&!SD.exists(bak)){
        File backup=SD.open(bak,FILE_WRITE);if(!backup)return false;
        uint8_t prior[2]={active,(uint8_t)(active^0xff)};
        size_t nbytes=backup.write(prior,2);backup.flush();backup.close();
        if(nbytes!=2||!readSelection(bak,check)||check!=active)return false;
    }
    if(!SD.rename(tmp,dst)) return false;
    active=n; return true;
}

// Resolve the active map slot from primary/backup selectors, defaulting to slot zero only if absent.
static bool mapSlot(uint8_t &slot) {
    if(!lakeStorage_ready()) return false;
    String current=lakeStorage_path("/map_slot.bin"), backup=lakeStorage_path("/map_slot.bak");
    if(readSelection(current.c_str(),slot) && slot<2) return true;
    if(readSelection(backup.c_str(),slot) && slot<2) return true;
    if(SD.exists(current.c_str()) || SD.exists(backup.c_str())) return false;
    slot=0; return true;
}
// Build the directory path for a selected map slot inside the active lake profile.
static String mapRoot(uint8_t slot) {return lakeStorage_path(slot==0?"/maps":"/maps-alt");}
// Return the currently active map directory, or an empty string when its selector is invalid.
String lakeStorage_mapRoot(){uint8_t slot;return mapSlot(slot)?mapRoot(slot):String();}
// Return the inactive map directory used to stage an atomic map-pack replacement.
String lakeStorage_mapStage(){uint8_t slot;return mapSlot(slot)?mapRoot(1-slot):String();}
// Create each missing directory component of a validated absolute SD path.
bool lakeStorage_makeDirectories(const char *path){
    if(!lakeStorage_ready() || !path || path[0]!='/') return false;
    String dir(path);
    for(unsigned int i=1;i<=dir.length();++i){
        if(i!=dir.length() && dir[i]!='/')continue;
        String p=dir.substring(0,i);
        if(!SD.exists(p.c_str()) && !SD.mkdir(p.c_str())) return false;
    }
    return true;
}
// Promote a staged map slot by verifying its selector and preserving the previous active slot.
bool lakeStorage_commitMap(const String &stagedRoot){
    uint8_t old; if(!mapSlot(old) || stagedRoot!=mapRoot(1-old))return false;
    uint8_t next=1-old, check;
    String dst=lakeStorage_path("/map_slot.bin"), tmp=lakeStorage_path("/map_slot.tmp"), bak=lakeStorage_path("/map_slot.bak");
    if(SD.exists(tmp.c_str())&&!SD.remove(tmp.c_str()))return false;
    File out=SD.open(tmp.c_str(),FILE_WRITE);if(!out)return false;
    uint8_t bytes[2]={next,(uint8_t)(next^0xff)};
    size_t written=out.write(bytes,2);out.flush();out.close();
    if(written!=2||!readSelection(tmp.c_str(),check)||check!=next)return false;
    // Ensure recovery points to the old slot, including the initial implicit slot 0.
    if(!readSelection(bak.c_str(),check)||check!=old){
        if(SD.exists(bak.c_str())&&!SD.remove(bak.c_str()))return false;
        File backup=SD.open(bak.c_str(),FILE_WRITE);if(!backup)return false;
        uint8_t prior[2]={old,(uint8_t)(old^0xff)};
        size_t n=backup.write(prior,2);backup.flush();backup.close();
        if(n!=2||!readSelection(bak.c_str(),check)||check!=old)return false;
    }
    if(SD.exists(dst.c_str())&&!SD.remove(dst.c_str()))return false;
    return SD.rename(tmp.c_str(),dst.c_str());
}

struct LakeNameRecord { char name[LAKE_NAME_BYTES]; uint32_t checksum; };
// Compute the fixed-width FNV-1a checksum used to detect damaged lake-name records.
static uint32_t nameChecksum(const char *data){
    uint32_t h=2166136261UL;
    for(size_t i=0;i<LAKE_NAME_BYTES;++i){h^=(uint8_t)data[i];h*=16777619UL;}
    return h;
}
// Read a complete lake-name record and reject empty, unterminated or checksum-invalid contents.
static bool readName(const String &path,LakeNameRecord &r){
    File f=SD.open(path.c_str(),FILE_READ);
    if(!f)return false;
    bool ok=f.size()==sizeof(r)&&f.read(reinterpret_cast<uint8_t*>(&r),sizeof(r))==sizeof(r);
    f.close();
    return ok&&r.name[0]&&memchr(r.name,0,sizeof(r.name))&&r.checksum==nameChecksum(r.name);
}
// Return the saved profile name, a default name for a new profile, or false for damaged storage.
bool lakeStorage_getName(uint8_t lake,char *name,size_t capacity){
    if(!name||!capacity||lake>=LAKE_COUNT)return false;
    snprintf(name,capacity,"Lake %02u",(unsigned)lake+1);
    if(!lakeStorage_ready())return false;
    LakeNameRecord r={};
    if(readName(root(lake)+"/name.bin",r)||readName(root(lake)+"/name.bak",r)){
        snprintf(name,capacity,"%s",r.name);return true;
    }
    return !SD.exists((root(lake)+"/name.bin").c_str())&&!SD.exists((root(lake)+"/name.bak").c_str());
}
// Validate and atomically replace a profile name while keeping a readable previous copy as backup.
bool lakeStorage_setName(uint8_t lake,const char *name){
    if(!lakeStorage_ready()||lake>=LAKE_COUNT||!name)return false;
    size_t n=strlen(name);if(!n||n>=LAKE_NAME_BYTES)return false;
    bool nonSpace=false;
    for(size_t i=0;i<n;++i){uint8_t c=(uint8_t)name[i];if(c<32||c==127)return false;if(c!=' ')nonSpace=true;}
    if(!nonSpace)return false;
    LakeNameRecord r={};memcpy(r.name,name,n);r.checksum=nameChecksum(r.name);
    String base=root(lake),tmp=base+"/name.tmp",dst=base+"/name.bin",bak=base+"/name.bak";
    if(SD.exists(tmp.c_str())&&!SD.remove(tmp.c_str()))return false;
    File out=SD.open(tmp.c_str(),FILE_WRITE);if(!out)return false;
    size_t bytes=out.write(reinterpret_cast<const uint8_t*>(&r),sizeof(r));out.flush();out.close();
    LakeNameRecord check={};if(bytes!=sizeof(r)||!readName(tmp,check)||strcmp(check.name,name)!=0)return false;
    if(SD.exists(dst.c_str())){
        if(readName(dst,check)){
            if(SD.exists(bak.c_str())&&!SD.remove(bak.c_str()))return false;
            if(!SD.rename(dst.c_str(),bak.c_str()))return false;
        }else if(!SD.remove(dst.c_str()))return false;
    }
    return SD.rename(tmp.c_str(),dst.c_str());
}

// Refresh the map selector backup before import so interrupted replacement retains the active map.
bool lakeStorage_prepareMapStage(){
    uint8_t activeSlot,check;
    if(!mapSlot(activeSlot))return false;
    String dst=lakeStorage_path("/map_slot.bin"),bak=lakeStorage_path("/map_slot.bak");
    // If neither record exists, keep the implicit first slot (and legacy fallback).
    if(!SD.exists(dst.c_str())&&!SD.exists(bak.c_str()))return true;
    if(readSelection(bak.c_str(),check)&&check==activeSlot)return true;
    // Only replace backup while a valid active selector still exists.
    if(!readSelection(dst.c_str(),check)||check!=activeSlot)return false;
    if(SD.exists(bak.c_str())&&!SD.remove(bak.c_str()))return false;
    File out=SD.open(bak.c_str(),FILE_WRITE);if(!out)return false;
    uint8_t bytes[2]={activeSlot,(uint8_t)(activeSlot^0xff)};
    size_t n=out.write(bytes,2);out.flush();out.close();
    return n==2&&readSelection(bak.c_str(),check)&&check==activeSlot;
}

// Read a persisted map zoom value and validate its allowed range and complement byte.
static bool readZoom(const String &path,uint8_t &zoom){
 File f=SD.open(path.c_str(),FILE_READ);if(!f||f.size()!=2)return false;
 int z=f.read(),v=f.read();f.close();if(z<5||z>19||v!=(z^0xff))return false;
 zoom=(uint8_t)z;return true;
}
// Return the persisted zoom, falling back to backup and then the default zoom level.
uint8_t lakeStorage_getZoom(){
 uint8_t zoom=15;
 if(lakeStorage_ready()&&!readZoom(lakeStorage_path("/zoom.bin"),zoom))readZoom(lakeStorage_path("/zoom.bak"),zoom);
 return zoom;
}
// Persist a supported zoom value through a verified temporary file and rotate the previous value.
bool lakeStorage_setZoom(uint8_t zoom){
 if(!lakeStorage_ready()||zoom<5||zoom>19)return false;
 String dst=lakeStorage_path("/zoom.bin"),bak=lakeStorage_path("/zoom.bak"),tmp=lakeStorage_path("/zoom.tmp");
 if(SD.exists(tmp.c_str())&&!SD.remove(tmp.c_str()))return false;
 File out=SD.open(tmp.c_str(),FILE_WRITE);if(!out)return false;
 uint8_t data[2]={zoom,(uint8_t)(zoom^0xff)},check;size_t n=out.write(data,2);out.flush();out.close();
 if(n!=2||!readZoom(tmp,check)||check!=zoom)return false;
 if(SD.exists(dst.c_str())){
  if(readZoom(dst,check)){
   if(SD.exists(bak.c_str())&&!SD.remove(bak.c_str()))return false;
   if(!SD.rename(dst.c_str(),bak.c_str()))return false;
  }else if(!SD.remove(dst.c_str()))return false;
 }
 return SD.rename(tmp.c_str(),dst.c_str());
}
