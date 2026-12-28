import io
from pathlib import Path
import plistlib
import subprocess
import shutil
import sys
import tarfile
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
BUILDER=ROOT/'tools/build_deb.py'

@unittest.skipUnless(shutil.which('dpkg-deb'),'dpkg-deb integration reader unavailable')
class DebChecks(unittest.TestCase):
    def test_packages_have_expected_paths_owners_and_payload(self):
        for layout,arch,prefix in [('rootless','iphoneos-arm64','var/jb/'),('rootful','iphoneos-arm','')]:
            temporary=ROOT/'.build';temporary.mkdir(exist_ok=True)
            with self.subTest(layout=layout),tempfile.TemporaryDirectory(dir=temporary) as temp:
                root=Path(temp);binary=root/'signed.dylib';binary.write_bytes(b'archive fixture')
                plist=root/'filter.plist';plist.write_bytes(plistlib.dumps({'Filter':{'Bundles':['com.axlebolt.standoff2']}}))
                out=root/'result.deb'
                done=subprocess.run([sys.executable,str(BUILDER),str(binary),str(plist),layout,str(out)],capture_output=True,text=True)
                self.assertEqual(done.returncode,0,done.stderr)
                actual=subprocess.check_output(['dpkg-deb','--field',str(out),'Architecture'],text=True).strip()
                self.assertEqual(actual,arch)
                raw=subprocess.check_output(['dpkg-deb','--fsys-tarfile',str(out)])
                with tarfile.open(fileobj=io.BytesIO(raw)) as archive:
                    entries=archive.getmembers()
                    self.assertTrue(all(x.uid==0 and x.gid==0 for x in entries))
                    self.assertEqual(next(x.mode for x in entries if x.name in ('.','./')),0o755)
                    files={x.name.removeprefix('./'):x for x in entries if x.isfile()}
                    base=prefix+'Library/MobileSubstrate/DynamicLibraries/BezWriteOverlay'
                    self.assertEqual(set(files),{base+'.dylib',base+'.plist'})
                    self.assertEqual(archive.extractfile(files[base+'.dylib']).read(),b'archive fixture')
                    self.assertEqual(plistlib.loads(archive.extractfile(files[base+'.plist']).read()),{'Filter':{'Bundles':['com.axlebolt.standoff2']}})
                    self.assertEqual(files[base+'.dylib'].mode,0o755)

if __name__=='__main__':unittest.main()
