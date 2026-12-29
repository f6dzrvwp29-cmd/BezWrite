from pathlib import Path
import importlib.util
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('checksums', ROOT/'tools/checksums.py')
checksums = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checksums)


class ChecksumChecks(unittest.TestCase):
    def setUp(self):
        scratch = ROOT/'.build'
        scratch.mkdir(exist_ok=True)
        self.temporary = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        (self.root/'source.cpp').write_text('int main() {}\n')
        checksums.write_manifest(self.root)

    def test_round_trip_is_deterministic(self):
        original = (self.root/'SHA256SUMS').read_bytes()
        self.assertEqual(checksums.verify_manifest(self.root), 1)
        checksums.write_manifest(self.root)
        self.assertEqual((self.root/'SHA256SUMS').read_bytes(), original)

    def test_modified_source_rejected(self):
        (self.root/'source.cpp').write_text('int main() { return 1; }\n')
        with self.assertRaisesRegex(ValueError, 'Checksum mismatch'):
            checksums.verify_manifest(self.root)

    def test_unlisted_and_removed_sources_rejected(self):
        (self.root/'new.hpp').write_text('#pragma once\n')
        with self.assertRaisesRegex(ValueError, 'coverage mismatch'):
            checksums.verify_manifest(self.root)
        (self.root/'new.hpp').unlink()
        (self.root/'source.cpp').unlink()
        with self.assertRaisesRegex(ValueError, 'coverage mismatch'):
            checksums.verify_manifest(self.root)

    def test_duplicate_entries_rejected(self):
        manifest = self.root/'SHA256SUMS'
        manifest.write_text(manifest.read_text()*2)
        with self.assertRaisesRegex(ValueError, 'Duplicate'):
            checksums.verify_manifest(self.root)

    def test_build_output_is_excluded(self):
        output = self.root/'build-iphoneos'
        output.mkdir()
        (output/'executable').write_bytes(b'build output')
        self.assertEqual(checksums.verify_manifest(self.root), 1)

    def test_build_named_source_and_workflow_are_included(self):
        workflow = self.root/'.github/workflows/build-ios.yml'
        workflow.parent.mkdir(parents=True)
        workflow.write_text('name: Build\n')
        (self.root/'build-notes.md').write_text('Build instructions\n')
        helper = self.root/'tools/build-helpers/generate.py'
        helper.parent.mkdir(parents=True)
        helper.write_text('print("fixture")\n')
        self.assertIn('.github/workflows/build-ios.yml', checksums.project_files(self.root))
        self.assertIn('build-notes.md', checksums.project_files(self.root))
        self.assertIn('tools/build-helpers/generate.py', checksums.project_files(self.root))
        checksums.write_manifest(self.root)
        self.assertEqual(checksums.verify_manifest(self.root), 4)

    def test_source_symlink_rejected(self):
        (self.root/'alias.cpp').symlink_to('source.cpp')
        with self.assertRaisesRegex(ValueError, 'symlink'):
            checksums.verify_manifest(self.root)
