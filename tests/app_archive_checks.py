from pathlib import Path
import plistlib
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile
import importlib.util

ROOT=Path(__file__).resolve().parents[1]
BUILDER=ROOT/'tools/package_app.py'
spec=importlib.util.spec_from_file_location('package_app',BUILDER)
packager=importlib.util.module_from_spec(spec);spec.loader.exec_module(packager)

def macho(subtype=0,platform=2):
    # Header/load-command fixture only; contains no executable instructions.
    return struct.pack('<8I',0xfeedfacf,0x0100000c,subtype,2,1,24,0,0)+struct.pack('<6I',0x32,24,platform,15<<16,26<<16,0)

def universal(wide=False):
    entries=[];payload=bytearray(4096*2+56)
    payload[:8]=struct.pack('>II',0xcafebabf if wide else 0xcafebabe,2)
    for i,subtype in enumerate((0,0x80000002)):
        offset=4096*(i+1);data=macho(subtype)
        payload[offset:offset+len(data)]=data
        entries.append(struct.pack('>IIQQII',0x0100000c,subtype,offset,len(data),12,0) if wide else struct.pack('>IIIII',0x0100000c,subtype,offset,len(data),12))
    table=b''.join(entries);payload[8:8+len(table)]=table
    return bytes(payload)

class AppArchiveChecks(unittest.TestCase):
    def test_non_executable_binary_cannot_produce_installable_output(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.4','CFBundleVersion':'0.4.4'}))
            executable=app/'BezWrite';executable.write_bytes(universal());executable.chmod(0o644)
            out=base/'out'
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out),'--require-universal'],capture_output=True,text=True)
            self.assertNotEqual(done.returncode,0,'a Mach-O without execute permission must not be packaged')
            self.assertIn('executable permission',done.stderr)
            self.assertFalse(list(out.glob('*.tipa')))

    def test_symlink_executable_cannot_produce_installable_output(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.4','CFBundleVersion':'0.4.4'}))
            binary=app/'actual';binary.write_bytes(universal());binary.chmod(0o755)
            (app/'BezWrite').symlink_to('actual')
            out=base/'out'
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out),'--require-universal'],capture_output=True,text=True)
            self.assertNotEqual(done.returncode,0,'bundle entry point must be a regular file')
            self.assertIn('symlink',done.stderr)
            self.assertFalse(list(out.glob('*.tipa')))

    def test_release_archive_requires_and_preserves_both_slices(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.4','CFBundleVersion':'0.4.4'}))
            for name,binary,valid in [('thin',macho(),False),('fat32',universal(),True),('fat64',universal(True),True)]:
                with self.subTest(format=name):
                    executable=app/'BezWrite';executable.write_bytes(binary);executable.chmod(0o755)
                    out=base/name
                    done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out),'--require-universal'],capture_output=True,text=True)
                    self.assertEqual(done.returncode==0,valid,done.stderr)
                    if valid:
                        self.assertEqual([p.name for p in out.iterdir()],['BezWrite-0.4.4.tipa'])
                        with zipfile.ZipFile(out/'BezWrite-0.4.4.tipa') as archive:
                            self.assertIsNone(archive.testzip())
                            self.assertEqual(archive.read('Payload/BezWrite.app/BezWrite'),binary)
                    else:self.assertFalse(list(out.glob('*.tipa')))

    def test_universal_arm64_and_arm64e(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            path=Path(temp)/'BezWrite'
            for wide in (False,True):
                with self.subTest(fat64=wide):
                    path.write_bytes(universal(wide))
                    self.assertEqual(packager.validate_executable(path),{'arm64','arm64e'})

    def test_malformed_universal_is_rejected(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            path=Path(temp)/'BezWrite'
            cases={}
            data=bytearray(universal());struct.pack_into('>I',data,36,4096);cases['overlap']=data
            data=bytearray(universal());struct.pack_into('>I',data,36,16384);cases['outside file']=data
            data=bytearray(universal());struct.pack_into('<I',data,8192+8,0);cases['header mismatch']=data
            data=bytearray(universal());struct.pack_into('<I',data,8192+40,7);cases['simulator slice']=data
            data=bytearray(universal());struct.pack_into('>I',data,32,0);data[8192:8192+56]=macho();cases['duplicate architecture']=data
            cases['truncated table']=universal()[:36]
            for label,data in cases.items():
                with self.subTest(case=label):
                    path.write_bytes(data)
                    with self.assertRaises(ValueError):packager.validate_executable(path)

    def test_complete_app_produces_only_tipa(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.4','CFBundleVersion':'0.4.4'}))
            # Archive fixture only; this Mach-O header is not executable game code.
            binary=struct.pack('<8I',0xfeedfacf,0x0100000c,0,2,1,24,0,0)+struct.pack('<6I',0x32,24,2,15<<16,17<<16,0)
            (app/'BezWrite').write_bytes(binary);(app/'BezWrite').chmod(0o755)
            (app/'Frameworks').mkdir();(app/'Frameworks'/'sample.dylib').write_bytes(b'framework archive fixture')
            (app/'Resources').mkdir();(app/'Resources'/'profile.json').write_text('{}')
            out=base/'out';out.mkdir()
            (out/'BezWrite-0.4.4.ipa').write_bytes(b'old generated IPA')
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out)],capture_output=True,text=True)
            self.assertEqual(done.returncode,0,done.stderr)
            ipa=out/'BezWrite-0.4.4.ipa';tipa=out/'BezWrite-0.4.4.tipa'
            self.assertFalse(ipa.exists(), 'legacy IPA output must not remain')
            self.assertTrue(tipa.is_file())
            with zipfile.ZipFile(tipa) as archive:
                self.assertIsNone(archive.testzip())
                self.assertEqual(set(archive.namelist()),{'Payload/BezWrite.app/Info.plist','Payload/BezWrite.app/BezWrite','Payload/BezWrite.app/Frameworks/sample.dylib','Payload/BezWrite.app/Resources/profile.json'})
                self.assertEqual(archive.read('Payload/BezWrite.app/BezWrite'),binary)
                self.assertTrue((archive.getinfo('Payload/BezWrite.app/BezWrite').external_attr>>16)&0o111)

    def test_missing_executable_does_not_create_installable_output(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.4','CFBundleVersion':'0.4.4'}))
            out=base/'out'
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out)],capture_output=True,text=True)
            self.assertNotEqual(done.returncode,0)
            self.assertIn("CFBundleExecutable",done.stderr)
            self.assertFalse(list(out.glob('*.ipa'))+list(out.glob('*.tipa')))

if __name__=='__main__':unittest.main()

