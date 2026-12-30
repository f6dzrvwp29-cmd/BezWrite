"""Source-level read-only API check. This is not a formal information-flow proof."""
from pathlib import Path
import hashlib,plistlib,re,sys
root=Path(__file__).resolve().parents[1]
forbidden=re.compile(r'\b(?:mach_vm_write|vm_write|process_vm_writev|task_set_state|thread_set_state|thread_create_running|ptrace|dlopen|dlsym|NSURLSession|NSURLRequest|socket|sendto|execve|system)\s*\(')
issues=[]
# Check product paths and source identifiers, while preserving attribution.
legacy=re.compile('Im'+'Gui|IM'+'GUI|im'+'gui')
for folder in ('core','ui','ios','tests','vendor/bezgui'):
    for file in (root/folder).rglob('*'):
        if file.suffix not in ('.h','.hpp','.cpp','.mm','.inl'):continue
        if legacy.search(file.name) or legacy.search(file.read_text(encoding='utf-8')):
            issues.append(str(file.relative_to(root))+': legacy GUI name')
license_path=root/'vendor/bezgui/LICENSE.txt'
if hashlib.sha256(license_path.read_bytes()).hexdigest()!='1408c3e5fd4a667f7397bd27a279bb6bd9b6744645dd929ef818389579f70bbb':
    issues.append('original UI license text changed')
for name in ('BezGUI.hpp','menu.cpp','Info.plist','vendor/'+'im'+'gui'):
    if (root/name).exists():issues.append('obsolete duplicate or implementation path: '+name)
for folder in ('core','ui','ios'):
    for file in (root/folder).rglob('*'):
        if file.suffix not in ('.h','.hpp','.cpp','.mm','.inl'):continue
        source=file.read_text(encoding="utf-8")
        for match in forbidden.finditer(source):issues.append(f'{file.relative_to(root)}:{source[:match.start()].count(chr(10))+1}: {match.group()}')
        if re.search(r'\b(?:NSURLSession|NSURLRequest|NSURLConnection|WKWebView)\b',source):issues.append(f'{file.name}: network-capable class')
        if 'api.telegram.org' in source or 'telegram-data/' in source:issues.append(f'{file.name}: Telegram collector indicator')
info=plistlib.loads((root/'ios/Info.plist').read_bytes())
if info.get('CFBundleDisplayName')!='BezWrite':issues.append('wrong product name')
expected_entitlements=root/'ios/BezWrite.entitlements'
for path in root.rglob('*.entitlements'):
    if path!=expected_entitlements:issues.append('unexpected entitlement file: '+str(path.relative_to(root)))
rights=plistlib.loads(expected_entitlements.read_bytes())
if rights.get('application-identifier')!='dev.gotovoid.BezWrite':issues.append('wrong HUD application identity')
for required in ('platform-application','com.apple.private.security.no-sandbox','com.apple.private.security.storage.AppDataContainers','com.apple.private.persona-mgmt','task_for_pid-allow','com.apple.system-task-ports','file-read-data'):
    if rights.get(required) is not True:issues.append('missing required TrollStore/TrollStore Lite entitlement: '+required)
if rights.get('com.apple.private.security.container-required') not in (None,False):
    issues.append('container-required must not be set to a container string alongside no-sandbox')
for banned in ('com.apple.private.cs.debugger','dynamic-codesigning','com.apple.private.skip-library-validation'):
    if rights.get(banned):issues.append('A12+ banned entitlement breaks TrollStore/TrollStore Lite launch: '+banned)
for key in ('com.apple.QuartzCore.secure-mode','com.apple.springboard.disallowControlCenter','com.apple.springboard.disallowNotificationCenter'):
    if rights.get(key):issues.append('unexpected screen or system-UI restriction: '+key)
if issues:print('\n'.join(issues));sys.exit(1)
print('PASS: BezWrite sources contain no checked target-write, injection, network or collector APIs; branding verified. Local profile persistence is intentional.')
