#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <climits>
#include <initializer_list>
#define LOG_ERROR(...) ((void)0)
#define LOG_DEBUG(...) ((void)0)
constexpr int32_t kAdvertisingRetryMs=1000;
constexpr int MESH_SERVICE_UUID=1;
std::atomic<bool> pendingStartAdvertising{false},bleDraining{false};
bool synced=true,connected=false,active=true,emitDisconnect=false,advertising=false;
unsigned attempts=0, failures=0, badGap=0;
bool ble_hs_synced(){return synced;}
const char*getDeviceName(){return "test";}
struct BLEAdvertisementData{void setName(const char*){}};
struct BLEAdvertising{
    void stop(){if(!synced||!active||bleDraining)++badGap;advertising=false;}
    bool isAdvertising(){return advertising;}
    void reset(){}
    void addServiceUUID(int){}
    void setScanResponseData(BLEAdvertisementData){}
    void setMinPreferred(int){}
    void setMaxPreferred(int){}
    bool start(int){
        ++attempts;
        if(!synced||!active||bleDraining)++badGap;
        if(emitDisconnect){pendingStartAdvertising=true;emitDisconnect=false;}
        if(failures){--failures;return false;}
        if(!synced||!active||bleDraining)return false;
        advertising=true;
        return true;
    }
} adv;
struct BLEDevice{static BLEAdvertising*getAdvertising(){return &adv;}};
struct NimbleBluetooth {
    void startAdvertising();
    void setup();
    void setupService(){}
    bool isActive(){return active;}
} ble,*nimbleBluetooth=&ble;
struct BluetoothPhoneAPI {
    int32_t scheduled=INT32_MAX;
    bool checkIsConnected(){return connected;}
    bool runOnceHasWorkToDo(){return false;}
    void runOnceHandleFromPhoneQueue(){}
    void runOnceHandleToPhoneQueue(){}
    void setIntervalFromNow(int32_t n){scheduled=n;}
    // WORKER
} worker,*bluetoothPhoneAPI=&worker;
// ADVERTISING
void NimbleBluetooth::setup(){
// INITIAL
void reset(){
    pendingStartAdvertising=false;bleDraining=false;
    synced=active=true;connected=emitDisconnect=advertising=false;
    attempts=failures=badGap=0;worker.scheduled=INT32_MAX;
}
int main(){
    unsigned cases=0,stranded=0,unsafe=0,redundant=0;
    // A single failed start through four consecutive failures, then recovery.
    for(unsigned initialFailures:{0u,1u,2u,4u,8u,16u}){
        for(bool startAtSetup:{false,true}){
            reset();failures=initialFailures;
            if(startAtSetup)ble.setup();
            else pendingStartAdvertising=true;
            int32_t delay=startAtSetup?worker.scheduled:worker.runOnce();
            unsigned steps=0;
            while(!advertising && delay!=INT32_MAX && steps++<20){
                assert(delay>=0 && delay<=1000);
                delay=worker.runOnce();
            }
            stranded+=!advertising;
            if(PATCHED){assert(advertising);assert(attempts==initialFailures+1);assert(!pendingStartAdvertising);assert(delay==INT32_MAX);}
            ++cases;
        }
    }
    // Wait for the host to resync; never call GAP while unsynced on the worker.
    reset();synced=false;pendingStartAdvertising=true;
    assert(worker.runOnce()==200);assert(attempts==0);synced=true;
    assert(worker.runOnce()==INT32_MAX);assert(advertising);++cases;
    // Stop retrying when BLE inactive or intentionally draining, or when a connection already exists.
    for(int state:{0,1,2}){
        reset();pendingStartAdvertising=true;
        if(state==0)active=false;
        if(state==1)bleDraining=true;
        if(state==2)connected=true;
        int32_t delay=worker.runOnce();
        unsafe+=badGap!=0;
        if(PATCHED){assert(attempts==0);assert(!pendingStartAdvertising);assert(delay==INT32_MAX);}
        ++cases;
    }
    // Disconnect notification arriving while the worker is starting advertising.
    reset();pendingStartAdvertising=true;emitDisconnect=true;
    int32_t delay=worker.runOnce();
    if(PATCHED){assert(delay==0);assert(pendingStartAdvertising);assert(worker.runOnce()==INT32_MAX);}
    ++cases;
    // A host-sync callback may have already resumed advertising before the queued worker runs.
    for (bool initialSetup:{false,true}) {
        reset();advertising=true;
        if(initialSetup)ble.setup();
        else {pendingStartAdvertising=true;worker.runOnce();}
        redundant+=attempts!=0;
        if(PATCHED){assert(advertising);assert(attempts==0);assert(!pendingStartAdvertising);}
        ++cases;
    }
    // While a retry is pending, a new link or intentional shutdown must stop further attempts.
    for(int state:{0,1,2}){
        reset();failures=1;pendingStartAdvertising=true;
        auto first=worker.runOnce();
        if(state==0) active=false;
        if(state==1) bleDraining=true;
        if(state==2) connected=true;
        if(PATCHED){assert(first==1000);assert(pendingStartAdvertising);}
        assert(worker.runOnce()==INT32_MAX);
        assert(attempts==1);assert(!pendingStartAdvertising);
        ++cases;
    }
    // A persistently failing stack must not enter a busy spin.
    reset();failures=100;pendingStartAdvertising=true;
    for(int i=0;i<10;i++){
        auto d=worker.runOnce();
        if(PATCHED){assert(d==1000);assert(pendingStartAdvertising);}
        else assert(d==INT32_MAX);
    }
    assert(attempts==(PATCHED?10u:1u));++cases;
    printf("patched=%d cases=%u stranded_after_transient=%u attempts_while_inactive_or_draining=%u redundant_restarts=%u\n",PATCHED,cases,stranded,unsafe,redundant);
    if(PATCHED){assert(!stranded);assert(!unsafe);assert(!redundant);}
    else {assert(stranded==10);assert(unsafe==2);assert(redundant==2);}
}
