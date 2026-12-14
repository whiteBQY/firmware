#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <pb_encode.h>
#define FSCom fs
#define FILE_O_READ "rb"
#define FILE_O_WRITE "wb"
#define LOG_ERROR(...) ((void)0)
#define LOG_INFO(...) ((void)0)
#define LOG_WARN(...) ((void)0)
#define LOG_DEBUG(...) ((void)0)
#define MESHTASTIC_EXCLUDE_PKI 1
using String=std::string;
struct Print {virtual size_t write(uint8_t)=0; virtual size_t write(const uint8_t*,size_t)=0;};
struct Lock { void lock(){} void unlock(){} } lock, satelliteMutex;
Lock *spiLock=&lock;
namespace concurrency {struct LockGuard{explicit LockGuard(Lock*){}};}
struct File{
 FILE *p=nullptr;
 operator bool()const{return p!=nullptr;}
 void close(){if(p)fclose(p);p=nullptr;}
 int read(){return fgetc(p);}
 size_t write(uint8_t c){return write(&c,1);}
 size_t write(const uint8_t*b,size_t n){return fwrite(b,1,n,p);}
};
bool shorten=false,failRename=false;
struct Storage{
 void mkdir(const char*){}
 bool exists(const char*p){return std::filesystem::exists(p);}
 bool remove(const char*p){return std::remove(p)==0;}
 File open(const char*p,const char*m){
  if(shorten && *m=='r')std::filesystem::resize_file(p,1);
  return {fopen(p,m)};
 }
}fs;
bool renameFile(const char*a,const char*b){return !failRename && std::rename(a,b)==0;}
bool powerHAL_isPowerLevelSafe(){return true;}
bool isRadioProfileFile(const char*){return false;}
bool bootInitializationInProgress,configLoadComplete,configDecodeFailed;
bool shouldDeferBootPersistence(bool,bool,bool){return false;}
struct Data{uint32_t x,y;};
#define Data_FIELDLIST(X,a) X(a, STATIC, SINGULAR, UINT32, x, 1) X(a, STATIC, SINGULAR, UINT32, y, 2)
#define Data_CALLBACK NULL
#define Data_DEFAULT NULL
PB_BIND(Data, Data, AUTO)
struct NodeDB{
 bool saveProto(const char*,size_t,const pb_msgdesc_t*,const void*,bool=true);
 bool saveNodeDatabaseToDisk();
 bool backupPreferences(int);
 bool saveToDiskNoRetry(int);
 bool saveChannelsToDisk();
 bool saveDeviceStateToDisk();
 void armNodeDatabaseEncodeSources(){}
 void disarmNodeDatabaseEncodeSources(){}
};
