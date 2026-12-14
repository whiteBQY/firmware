"""Linux host replay. Usage: python3 run.py FIRMWARE_CLONE NANOPB_0.4.9.1"""
import re,sys,tempfile,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent
if not __debug__: raise RuntimeError('Run without -O to enable checks')
repo,pb=map(lambda x:Path(x).resolve(),sys.argv[1:])
def run(*args):
    return subprocess.check_output(args,cwd=tmp,text=True)
def source(path):
    return run('git','-C',repo,'show',ref+':src/'+path)
def function(src,name):
    return re.search('^'+re.escape(name)+r'\(.*?\n\}',src,re.S|re.M).group()
refs=['54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb','ca22ccb31a82adc0a566f3bddb49dd9388093d86']
for dev,ref in enumerate(refs):
  with tempfile.TemporaryDirectory() as work:
    tmp=Path(work)
    flags=['-I'+str(pb),'-Isrc/mesh/generated','-DPB_ENABLE_MALLOC=1','-DPB_VALIDATE_UTF8=1','-fsanitize=undefined','-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections']
    run('git','-C',repo,'archive','-o',tmp/'generated.tar',ref,'src/mesh/generated')
    run('tar','xf','generated.tar')
    run('gcc',*flags,'-c',*(pb/('pb_'+k+'.c') for k in ['common','decode','encode']))
    run('g++','-std=c++17',*flags,'-c',*sorted(tmp.glob('src/mesh/generated/meshtastic/*.pb.cpp')))
    header=source('mesh/NodeDB.h')
    enum=re.search(r'enum LoadFileResult\s*\{.*?\};',header,re.S).group()
    defs='\n'.join(re.findall(r'^#define (?:DEVICESTATE_(?:CUR|MIN)_VER|SEGMENT_\w+) .*$',header,re.M))
    cpp=tmp/'src/mesh/NodeDB.cpp'
    cpp.write_text(source('mesh/NodeDB.cpp'))
    stages=[('stock',None),('restore','restore.patch')]
    if dev: stages.extend([('both','format.patch'),('presence','presence.patch'),('minimum','minimum.patch')])
    for stage,patch in stages:
        if patch:run('git','apply','--whitespace=error',here/patch)
        src=cpp.read_text()

        funcs=[function(source('mesh/mesh-pb-constants.cpp'),'bool readcb'),function(src,'LoadFileResult NodeDB::loadProto')]
        if dev:funcs.extend([function(source('FSCommon.cpp'),'bool fsFormat'),function(src,'static bool filesystemStillReadable')])
        funcs.extend(function(src,'bool NodeDB::'+n) for n in ['saveToDisk','restorePreferences'])
        for arch,backend in [('esp32','LittleFS'),('nrf52','InternalFS')]:
            macro=re.search(r'^#define ARCH_\w+',source('platform/'+arch+'/architecture.h'),re.M).group()
            fs='\n'.join(l for l in source('FSCommon.h').splitlines() if not l.startswith(('#include','#pragma','using namespace')))
            selected=subprocess.check_output(['g++','-E','-dM','-x','c++','-'],input=macro+'\n'+fs,text=True)
            assert '#define FSCom '+backend+'\n' in selected
            macros='\n'.join(l for l in selected.splitlines() if l.startswith(('#define FSCom ','#define FILE_O_READ ')))
            (tmp/'test.cpp').write_text('\n'.join([macro,macros,defs,enum,(here/'fixture.h').read_text(),*funcs,(here/'main.h').read_text()]))
            opt={'DEV':dev,'RESTORE_FIX':stage!='stock','FORMAT_FIX':stage in ['both','presence','minimum'],'PRESENCE':stage in ['presence','minimum'],'EXTRA':stage=='minimum','NRF':arch=='nrf52'}
            run('g++','-std=c++17',*flags,*[f'-D{k}={int(v)}' for k,v in opt.items()],'test.cpp',*tmp.glob('*.o'),'-Wl,--gc-sections','-o','test')
            print(ref[:7],arch,backend,stage,run('./test').strip(),flush=True)
