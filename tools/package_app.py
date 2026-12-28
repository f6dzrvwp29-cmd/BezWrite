"""Package a complete iPhone app bundle as IPA and byte-identical TIPA."""
import argparse
import os
from pathlib import Path
import plistlib
import re
import shutil
import stat
import struct
import tempfile
import zipfile

def validate_executable(path):
    with path.open('rb') as binary:
        header=binary.read(32)
        if len(header)!=32:raise ValueError('CFBundleExecutable: truncated Mach-O header')
        magic,cpu,_,kind,count,size,_,_=struct.unpack('<8I',header)
        if (magic,cpu,kind)!=(0xfeedfacf,0x0100000c,2) or count>4096 or size>1024*1024:
            raise ValueError('CFBundleExecutable: expected a thin arm64 Mach-O executable')
        commands=binary.read(size)
    if len(commands)!=size:raise ValueError('CFBundleExecutable: truncated load commands')
    offset=0;iphone=False
    for _ in range(count):
        if offset+8>size:raise ValueError('CFBundleExecutable: invalid command bounds')
        command,length=struct.unpack_from('<II',commands,offset)
        if length<8 or offset+length>size:raise ValueError('CFBundleExecutable: invalid load command')
        if command==0x32 and length>=24:
            iphone|=struct.unpack_from('<I',commands,offset+8)[0]==2
        elif command==0x25 and length>=16:iphone=True
        offset+=length
    if not iphone:raise ValueError('CFBundleExecutable: iPhone device platform required')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app',type=Path);parser.add_argument('output_directory',type=Path)
    args=parser.parse_args();app=args.app.resolve()
    try:
        if app.suffix!='.app' or not app.is_dir():raise ValueError('Expected an existing .app directory')
        info=plistlib.loads((app/'Info.plist').read_bytes())
        if info.get('CFBundlePackageType')!='APPL':raise ValueError('CFBundlePackageType must be APPL')
        if not info.get('CFBundleIdentifier') or not info.get('CFBundleVersion'):
            raise ValueError('CFBundleIdentifier and CFBundleVersion are required')
        executable=info.get('CFBundleExecutable','')
        if not isinstance(executable,str) or not executable or Path(executable).name!=executable or executable in ('.','..'):
            raise ValueError('CFBundleExecutable must be a bundle-local filename')
        target=app/executable
        if not target.is_file() or not target.resolve().is_relative_to(app):
            raise ValueError('CFBundleExecutable is missing or outside the app bundle')
        validate_executable(target)
        stem=app.stem+'-'+str(info.get('CFBundleShortVersionString',''))
        if not re.fullmatch(r'[A-Za-z0-9_-]+-[A-Za-z0-9._-]+',stem):raise ValueError('Invalid app name or version')
        entries=[]
        for path in sorted(app.rglob('*')):
            if path.is_symlink():
                if not path.resolve().is_relative_to(app) or not path.exists():raise ValueError('Broken or external symlink in app bundle')
                entries.append(path)
            elif path.is_file():entries.append(path)
        args.output_directory.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.output_directory) as temporary:
            ipa=Path(temporary)/(stem+'.ipa');tipa=ipa.with_suffix('.tipa')
            with zipfile.ZipFile(ipa,'w',zipfile.ZIP_DEFLATED) as archive:
                for path in entries:
                    name='Payload/'+app.name+'/'+path.relative_to(app).as_posix()
                    if path.is_symlink():
                        entry=zipfile.ZipInfo(name);entry.create_system=3
                        entry.external_attr=(stat.S_IFLNK|0o777)<<16
                        archive.writestr(entry,os.readlink(path).encode())
                    else:archive.write(path,name)
            with zipfile.ZipFile(ipa) as archive:
                if archive.testzip() is not None:raise ValueError('Archive CRC check failed')
            shutil.copyfile(ipa,tipa)
            for path in (ipa,tipa):
                output=args.output_directory/path.name;os.replace(path,output);print(output)
    except (ValueError,OSError,plistlib.InvalidFileException,struct.error) as error:
        parser.exit(1,str(error)+'\n')

if __name__=='__main__':main()
