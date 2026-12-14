"""Run with a Meshtastic git clone and Nanopb 0.4.9.1 directory."""
from pathlib import Path
import re,subprocess,sys,tempfile
here=Path(__file__).resolve().parent
repo,pb=map(lambda s:Path(s).resolve(),sys.argv[1:])
pin='ca22ccb31a82adc0a566f3bddb49dd9388093d86'
def run(*args):
 subprocess.run(args,cwd=w,check=True,timeout=60)
def function(s,name):
 return re.search('^bool '+name+r'\(.*?\n\}',s,re.M|re.S).group()
with tempfile.TemporaryDirectory() as tmp:
 w=Path(tmp)
 files=['src/SafeFile.h','src/SafeFile.cpp','src/mesh/NodeDB.cpp','src/mesh/mesh-pb-constants.cpp']
 run('git','-C',repo,'archive','-o',w/'sources.tar',pin,*files)
 flags=['-I'+str(pb),'-fsanitize=undefined','-fno-sanitize-recover=all']
 run('gcc',*flags,'-c',pb/'pb_encode.c',pb/'pb_common.c')
 for stage in [(),('encode',),('length',),('size',),('encode','length','size')]:
  run('tar','xf','sources.tar')
  for name in stage:run('git','apply','--whitespace=error',here/(name+'.patch'))
  h,c,db,cb=[(w/p).read_text() for p in files]
  parts=[(here/'fixture.h').read_text(),re.sub('^#include.*$|^#pragma once','',h+'\n'+c,flags=re.M),function(cb,'writecb'),function(db,'NodeDB::saveProto'),(here/'test.cpp').read_text()]
  parts+=[(here/'segments.h').read_text()]
  parts+=[function(db,'NodeDB::'+n) for n in ['backupPreferences','saveNodeDatabaseToDisk','saveToDiskNoRetry']]
  parts+=['} int main(){checkFiles();segments::check();}']
  (w/'probe.cpp').write_text('\n'.join(parts))
  run('g++','-std=c++17',*flags,*['-D'+n.upper()+'='+str(int(n in stage)) for n in ['encode','length','size']],'probe.cpp','pb_encode.o','pb_common.o','-o','probe')
  print(stage or 'original',flush=True)
  run('./probe')
