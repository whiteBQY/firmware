"""Exercise the actual NimBLE restart worker and advertisement setup in a host fixture."""
import pathlib, re, subprocess, sys, tempfile
root=pathlib.Path(sys.argv[1]).resolve()
here=pathlib.Path(__file__).resolve().parent
pins={'src/nimble/NimbleBluetooth.cpp':'b5a33769654b343eafce7575d05efc2ed3512e8e',
      'src/nimble/NimbleBluetooth.h':'dad0a8c98531c0c1db40e7792dee82bc99f6b4e8'}
with tempfile.TemporaryDirectory() as d:
    w=pathlib.Path(d)
    for name,sha in pins.items():
        path=root/name
        if subprocess.check_output(['git','hash-object',path],text=True).strip()!=sha:
            raise ValueError('Review changed source '+name)
        target=w/name
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(path.read_bytes())
    for patched in (0,1):
        if patched:
            subprocess.run(['git','apply','--whitespace=error',here/'candidate.patch'],cwd=w,check=True)
        src=(w/'src/nimble/NimbleBluetooth.cpp').read_text()
        header=(w/'src/nimble/NimbleBluetooth.h').read_text()
        run=re.search(r'    virtual int32_t runOnce\(\) override\n    \{.*?^    \}',src,re.S|re.M).group().replace('virtual ','').replace(' override','')
        start=re.search(r'^(?:bool|void) NimbleBluetooth::startAdvertising\(\)\n\{.*?^}',src,re.S|re.M).group()
        init=re.search(r'    setupService\(\);\n.*?^}',src,re.S|re.M).group()
        code=(here/'fixture.cpp').read_text().replace('// WORKER',run).replace('// ADVERTISING',start).replace('// INITIAL',init)
        code=code.replace('void startAdvertising();',re.search(r'(?:void|bool) startAdvertising\(\);',header).group())
        (w/'fixture.cpp').write_text(code)
        subprocess.run(['g++','-std=c++20','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',f'-DPATCHED={patched}','fixture.cpp','-o','fixture'],cwd=w,check=True)
        subprocess.run(['./fixture'],cwd=w,check=True)
