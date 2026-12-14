// Field Huddle Engineering | Borys Kindrat | GPL-3.0-only
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <initializer_list>
#include "meshtastic/deviceonly.pb.h"
#if DEV
#include "meshtastic/deviceonly_legacy.pb.h"
#endif
#include <pb_decode.h>
#include <pb_encode.h>
#define LOG_WARN(...) ((void)0)
#define LOG_ERROR(...) ((void)0)
#define LOG_DEBUG(...) ((void)0)
#define LOG_INFO(...) ((void)0)
#define RECORD_CRITICALERROR(...) ((void)0)
#ifndef FILE_O_READ
#define FILE_O_READ 0
#endif
bool meshtastic_NodeDatabase_callback(pb_istream_t *, pb_ostream_t *, const pb_field_t *) {abort();}
#if DEV
bool meshtastic_NodeDatabase_Legacy_callback(pb_istream_t *, pb_ostream_t *, const pb_field_t *) {abort();}
#endif
struct Lock {void lock(){} void unlock(){}} lock;
Lock *spiLock=&lock;
namespace concurrency {struct LockGuard {explicit LockGuard(Lock*){}};}
enum meshtastic_AdminMessage_BackupLocation {meshtastic_AdminMessage_BackupLocation_FLASH,meshtastic_AdminMessage_BackupLocation_SD};
meshtastic_DeviceState devicestate{};
auto &owner=devicestate.owner;
meshtastic_LocalConfig config{};
meshtastic_LocalModuleConfig moduleConfig{};
meshtastic_ChannelFile channelFile{};
struct Channels {bool ensureLicensedOperation(){return false;} void onConfigChanged(){}} channels;
void refreshCommittedLoraSlot(){}
const char *deviceStateFileName="state",*configFileName="config",*channelFileName="channels",*backupFileName="backup";
int formats,writes;
bool existsBackup,openBackup,canSave;
std::string bytes;
struct File {
    bool valid;
    std::string data;
    explicit operator bool()const{return valid;}
    void close(){}
    int read(){uint8_t c; return read(&c,1)?int(c):EOF;}
    int read(uint8_t *buf,size_t n){n=std::min(n,data.size());memcpy(buf,data.data(),n);data.erase(0,n);return int(n);}
    int available(){return int(data.size());}
};
struct Adapter {
    bool exists(std::string p){return p=="backup"?existsBackup:p!="channels";}
    File open(std::string p,const void *){
        if(p=="backup")return {openBackup,bytes};
        if(p=="config")return {true,std::string(1,'\0')};
        return {p != "channels",""};
    }
    bool format(){++formats;return true;}
} FSCom;
bool powerHAL_isPowerLevelSafe(){return true;}
void delay(int){}
struct NodeDB {
    LoadFileResult loadProto(const char*,size_t,size_t,const pb_msgdesc_t*,void*);
    bool restorePreferences(meshtastic_AdminMessage_BackupLocation,int);
    bool saveToDisk(int);
    bool saveToDiskNoRetry(int){++writes;return canSave;}
};
