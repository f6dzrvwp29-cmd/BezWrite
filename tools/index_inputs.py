"""Index supplied archives statically; never execute their contents or bypass seals."""
import argparse,hashlib,json,re,struct,zipfile
from pathlib import Path

def inspect(path):
    payload=path.read_bytes()
    result={'filename':path.name,'sha256':hashlib.sha256(payload).hexdigest()}
    with zipfile.ZipFile(path) as archive:
        result['members']=[{'name':i.filename,'size':i.file_size} for i in archive.infolist()]
        executable=next((n for n in archive.namelist() if n.endswith('/modemovsky') or n.endswith('/Axiom')),None)
        if not executable:return result
        data=archive.read(executable);result['executable']=executable
        if len(data)<32 or struct.unpack_from('<I',data)[0]!=0xfeedfacf:raise ValueError('Expected supplied thin Mach-O')
        u32=lambda o:struct.unpack_from('<I',data,o)[0]
        sections=[];symbols=[];offset=32;methods=[]
        for _ in range(u32(16)):
            command,size=struct.unpack_from('<II',data,offset)
            if size<8 or offset+size>len(data):raise ValueError('Invalid load command')
            if command==0x19:
                for index in range(u32(offset+64)):
                    at=offset+72+index*80
                    name=data[at:at+16].split(b'\0')[0].decode()
                    address,length,file_offset=struct.unpack_from('<QQI',data,at+32)
                    sections.append({'name':name,'address':hex(address),'size':length,'fileOffset':file_offset})
            elif command==2:
                symbol_offset,count,string_offset,_=struct.unpack_from('<IIII',data,offset+8)
                for index in range(count):
                    string_id,typ,section,desc,address=struct.unpack_from('<IBBHQ',data,symbol_offset+16*index)
                    at=string_offset+string_id;end=data.find(b'\0',at)
                    name=data[at:end].decode(errors='replace')
                    if address:symbols.append({'name':name,'address':hex(address),'section':section})
            elif command==0x1b:result['cheatModuleUuid']=data[offset+8:offset+24].hex()
            elif command in (0x21,0x2c):result['cryptid']=u32(offset+16)
            offset+=size
        segments=[];offset=32
        for _ in range(u32(16)):
            command,size=struct.unpack_from('<II',data,offset)
            if command==0x19:
                va,vs,fo,fs=struct.unpack_from('<QQQQ',data,offset+24);segments.append((va,vs,fo,fs))
            offset+=size
        def file_offset(va):
            va&=(1<<36)-1
            for base,_,filebase,length in segments:
                if base<=va<base+length:return filebase+va-base
            return None
        def string_at(va):
            at=file_offset(va)
            return data[at:data.find(b'\0',at)].decode(errors='replace') if at is not None else '?'
        for section in sections:
            if section['name']!='__objc_methlist':continue
            start=section['fileOffset'];end=start+section['size']
            for at in range(start,end-8,4):
                flags,count=struct.unpack_from('<II',data,at)
                if flags not in (0x8000000c,0xc000000c) or count>1024 or at+8+count*12>end:continue
                for index in range(count):
                    entry=at+8+index*12;entry_va=int(section['address'],16)+entry-start
                    name_delta,_,impl_delta=struct.unpack_from('<iii',data,entry)
                    name_va=entry_va+name_delta
                    if not flags&0x40000000:
                        ptr=file_offset(name_va)
                        if ptr is None:continue
                        name_va=struct.unpack_from('<Q',data,ptr)[0]&((1<<36)-1)
                    methods.append({'selector':string_at(name_va),'implementation':hex(entry_va+8+impl_delta)})
        result['sections']=sections;result['definedSymbols']=symbols;result['objcMethods']=methods
        pattern=re.compile(r'Standoff|Remaster|UnityFramework|Game100|game100|^rc_|^ui-|^0\.[0-9]+\.[0-9]+$',re.I)
        result['selectedStringEvidence']=[{'fileOffset':hex(m.start()),'text':m.group().decode()} for m in re.finditer(rb'[\x20-\x7e]{5,}',data) if len(m.group())<200 and pattern.search(m.group().decode())]
        result['targetGameVersion']='not established; cheat UUID/version is not target game UUID/version'
    return result
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('inputs',nargs='+',type=Path);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    result=[inspect(p) for p in args.inputs]
    with args.output.open('x') as out:json.dump(result,out,ensure_ascii=False,indent=2);out.write('\n')
    print('Indexed',len(result),'archives')
