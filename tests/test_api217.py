import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
import zlib
from test_tools import module

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from generate_api import generate,minimum_minor
from workflow_context import context
from xapp import xapp_tool

def with_api_minor(blob, minor):
    header = xapp_tool.unpack_header(blob)
    header["api_minor"] = minor
    raw = xapp_tool.HEADER.pack(*header.values())
    header["crc32"] = zlib.crc32(raw[:-4]) & 0xffffffff
    return xapp_tool.HEADER.pack(*header.values()) + blob[xapp_tool.HEADER_SIZE:]


class ApiCompatibility(unittest.TestCase):
    def test_default_build_is_220_and_legacy_packages_are_still_readable(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            args = SimpleNamespace(manifest=root/'app.json', wasm=root/'app.wasm',
                                   resources=None, output=root/'app.xapp')
            args.wasm.write_bytes(module())
            manifest = dict(id='api-test', name='Test', version='1', permissions=3)
            args.manifest.write_text(json.dumps(manifest), encoding='utf-8')
            xapp_tool.command_pack(args)
            blob = args.output.read_bytes()
            header = xapp_tool.verify_bytes(blob)
            self.assertEqual((header['api_major'], header['api_minor']), (2, 20))
            for minor in (16, 17, 18, 19):
                with self.subTest(minor=minor):
                    self.assertEqual(xapp_tool.verify_bytes(with_api_minor(blob, minor))['api_minor'], minor)
                    manifest['api_minor'] = minor
                    args.manifest.write_text(json.dumps(manifest), encoding='utf-8')
                    with self.assertRaisesRegex(ValueError, 'API 2.20'):
                        xapp_tool.command_pack(args)
                    self.assertEqual(args.output.read_bytes(), blob)

    def test_new_import_gates_and_old_contracts(self):
        names={'ws_open_ex','ws_status_ex','http_request_headers','http_release',
               'opus_start','opus_submit','opus_read','opus_status','opus_stop'}
        index={f['name']:f for f in generate()['functions']}
        for name in names:self.assertEqual(index[name]['minimum_api'],'2.17')
        for name in ('ws_open','ws_send','clock_utc','ble_open'):
            self.assertEqual(minimum_minor(name),16)
        for name in ('hotspot_start', 'hotspot_receive', 'hotspot_reply', 'hotspot_stop'):
            self.assertEqual(index[name]['minimum_api'], '2.19')
            self.assertEqual(index[name]['permission_mask'], 1 << 14)

        for name, arity in (('hotspot_start_ex', 5), ('hotspot_clients', 0)):
            self.assertEqual(index[name]['minimum_api'], '2.20')
            self.assertEqual(index[name]['permission_mask'], 16384)
            self.assertEqual(index[name]['wasm_parameters'], ['i32'] * arity)

    def test_hotspot_clients_rejects_219_and_missing_permission(self):
        with tempfile.TemporaryDirectory() as directory:
            p = Path(directory)
            args = SimpleNamespace(manifest=p/'app.json', wasm=p/'app.wasm', resources=None, output=p/'out.xapp')
            args.wasm.write_bytes(module(imported='hotspot_clients'))
            manifest = dict(id='client-test', name='Test', version='1', permissions=0)
            args.manifest.write_text(json.dumps(manifest), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'permission'):
                xapp_tool.command_pack(args)
            manifest['permissions'] = 16384
            args.manifest.write_text(json.dumps(manifest), encoding='utf-8')
            xapp_tool.command_pack(args)
            blob = args.output.read_bytes()
            self.assertIn('hotspot_clients', xapp_tool.verify_bytes(blob)['profile']['imports'])
            with self.assertRaisesRegex(ValueError, 'API 2.20'):
                xapp_tool.verify_bytes(with_api_minor(blob, 19))

    def test_old_descriptor_rejects_new_import(self):
        with tempfile.TemporaryDirectory() as directory:
            p=Path(directory);w=p/'app.wasm';w.write_bytes(module(imported='http_release'))
            resources=p/'resources';resources.mkdir();manifest=p/'app.json'
            manifest.write_text(json.dumps(dict(id='header-test', name='Test', version='1',
                                                api_minor=20, permissions=96)), encoding='utf-8')
            args = SimpleNamespace(manifest=manifest, wasm=w, resources=resources, output=p/'test.xapp')
            xapp_tool.command_pack(args)
            current = args.output.read_bytes()
            with self.assertRaisesRegex(ValueError, 'API 2.17'):
                xapp_tool.verify_bytes(with_api_minor(current, 16))
            self.assertIn('http_release',
                          xapp_tool.verify_bytes(with_api_minor(current, 17))['profile']['imports'])

    def test_hotspot_import_and_permission_require_219(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            manifest = root/'app.json'
            wasm = root/'app.wasm'
            output = root/'app.xapp'
            wasm.write_bytes(module(imported='hotspot_stop'))
            args = SimpleNamespace(manifest=manifest, wasm=wasm, resources=None, output=output)
            spec = dict(id='hotspot-test', name='Test', version='1', permissions=0)
            manifest.write_text(json.dumps(spec), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'permission'):
                xapp_tool.command_pack(args)
            spec['permissions'] = 1 << 14
            manifest.write_text(json.dumps(spec), encoding='utf-8')
            xapp_tool.command_pack(args)
            package = output.read_bytes()
            self.assertIn('hotspot_stop', xapp_tool.verify_bytes(package)['profile']['imports'])
            with self.assertRaisesRegex(ValueError, 'API 2.19'):
                xapp_tool.verify_bytes(with_api_minor(package, 18))

    def test_voice_context_has_real_headers_and_startup_order(self):
        text,metadata=context(['opus','net','http'])
        for header in ('x622_opus.h','x622_net_ex.h','x622_http_headers.h'):
            self.assertIn(header,metadata['headers'])
        self.assertIn('explicit wifi_start',text)
        self.assertIn('x622_opus_submit',text)
        self.assertIn('x622_ws_open_ex',text)
        self.assertIn('2.17',text)
