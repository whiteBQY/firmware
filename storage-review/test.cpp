std::string readback(const char*p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
void reset(){std::ofstream("prefs")<<"old";shorten=failRename=false;}
void checkFiles(){
 NodeDB db;Data d{1,2};
 reset();assert(!db.saveProto("prefs",2,&Data_msg,&d));
 bool lost=readback("prefs")!="old";
 printf("encode: old file replaced=%d\n",lost);
 assert(lost==!ENCODE);
 if(ENCODE)assert(!fs.exists("prefs.tmp"));
 reset();assert(db.saveProto("prefs",16,&Data_msg,&d));
 assert(readback("prefs")==std::string("\x08\x01\x10\x02",4));
 reset();failRename=true;assert(!db.saveProto("prefs",16,&Data_msg,&d));assert(readback("prefs")=="old");
 int accepted=0;
 for(int n=0;n<256;n++){
  reset();shorten=true;SafeFile f("prefs",true);uint8_t pair[]={uint8_t(n),uint8_t(n)};
  assert(f.write(7)==1 && f.write(pair,2)==2);
  accepted+=f.close();assert(readback("prefs")== (LENGTH?"old":"\x07"));
 }
 printf("truncated readback accepted=%d/256\n",accepted);assert(accepted==(LENGTH?0:256));
 reset();SafeFile f("prefs",true);assert(f.write(7)==1 && f.close());
}
