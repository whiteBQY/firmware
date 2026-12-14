static std::string encode(unsigned version, bool complete=true){
    meshtastic_BackupPreferences b{};
    b.version=DEVICESTATE_CUR_VER;
    b.has_owner=b.has_config=b.has_module_config=true;
    b.has_channels=complete;
    b.config.version=b.module_config.version=b.channels.version=version;
    uint8_t buf[4096]{};
    auto o=pb_ostream_from_buffer(buf,sizeof buf);
    assert(pb_encode(&o,meshtastic_BackupPreferences_fields,&b));
    return std::string((char*)buf,o.bytes_written);
}
int main(){
    NodeDB db;
    const int mask=SEGMENT_CONFIG|SEGMENT_MODULECONFIG|SEGMENT_DEVICESTATE|SEGMENT_CHANNELS;
    for(int i=0;i<6;++i){
        existsBackup=i!=0; openBackup=i!=1; canSave=true;
        bytes=i==2?std::string(1,char(0x80)):encode(i==4?23:24,i!=3);
        config.version=moduleConfig.version=channelFile.version=42;
        owner.id[0]='x'; writes=formats=0;
        if (i==1 || i==2){
            meshtastic_BackupPreferences probe{};
            auto result=db.loadProto(backupFileName,meshtastic_BackupPreferences_size,sizeof probe,&meshtastic_BackupPreferences_msg,&probe);
            assert(result==(i==1?OTHER_FAILURE:DECODE_FAILED));
        }
        bool ok=db.restorePreferences(meshtastic_AdminMessage_BackupLocation_FLASH,mask);
        bool expected=i==5 || (i>0 && i<3 && !RESTORE_FIX) || (i==3 && !PRESENCE) || (i==4 && !EXTRA);
        assert(ok==expected && writes==int(expected) && !formats);
        if(!expected) assert(config.version==42 && moduleConfig.version==42 && channelFile.version==42 && owner.id[0]=='x');
        else assert(config.version!=42 && owner.id[0]!='x');
        printf("%d",ok);
    }
    canSave=false; formats=writes=0;
    assert(!db.saveToDisk(SEGMENT_CONFIG));
    assert(formats==(DEV ? !FORMAT_FIX : NRF));
    assert(writes==(DEV?3+formats:2));
    printf(" format=%d writes=%d\n",formats,writes);
}
