#!/usr/bin/env python3
"""Build and run the MASM application using the user's existing DOS tools."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import plistlib
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build'
DATA = ROOT / 'data'
HEADER = b'PXL1\x10\x10\x00\x00'


def tools() -> tuple[str, Path]:
    emulator = os.environ.get('PIXEL_DOSBOX') or shutil.which('dosbox-x')
    assembler = Path(os.environ.get('PIXEL_MASM_DIR', str(Path.home() / 'dosenv/MASM-v6.11/masm')))
    if not emulator:
        raise RuntimeError('找不到 dosbox-x；请设置 PIXEL_DOSBOX。')
    missing = [n for n in ('MASM.EXE', 'ML.EXE', 'LINK.EXE', 'DOSXNT.EXE') if not (assembler / n).is_file()]
    if missing:
        raise RuntimeError(f'MASM 工具目录不完整：{assembler}，缺少 {", ".join(missing)}；可设置 PIXEL_MASM_DIR。')
    return emulator, assembler.resolve()


def dosbox(stage: Path, commands: list[str], *, visible: bool = False, app_kind: str = 'editor') -> None:
    emulator, assembler = tools()
    config = stage / 'SESSION.CONF'
    config.write_text(
        '[sdl]\noutput=surface\nfullscreen=false\nwindowresolution=960x600\n'
        '[render]\naspect=true\n'
        '[mixer]\nnosound=true\n'
        '[cpu]\ncore=normal\ncycles=fixed 20000\n'
        '[autoexec]\n'
        f'mount c "{assembler}"\n'
        f'mount d "{stage}"\n'
        'path z:\\;c:\\\nd:\n' + '\n'.join(commands) + '\n',
        encoding='utf-8',
    )
    env = dict(os.environ)
    if not visible:
        env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    if visible and sys.platform == 'darwin':
        # A proper bundle gives the SDL window a stable macOS app identity.
        bundle = 'SpritePreview.app' if app_kind == 'preview' else 'PixelEditor.app'
        contents = BUILD / bundle / 'Contents'
        binary = contents / 'MacOS/dosbox-x'
        binary.parent.mkdir(parents=True, exist_ok=True)
        source = Path(emulator)
        if not binary.exists() or (binary.stat().st_size, binary.stat().st_mtime_ns) != (source.stat().st_size, source.stat().st_mtime_ns):
            shutil.copy2(source, binary)
        launcher = contents / 'MacOS/launch'
        action = 'preview' if app_kind == 'preview' else 'run'
        launch_text = '#!/bin/zsh\nexport PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"\nexec python3 ' + shlex.quote(str(ROOT / 'tools/project.py')) + ' ' + action + '\n'
        if not launcher.exists() or launcher.read_text() != launch_text:
            launcher.write_text(launch_text)
            launcher.chmod(0o755)
        metadata = plistlib.dumps({
            'CFBundleExecutable': 'launch',
            'CFBundleIdentifier': 'local.course.pixelstudio.' + app_kind,
            'CFBundleName': 'Sprite Preview' if app_kind == 'preview' else 'Pixel Studio',
            'CFBundlePackageType': 'APPL',
        })
        info = contents / 'Info.plist'
        if not info.exists() or info.read_bytes() != metadata:
            info.write_bytes(metadata)
        emulator = str(binary)
    result = subprocess.run(
        [emulator, '-defaultconf', '-conf', str(config), '-fastlaunch', '-nogui'],
        env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        timeout=None if visible else 45,
    )
    (stage / 'EMULATOR.LOG').write_bytes(result.stdout)
    if result.returncode:
        raise RuntimeError(result.stdout.decode(errors='replace')[-2500:])


def stage_sources(stage: Path) -> None:
    for folder in (ROOT / 'src', ROOT / 'tests', ROOT / 'examples'):
        if folder.exists():
            for source in folder.iterdir():
                if source.suffix.upper() in ('.ASM', '.INC'):
                    shutil.copyfile(source, stage / source.name.upper())


def assemble(stage: Path, stem: str, run: bool = False) -> str:
    for name in ('BUILD.OK', f'{stem}.EXE', f'{stem}.OBJ'):
        (stage / name).unlink(missing_ok=True)
    batch = (
        '@echo off\n'
        f'masm {stem}.ASM,{stem}.OBJ,{stem}.LST; > COMPILE.LOG\n'
        'if errorlevel 1 goto done\n'
        f'link {stem}.OBJ,{stem}.EXE,NUL; >> COMPILE.LOG\n'
        'if errorlevel 1 goto done\n'
        'echo OK > BUILD.OK\n'
        + (f'{stem}.EXE > RESULT.TXT\n' if run else '')
        + ':done\nexit\n'
    )
    (stage / 'BUILD.BAT').write_bytes(batch.replace('\n', '\r\n').encode('ascii'))
    dosbox(stage, ['BUILD.BAT'])
    log = (stage / 'COMPILE.LOG').read_text(errors='replace') if (stage / 'COMPILE.LOG').exists() else 'MASM 没有生成编译日志。'
    if not (stage / 'BUILD.OK').exists() or not (stage / f'{stem}.EXE').is_file():
        raise RuntimeError(f'{stem} 编译失败：\n{log}')
    BUILD.mkdir(exist_ok=True)
    for suffix in ('.EXE', '.OBJ', '.LST'):
        shutil.copyfile(stage / f'{stem}{suffix}', BUILD / f'{stem}{suffix}')
    (BUILD / f'{stem}.LOG').write_text(log)
    if run:
        report = (stage / 'RESULT.TXT').read_text(errors='replace')
        (BUILD / f'{stem}.TXT').write_text(report)
        return report
    return log


def fixtures(stage: Path, stem: str = '') -> None:
    pixels = bytes(i % 16 for i in range(256))
    for name, contents in {
        'BADMAG.PIX': b'BAD!' + HEADER[4:] + pixels,
        'SHORT.PIX': HEADER + pixels[:-1],
        'HEAD.PIX': HEADER[:4],
        'BADCOL.PIX': HEADER + pixels[:-1] + b'\x10',
        'EXTRA.PIX': HEADER + pixels + b'\x00',
    }.items():
        (stage / name).write_bytes(contents)
    if stem == 'SAVETEST':
        (stage / 'ART.PIX').write_bytes(HEADER + bytes([6]) * 256)
        for name, color in [('20270101/04050600.PIX', 2), ('20250101/01020300.PIX', 7), ('ABCDEFGH/99999999.PIX', 8)]:
            path = stage / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(HEADER + bytes([color]) * 256)


def test(which: str) -> None:
    targets = ['CORETEST', 'FILETEST', 'SAVETEST', 'UITEST'] if which == 'all' else [{'core': 'CORETEST', 'files': 'FILETEST', 'saves': 'SAVETEST', 'ui': 'UITEST'}[which]]
    for stem in targets:
        with tempfile.TemporaryDirectory(prefix='pixel-test-') as directory:
            stage = Path(directory)
            stage_sources(stage)
            fixtures(stage, stem)
            report = assemble(stage, stem, run=True)
            expected = {'CORETEST': 'CORE TESTS OK', 'FILETEST': 'FILE TESTS OK', 'SAVETEST': 'SAVE TESTS OK', 'UITEST': 'UI TESTS OK'}[stem]
            if expected not in report or 'FAIL' in report:
                raise RuntimeError(report)
            if stem == 'FILETEST':
                expected_pixels = bytes(i % 16 for i in range(256))
                saved = list(stage.glob('SAVE?.PIX'))
                if len(saved) != 1 or saved[0].read_bytes() != HEADER + expected_pixels:
                    raise RuntimeError('原生文件内容不符合 264 字节格式。')
                exported = (stage / 'SPRITE.INC').read_text(encoding='ascii')
                values = bytes(int(v, 16) for v in re.findall(r'\b0([0-9A-F])h\b', exported))
                if values != expected_pixels:
                    raise RuntimeError('DB 导出的像素与原画布不一致。')
                shutil.copyfile(stage / 'SPRITE.INC', BUILD / 'TESTSPR.INC')
                print('PASS: native format and all 256 exported DB values')
                assemble(stage, 'DEMO')
                print('PASS: exported include assembles in standalone DEMO.EXE')
            print('PASS:', expected)
            if stem == 'SAVETEST':
                saved = sorted(stage.glob('SAVE?.PIX'))
                assert [p.name for p in saved] == [f'SAVE{i}.PIX' for i in range(1, 7)]
                assert [p.read_bytes()[8] for p in saved] == [1, 9, 3, 4, 5, 6]
                assert all(len(p.read_bytes()) == 264 for p in saved)
                assert (stage / 'SAVE2.BAK').read_bytes()[8] == 2
                assert not list(stage.glob('SAVE?.TMP'))
                assert (stage / 'ART.PIX').read_bytes()[8] == 6
                assert (stage / '20270101/04050600.PIX').read_bytes()[8] == 2
                print('PASS: six independent slots; overwrite/rollback protection; legacy files untouched')


def build() -> None:
    with tempfile.TemporaryDirectory(prefix='pixel-build-') as directory:
        stage = Path(directory)
        stage_sources(stage)
        assemble(stage, 'PIXEL')
    print('MASM build OK:', BUILD / 'PIXEL.EXE')


def run() -> None:
    build()
    DATA.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='pixel-run-') as directory:
        stage = Path(directory)
        shutil.copyfile(BUILD / 'PIXEL.EXE', stage / 'PIXEL.EXE')
        # An ASCII symlink lets old DOS tools use a workspace with Chinese names.
        (stage / 'ARTWORK').symlink_to(DATA, target_is_directory=True)
        dosbox(stage, [f'mount e "{stage / "ARTWORK"}"', 'e:', 'd:\\PIXEL.EXE', 'exit'], visible=True)


def preview() -> None:
    exported = DATA / 'SPRITE.INC'
    if not exported.is_file():
        raise RuntimeError('请先在编辑器中按 E 导出 SPRITE.INC，再运行 preview。')
    with tempfile.TemporaryDirectory(prefix='pixel-preview-') as directory:
        stage = Path(directory)
        stage_sources(stage)
        shutil.copyfile(exported, stage / 'SPRITE.INC')
        assemble(stage, 'DEMO')
        dosbox(stage, ['DEMO.EXE', 'exit'], visible=True, app_kind='preview')


def package_windows() -> None:
    """Create a portable Windows release with no Python runtime dependency."""
    build()
    destination = ROOT / 'dist/PIXELSTUDIO-WINDOWS.zip'
    destination.parent.mkdir(exist_ok=True)
    files = {
        'START-WINDOWS.CMD': ROOT / 'START-WINDOWS.CMD',
        'README.md': ROOT / 'windows/README.md',
        'BUILD/PIXEL.EXE': BUILD / 'PIXEL.EXE',
        'DATA/SAVE1.PIX': ROOT / 'examples/HEART.PIX',
        'DATA/SPRITE.INC': ROOT / 'examples/HEART.INC',
    }
    for folder in ('src', 'windows', 'examples', 'licenses', 'ui'):
        for source in (ROOT / folder).iterdir():
            if source.is_file() and source.suffix.upper() in ('.ASM', '.INC', '.BAT', '.MD', '.PIX', '.TXT', '.JSON'):
                files[folder.upper() + '/' + source.name] = source
    with zipfile.ZipFile(destination, 'w', compression=zipfile.ZIP_DEFLATED) as archive:
        for name, source in sorted(files.items()):
            contents = source.read_bytes()
            if source.suffix.upper() in ('.CMD', '.BAT'):
                contents = contents.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
            archive.writestr('PIXELSTUDIO/' + name, contents)
    print('Windows package:', destination)
    update = ROOT / 'dist/PIXELSTUDIO-UPDATE.zip'
    update_files = {
        'BUILD/PIXEL.EXE': BUILD / 'PIXEL.EXE',
        'UI/zh-CN.json': ROOT / 'ui/zh-CN.json',
        'UPDATE.md': ROOT / 'windows/UPDATE.md',
    }
    update_files.update({
        'SRC/' + p.name: p for p in (ROOT / 'src').iterdir() if p.suffix.upper() in ('.ASM', '.INC')
    })
    update_files.update({
        'LICENSES/' + p.name: p for p in (ROOT / 'licenses').iterdir() if p.is_file()
    })
    with zipfile.ZipFile(update, 'w', compression=zipfile.ZIP_DEFLATED) as archive:
        for name, source in sorted(update_files.items()):
            archive.writestr(name, source.read_bytes())
    # Keep the previous download link usable; both archives carry the update.
    shutil.copyfile(update, ROOT / 'dist/PIXELSTUDIO-UI-UPDATE.zip')
    print('Windows update (no artwork files):', update)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['build', 'test', 'run', 'preview', 'package-windows'], nargs='?', default='build')
    parser.add_argument('suite', choices=['core', 'files', 'saves', 'ui', 'all'], nargs='?', default='all')
    args = parser.parse_args()
    try:
        if args.action == 'test':
            test(args.suite)
        elif args.action == 'run':
            run()
        elif args.action == 'preview':
            preview()
        elif args.action == 'package-windows':
            package_windows()
        else:
            build()
    except (RuntimeError, subprocess.TimeoutExpired, OSError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
