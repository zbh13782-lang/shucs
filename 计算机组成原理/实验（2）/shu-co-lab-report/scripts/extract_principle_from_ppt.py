#!/usr/bin/env python3
import argparse
import json
import subprocess
import tempfile
from pathlib import Path


def run_cmd(cmd):
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"Command failed: {' '.join(cmd)}\n{result.stderr}")
    return result


def parse_slide_ranges(slide_ranges, total_slides=None):
    if not slide_ranges:
        return None

    selected = set()
    for part in slide_ranges.split(','):
        part = part.strip()
        if '-' in part:
            start_s, end_s = part.split('-', 1)
            start = int(start_s)
            end = int(end_s)
            for i in range(start, end + 1):
                selected.add(i)
        else:
            selected.add(int(part))

    if total_slides is not None:
        selected = {i for i in selected if 1 <= i <= total_slides}

    return sorted(selected)


def convert_ppt_to_pptx(ppt_path: Path, out_dir: Path) -> Path:
    run_cmd([
        'soffice',
        '--headless',
        '--convert-to',
        'pptx',
        '--outdir',
        str(out_dir),
        str(ppt_path),
    ])

    pptx_path = out_dir / f"{ppt_path.stem}.pptx"
    if not pptx_path.exists():
        raise RuntimeError(f"Failed to convert PPT to PPTX: {pptx_path}")
    return pptx_path


def extract_text_from_pptx(pptx_path: Path, slide_ranges=None):
    try:
        from pptx import Presentation
    except ImportError as e:
        raise RuntimeError("python-pptx is required for text extraction. Install with: pip install python-pptx") from e

    prs = Presentation(str(pptx_path))
    selected = parse_slide_ranges(slide_ranges, total_slides=len(prs.slides))

    result = []
    for idx, slide in enumerate(prs.slides, start=1):
        if selected and idx not in selected:
            continue

        lines = []
        for shape in slide.shapes:
            if hasattr(shape, 'text') and shape.text:
                txt = '\n'.join([x.strip() for x in shape.text.split('\n') if x.strip()])
                if txt:
                    lines.append(txt)

        if lines:
            result.append({
                'slide': idx,
                'text': '\n'.join(lines)
            })

    return result


def convert_ppt_to_images(ppt_path: Path, out_dir: Path, slide_ranges=None):
    pdf_path = out_dir / f"{ppt_path.stem}.pdf"

    run_cmd([
        'soffice',
        '--headless',
        '--convert-to',
        'pdf',
        '--outdir',
        str(out_dir),
        str(ppt_path),
    ])

    if not pdf_path.exists():
        raise RuntimeError(f"Failed to convert PPT to PDF: {pdf_path}")

    img_prefix = out_dir / f"{ppt_path.stem}_slide"
    run_cmd([
        'pdftoppm',
        '-jpeg',
        '-r',
        '150',
        str(pdf_path),
        str(img_prefix),
    ])

    images = sorted(out_dir.glob(f"{ppt_path.stem}_slide-*.jpg"))
    selected = parse_slide_ranges(slide_ranges)

    results = []
    for i, img in enumerate(images, start=1):
        if selected and i not in selected:
            continue
        results.append({'slide': i, 'image': str(img)})

    return results


def main():
    parser = argparse.ArgumentParser(description='Extract 实验原理 from PPT (.ppt/.pptx)')
    parser.add_argument('--ppt', required=True, help='Path to .ppt or .pptx file')
    parser.add_argument('--mode', choices=['text', 'images', 'mixed'], default='text', help='Extraction mode')
    parser.add_argument('--slide-ranges', default='', help='Slide ranges, e.g. 3-8,10')
    parser.add_argument('--output', required=True, help='Output JSON path')

    args = parser.parse_args()

    ppt_path = Path(args.ppt).resolve()
    output_path = Path(args.output).resolve()
    output_path.parent.mkdir(parents=True, exist_ok=True)

    if not ppt_path.exists():
        raise FileNotFoundError(f"PPT not found: {ppt_path}")

    with tempfile.TemporaryDirectory() as td:
        tmp_dir = Path(td)

        if args.mode == 'text':
            if ppt_path.suffix.lower() == '.pptx':
                pptx_path = ppt_path
            else:
                pptx_path = convert_ppt_to_pptx(ppt_path, tmp_dir)
            text_data = extract_text_from_pptx(pptx_path, args.slide_ranges)
            payload = {
                'mode': 'text',
                'source': str(ppt_path),
                'slides': text_data,
            }

        elif args.mode == 'images':
            image_data = convert_ppt_to_images(ppt_path, tmp_dir, args.slide_ranges)
            payload = {
                'mode': 'images',
                'source': str(ppt_path),
                'slides': image_data,
            }

        else:
            if ppt_path.suffix.lower() == '.pptx':
                pptx_path = ppt_path
            else:
                pptx_path = convert_ppt_to_pptx(ppt_path, tmp_dir)
            text_data = extract_text_from_pptx(pptx_path, args.slide_ranges)
            image_data = convert_ppt_to_images(ppt_path, tmp_dir, args.slide_ranges)
            payload = {
                'mode': 'mixed',
                'source': str(ppt_path),
                'slides_text': text_data,
                'slides_images': image_data,
            }

        output_path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
