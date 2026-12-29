"""Generate and verify a complete, deterministic source SHA-256 manifest."""
from pathlib import Path
import argparse
import hashlib
import re

ROOT = Path(__file__).resolve().parents[1]
IGNORED = {'.git', '.build', 'dist', '__pycache__'}


def project_files(root):
    result = []
    for path in root.rglob('*'):
        parts = path.relative_to(root).parts
        if any(part in IGNORED for part in parts):
            continue
        if len(parts) > 1 and parts[0].startswith('build-'):
            continue
        if path.name == '.DS_Store' or path.suffix in ('.pyc', '.pyo'):
            continue
        if path.is_symlink():
            raise ValueError(f'Source symlink is not supported: {path.relative_to(root)}')
        if path.is_file() and path != root/'SHA256SUMS':
            result.append(path.relative_to(root).as_posix())
    return sorted(result)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_manifest(root):
    files = project_files(root)
    (root/'SHA256SUMS').write_text(''.join(f'{digest(root/name)}  {name}\n' for name in files), encoding='utf-8')
    return len(files)


def verify_manifest(root):
    entries = {}
    for line in (root/'SHA256SUMS').read_text(encoding='utf-8').splitlines():
        match = re.fullmatch(r'([0-9a-f]{64})  (.+)', line)
        if not match:
            raise ValueError('Malformed checksum entry')
        expected, name = match.groups()
        if name in entries:
            raise ValueError(f'Duplicate checksum entry: {name}')
        entries[name] = expected
    actual = set(project_files(root))
    if actual != set(entries):
        raise ValueError(f'Manifest coverage mismatch: missing={sorted(actual-set(entries))}, obsolete={sorted(set(entries)-actual)}')
    for name in sorted(actual):
        if digest(root/name) != entries[name]:
            raise ValueError(f'Checksum mismatch: {name}')
    return len(actual)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true', help='Regenerate SHA256SUMS after reviewed source changes')
    args = parser.parse_args()
    try:
        count = write_manifest(ROOT) if args.write else verify_manifest(ROOT)
    except (OSError, ValueError) as error:
        raise SystemExit(str(error))
    print(f'PASS: {count} source files '+('hashed' if args.write else 'verified, including manifest coverage'))
