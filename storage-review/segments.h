// Deterministic adapter for sizing failures and simulated segment boundaries.
namespace segments {
struct Params {
 bool has_device,has_display,has_lora,has_position,has_power,has_network,has_bluetooth,has_security;
 bool has_canned_message,has_external_notification,has_mqtt,has_range_test,has_serial,has_store_forward,
 has_telemetry,has_neighbor_info,has_detection_sensor,has_ambient_lighting,has_audio,has_paxcounter,
 has_statusmessage,has_traffic_management,has_tak,has_mesh_beacon;
}config,moduleConfig;
int owner,channelFile,lastBackupAttempt;
struct Backup {int version,timestamp;bool has_config,has_module_config,has_channels,has_owner;
 Params config,module_config;int channels,owner;};
using meshtastic_BackupPreferences=Backup;
const Backup meshtastic_BackupPreferences_init_zero{};
enum {DEVICESTATE_CUR_VER=25,SEGMENT_CONFIG=1,SEGMENT_MODULECONFIG=2,SEGMENT_DEVICESTATE=4,
 SEGMENT_CHANNELS=8,SEGMENT_NODEDATABASE=16,meshtastic_LocalConfig_size,meshtastic_LocalModuleConfig_size};
using meshtastic_AdminMessage_BackupLocation=int;
enum {meshtastic_AdminMessage_BackupLocation_FLASH,meshtastic_AdminMessage_BackupLocation_SD};
enum class RTCQuality {RTCQualityDevice};
int getValidTime(RTCQuality,bool){return 1;}
int millis(){return 1;}
int meshtastic_NodeDatabase_fields,meshtastic_BackupPreferences_fields,meshtastic_NodeDatabase_msg,
 meshtastic_BackupPreferences_msg,meshtastic_LocalConfig_msg,meshtastic_LocalModuleConfig_msg;
const char *backupFileName="backup",*configFileName="config",*moduleConfigFileName="module",*nodeDatabaseFileName="db";
struct {std::vector<int> positions,telemetry,environment,status;}nodeDatabase;
struct {bool isBusy(){return false;}}xModem;
bool nodeDatabaseDirty,armed,canSize;
int writes,failAt;
Lock satelliteMutex;
bool pb_get_encoded_size(size_t*out,int,const void*){*out=13;return canSize;}
bool writeSegment(const char*name){
 if(++writes==failAt)return false;
 std::ofstream(name)<<"new";
 return true;
}
struct NodeDB{
 bool saveProto(const char*p,size_t,const int*,const void*,bool=true){return writeSegment(p);}
 bool saveDeviceStateToDisk(){return writeSegment("state");}
 bool saveChannelsToDisk(){return writeSegment("channels");}
 bool saveToDiskNoRetry(int);
 bool backupPreferences(int);
 bool saveNodeDatabaseToDisk();
 void armNodeDatabaseEncodeSources(){armed=true;}
 void disarmNodeDatabaseEncodeSources(){armed=false;}
};
void check(){
 NodeDB db;
 int bad=0;
 for(bool sizing:{false,true})for(bool save:{false,true})for(bool nodes:{false,true}){
  canSize=sizing;writes=0;failAt=save?0:1;nodeDatabaseDirty=true;
  bool ok=nodes?db.saveNodeDatabaseToDisk():db.backupPreferences(0);
  assert(!armed);
  if(!sizing)bad+=writes;
  assert(writes==int(sizing||!SIZE));
  assert(ok==((sizing||!SIZE)&&save));
  if(nodes)assert(nodeDatabaseDirty==!ok);
 }
 printf("write attempts after size failure=%d/4\n",bad);
 int mixed=0;
 for(int cutoff=1;cutoff<=4;cutoff++){
  const char *paths[]={"config","module","channels","state"};
  for(auto p:paths)std::ofstream(p)<<"old";
  writes=0;failAt=cutoff;
  assert(!db.saveToDiskNoRetry(15));
  int changed=0;
  for(auto p:paths)changed+=readback(p)=="new";
  mixed+=changed>0 && changed<4;
 }
 printf("single-pass mixed saves (unresolved)=%d/4\n",mixed);
}
