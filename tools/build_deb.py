"""Build a Debian archive from an already signed overlay and bundle filter."""
import argparse
import gzip
import io
from pathlib import Path
import tarfile

def tar_gzip(files):
    raw=io.BytesIO()
    with tarfile.open(fileobj=raw,mode='w',format=tarfile.USTAR_FORMAT) as archive:
        directories={'.'}
        for name,_,_ in files:
            parent=Path(name).parent
            while str(parent)!='.':
                directories.add(parent.as_posix());parent=parent.parent
        for name in sorted(directories,key=lambda x:(x.count('/'),x)):
            entry=tarfile.TarInfo(name if name=='.' else './'+name)
            entry.type=tarfile.DIRTYPE;entry.mode=0o755;entry.uid=entry.gid=0
            entry.uname=entry.gname='root';archive.addfile(entry)
        for name,data,mode in files:
            entry=tarfile.TarInfo('./'+name);entry.size=len(data);entry.mode=mode
            entry.uid=entry.gid=0;entry.uname=entry.gname='root'
            archive.addfile(entry,io.BytesIO(data))
    return gzip.compress(raw.getvalue(),mtime=0)

def ar_member(name,data):
    header=(f'{name+"/":<16}{0:<12}{0:<6}{0:<6}{"100644":<8}{len(data):<10}`\n').encode('ascii')
    if len(header)!=60:raise ValueError('ar member exceeds header limits')
    return header+data+(b'\n' if len(data)%2 else b'')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary',type=Path);parser.add_argument('filter',type=Path)
    parser.add_argument('layout',choices=('rootless','rootful'));parser.add_argument('output',type=Path)
    args=parser.parse_args()
    architecture='iphoneos-arm64' if args.layout=='rootless' else 'iphoneos-arm'
    prefix='var/jb/' if args.layout=='rootless' else ''
    control=(f'Package: dev.gotovoid.bezwrite.overlay\nName: BezWrite Overlay\nVersion: 0.4.0\n'
             f'Architecture: {architecture}\nDescription: In-process read-only HUD for Standoff 2 build 183190.2\n'
             'Maintainer: BezWrite\nSection: Tweaks\n').encode()
    base=prefix+'Library/MobileSubstrate/DynamicLibraries/BezWriteOverlay'
    data=tar_gzip([(base+'.dylib',args.binary.read_bytes(),0o755),
                   (base+'.plist',args.filter.read_bytes(),0o644)])
    result=(b'!<arch>\n'+ar_member('debian-binary',b'2.0\n')+
            ar_member('control.tar.gz',tar_gzip([('control',control,0o644)]))+
            ar_member('data.tar.gz',data))
    args.output.write_bytes(result)
    print(args.output)

if __name__=='__main__':main()
