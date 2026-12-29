"""Source-level read-only API check. This is not a formal information-flow proof."""
from pathlib import Path
import plistlib,re,sys
root=Path(__file__).resolve().parents[1]
forbidden=re.compile(r'\b(?:mach_vm_write|vm_write|process_vm_writev|task_set_state|thread_set_state|thread_create_running|ptrace|dlopen|dlsym|NSURLSession|NSURLRequest|socket|sendto|execve|system|posix_spawnattr_set_persona(?:_uid|_gid)?_np|setuid|seteuid|setgid|setegid)\s*\(')
issues=[]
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
if rights.get('com.apple.private.persona-mgmt'):issues.append('HUD must inherit app identity without persona-management entitlement')
for key in ('com.apple.QuartzCore.secure-mode','com.apple.springboard.disallowControlCenter','com.apple.springboard.disallowNotificationCenter'):
    if rights.get(key):issues.append('unexpected screen or system-UI restriction: '+key)
if issues:print('\n'.join(issues));sys.exit(1)
print('PASS: BezWrite sources contain no checked target-write, injection, network or collector APIs; branding verified. Local profile persistence is intentional.')
