"""Package a complete iPhone app bundle as TIPA only."""
import argparse
import os
from pathlib import Path
import plistlib
import re
import stat
import struct
import tempfile
import zipfile

def validate_slice(binary,start,length,expected=None):
    if length<32:raise ValueError('CFBundleExecutable: truncated Mach-O header')
    binary.seek(start);header=binary.read(32)
    if len(header)!=32:raise ValueError('CFBundleExecutable: truncated Mach-O header')
    magic,cpu,subtype,kind,count,size,_,_=struct.unpack('<8I',header)
    if (magic,cpu,kind)!=(0xfeedfacf,0x0100000c,2) or (subtype&0xffffff) not in (0,2):
        raise ValueError('CFBundleExecutable: expected arm64 or arm64e Mach-O executable')
    if expected is not None and (cpu,subtype)!=expected:
        raise ValueError('CFBundleExecutable: universal architecture does not match its Mach-O header')
    if count>4096 or size>1024*1024 or size>length-32:
        raise ValueError('CFBundleExecutable: invalid load-command size')
    commands=binary.read(size)
    if len(commands)!=size:raise ValueError('CFBundleExecutable: truncated load commands')
    offset=0;platforms=set()
    for _ in range(count):
        if offset+8>size:raise ValueError('CFBundleExecutable: invalid command bounds')
        command,length=struct.unpack_from('<II',commands,offset)
        if length<8 or length%8 or offset+length>size:raise ValueError('CFBundleExecutable: invalid load command')
        if command==0x32 and length>=24:
            platforms.add(struct.unpack_from('<I',commands,offset+8)[0])
        elif command==0x25 and length>=16:platforms.add(2)
        offset+=length
    if offset!=size:raise ValueError('CFBundleExecutable: unaccounted load-command bytes')
    if platforms!={2}:raise ValueError('CFBundleExecutable: iPhone device platform required in every slice')
    return 'arm64e' if subtype&0xffffff==2 else 'arm64'

def validate_executable(path):
    file_size=path.stat().st_size
    formats={b'\xca\xfe\xba\xbe':('>',False),b'\xbe\xba\xfe\xca':('<',False),b'\xca\xfe\xba\xbf':('>',True),b'\xbf\xba\xfe\xca':('<',True)}
    with path.open('rb') as binary:
        prefix=binary.read(8);layout=formats.get(prefix[:4])
        if layout is None:return {validate_slice(binary,0,file_size)}
        if len(prefix)!=8:raise ValueError('CFBundleExecutable: truncated universal header')
        endian,wide=layout;count=struct.unpack(endian+'I',prefix[4:])[0]
        if not 1<=count<=2:raise ValueError('CFBundleExecutable: unsupported universal architecture count')
        entry_format=endian+('IIQQII' if wide else 'IIIII');entry_size=struct.calcsize(entry_format)
        table=binary.read(count*entry_size);table_end=8+count*entry_size
        if len(table)!=count*entry_size:raise ValueError('CFBundleExecutable: truncated universal table')
        slices=[]
        for i in range(count):
            cpu,subtype,start,length,alignment,*reserved=struct.unpack_from(entry_format,table,i*entry_size)
            if reserved and reserved[0]!=0:raise ValueError('CFBundleExecutable: invalid universal reserved field')
            if alignment>30 or start%(1<<alignment) or start<table_end or length<32 or start+length>file_size:
                raise ValueError('CFBundleExecutable: invalid universal slice bounds or alignment')
            if any(start<old_start+old_length and old_start<start+length for old_start,old_length,_ in slices):
                raise ValueError('CFBundleExecutable: overlapping universal slices')
            slices.append((start,length,(cpu,subtype)))
        architectures=set()
        for start,length,expected in slices:
            architecture=validate_slice(binary,start,length,expected)
            if architecture in architectures:raise ValueError('CFBundleExecutable: duplicate universal architecture')
            architectures.add(architecture)
        return architectures

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app',type=Path);parser.add_argument('output_directory',type=Path)
    parser.add_argument('--require-universal',action='store_true',help='Require both arm64 and arm64e device slices')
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
        if target.is_symlink():raise ValueError('CFBundleExecutable must not be a symlink')
        if not target.is_file() or not target.resolve().is_relative_to(app):
            raise ValueError('CFBundleExecutable is missing or outside the app bundle')
        if not target.stat().st_mode&stat.S_IXUSR:
            raise ValueError('CFBundleExecutable is missing owner executable permission')
        architectures=validate_executable(target)
        if args.require_universal and architectures!={'arm64','arm64e'}:
            raise ValueError('CFBundleExecutable: both arm64 and arm64e are required')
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
            tipa=Path(temporary)/(stem+'.tipa')
            with zipfile.ZipFile(tipa,'w',zipfile.ZIP_DEFLATED) as archive:
                for path in entries:
                    name='Payload/'+app.name+'/'+path.relative_to(app).as_posix()
                    if path.is_symlink():
                        entry=zipfile.ZipInfo(name);entry.create_system=3
                        entry.external_attr=(stat.S_IFLNK|0o777)<<16
                        archive.writestr(entry,os.readlink(path).encode())
                    else:archive.write(path,name)
            with zipfile.ZipFile(tipa) as archive:
                if archive.testzip() is not None:raise ValueError('Archive CRC check failed')
            output=args.output_directory/tipa.name;os.replace(tipa,output)
            legacy=args.output_directory/(stem+'.ipa')
            if legacy.is_file():legacy.unlink()
            print(output)
    except (ValueError,OSError,plistlib.InvalidFileException,struct.error) as error:
        parser.exit(1,str(error)+'\n')

if __name__=='__main__':main()

