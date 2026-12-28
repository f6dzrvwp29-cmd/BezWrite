from pathlib import Path
import plistlib
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile

ROOT=Path(__file__).resolve().parents[1]
BUILDER=ROOT/'tools/package_app.py'

class AppArchiveChecks(unittest.TestCase):
    def test_complete_app_produces_only_tipa(self):
        temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=temporary) as temp:
            base=Path(temp);app=base/'BezWrite.app';app.mkdir()
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.2','CFBundleVersion':'8'}))
            # Archive fixture only; this Mach-O header is not executable game code.
            binary=struct.pack('<8I',0xfeedfacf,0x0100000c,0,2,1,24,0,0)+struct.pack('<6I',0x32,24,2,15<<16,17<<16,0)
            (app/'BezWrite').write_bytes(binary);(app/'BezWrite').chmod(0o755)
            (app/'Frameworks').mkdir();(app/'Frameworks'/'sample.dylib').write_bytes(b'framework archive fixture')
            (app/'Resources').mkdir();(app/'Resources'/'profile.json').write_text('{}')
            out=base/'out';out.mkdir()
            (out/'BezWrite-0.4.2.ipa').write_bytes(b'old generated IPA')
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out)],capture_output=True,text=True)
            self.assertEqual(done.returncode,0,done.stderr)
            ipa=out/'BezWrite-0.4.2.ipa';tipa=out/'BezWrite-0.4.2.tipa'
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
            (app/'Info.plist').write_bytes(plistlib.dumps({'CFBundlePackageType':'APPL','CFBundleExecutable':'BezWrite','CFBundleIdentifier':'dev.gotovoid.BezWrite','CFBundleShortVersionString':'0.4.2','CFBundleVersion':'8'}))
            out=base/'out'
            done=subprocess.run([sys.executable,str(BUILDER),str(app),str(out)],capture_output=True,text=True)
            self.assertNotEqual(done.returncode,0)
            self.assertIn("CFBundleExecutable",done.stderr)
            self.assertFalse(list(out.glob('*.ipa'))+list(out.glob('*.tipa')))

if __name__=='__main__':unittest.main()

