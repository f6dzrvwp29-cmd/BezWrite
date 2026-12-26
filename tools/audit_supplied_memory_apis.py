"""Read-only inspection of the two supplied archives. No patching or execution."""
import argparse,hashlib,json,struct,zipfile
from pathlib import Path
EXPECTED={
 'modemovsky':('7d0a110e38aa7842881c090a8dc6ef598959abb2313aed36fbce5390e7c5ec5a','Payload/modemovsky.app/modemovsky'),
 'axiom':('a4308a9897f68a78afff14097da11ed67cbfc837da300968a4db2562a8a532fb','Payload/Axiom.app/Axiom'),
}
APIS={'_mach_vm_write','_vm_write','_mach_vm_read_overwrite','_task_for_pid'}
def audit(path,kind):
 raw=path.read_bytes();digest=hashlib.sha256(raw).hexdigest();expected,entry=EXPECTED[kind]
 if digest!=expected:raise ValueError('Input differs from the examined archive')
 with zipfile.ZipFile(path) as archive:data=archive.read(entry)
 u32=lambda at:struct.unpack_from('<I',data,at)[0]
 commands=[];offset=32
 for _ in range(u32(16)):
  command,size=struct.unpack_from('<II',data,offset);commands.append((command,offset));offset+=size
 sym=next(o for c,o in commands if c==2);so,count,st,_=struct.unpack_from('<IIII',data,sym+8);names=[]
 for index in range(count):
  at=st+u32(so+16*index);names.append(data[at:data.find(b'\0',at)].decode(errors='replace'))
 dysym=next(o for c,o in commands if c==0xb);indirect=u32(dysym+56)
 stubs={};text=[]
 for command,offset in commands:
  if command!=0x19:continue
  for index in range(u32(offset+64)):
   at=offset+72+80*index;name=data[at:at+16].split(b'\0')[0]
   address,size,file_offset=struct.unpack_from('<QQI',data,at+32);flags,start,stride=struct.unpack_from('<III',data,at+64)
   if name==b'__text':text.append((address,size,file_offset))
   if flags&255!=8 or not stride:continue
   for slot in range(size//stride):
    symbol=u32(indirect+(start+slot)*4)
    if symbol<len(names) and names[symbol] in APIS:stubs[address+slot*stride]=names[symbol]
 counts={name:0 for name in stubs.values()}
 for address,size,file_offset in text:
  for at in range(file_offset,file_offset+size,4):
   word=u32(at)
   if word&0x7c000000!=0x14000000:continue
   immediate=word&0x3ffffff
   if immediate&(1<<25):immediate-=1<<26
   destination=address+at-file_offset+immediate*4
   if destination in stubs:counts[stubs[destination]]+=1
 return {'input':path.name,'sha256':digest,'directBranchReferencesToImportedStubs':counts,
         'runtimeReachability':'not tested; static branch references do not establish which features execute',
         'strictReadOnlyClaim':'not supported: executable contains references to target-write API'}
if __name__=='__main__':
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('modemovsky',type=Path);parser.add_argument('axiom',type=Path);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
 results=[audit(args.modemovsky,'modemovsky'),audit(args.axiom,'axiom')]
 with args.output.open('x') as stream:json.dump(results,stream,ensure_ascii=False,indent=2);stream.write('\n')
 for result in results:print(result['input'],result['directBranchReferencesToImportedStubs'])
