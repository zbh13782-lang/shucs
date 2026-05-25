#!/usr/bin/env python3
"""Generate 计算机组成原理实验报告 (.docx) following the fixed template."""

import argparse
import json
from pathlib import Path

try:
    from docx import Document
    from docx.shared import Pt, Cm, Inches, RGBColor
    from docx.enum.text import WD_ALIGN_PARAGRAPH
    from docx.enum.style import WD_STYLE_TYPE
except ImportError as e:
    raise RuntimeError("python-docx is required. Install with: pip install python-docx") from e

# Chinese numerals for report numbers
CN_NUMS = {
    1: '一', 2: '二', 3: '三', 4: '四', 5: '五',
    6: '六', 7: '七', 8: '八', 9: '九', 10: '十',
    11: '十一', 12: '十二', 13: '十三', 14: '十四',
}


def lab_num_to_cn(n: int) -> str:
    if n in CN_NUMS:
        return CN_NUMS[n]
    return str(n)


def add_run(paragraph, text, font_name='宋体', size=12, bold=False):
    run = paragraph.add_run(text)
    run.font.name = font_name
    run.font.size = Pt(size)
    run.font.bold = bold
    # Set East Asian font
    from docx.oxml.ns import qn
    run._element.rPr.rFonts.set(qn('w:eastAsia'), font_name)
    return run


def add_heading_paragraph(doc, text, level=1):
    """Add a heading using custom formatting (not built-in heading styles)."""
    p = doc.add_paragraph()
    if level == 1:
        add_run(p, text, font_name='黑体', size=14, bold=True)
    elif level == 2:
        add_run(p, text, font_name='黑体', size=12, bold=True)
    elif level == 3:
        add_run(p, text, font_name='宋体', size=12, bold=True)
    return p


def add_body_paragraph(doc, text, font_name='宋体', size=12, bold=False, indent=False):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.line_spacing = 1.5
    if indent:
        pf.first_line_indent = Cm(0.74)
    add_run(p, text, font_name=font_name, size=size, bold=bold)
    return p


def add_code_paragraph(doc, code_text):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.line_spacing = 1.0
    run = p.add_run(code_text)
    run.font.name = 'Courier New'
    run.font.size = Pt(9)
    from docx.oxml.ns import qn
    run._element.rPr.rFonts.set(qn('w:eastAsia'), '宋体')
    return p


def add_image_paragraph(doc, image_path, width_inches=5.5):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run()
    run.add_picture(str(image_path), width=Inches(width_inches))
    return p


def build_header(doc, lab_number_cn: str, student_name: str, student_id: str,
                 time_slot: str, seat: str, teacher: str, experiment_name: str):
    """Build the title block at the top of the report."""
    # Line 1: 上海大学  计算机学院
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    add_run(p, '上海大学  计算机学院', font_name='黑体', size=16, bold=True)

    # Line 2: 《计算机组成原理实验》报告X
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    add_run(p, f'《计算机组成原理实验》报告{lab_number_cn}', font_name='黑体', size=16, bold=True)

    # Line 3: student info
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    add_run(p, f'姓名     {student_name}           学号   {student_id}', font_name='宋体', size=12)

    # Line 4: time info
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    add_run(p, f'时间     {time_slot}  机位   {seat}  指导教师   {teacher}', font_name='宋体', size=12)

    # Line 5: experiment name
    p = doc.add_paragraph()
    add_run(p, f'实验名称:     {experiment_name}', font_name='宋体', size=12, bold=True)


def build_section_1(doc, purposes: list[str]):
    """一、实验目的"""
    add_heading_paragraph(doc, '一、实验目的', level=1)
    for i, purpose in enumerate(purposes, 1):
        add_body_paragraph(doc, f'{i}. {purpose}')


def build_section_2(doc, principle_data: dict, mode: str = 'text'):
    """二、实验原理 — from extracted PPT data"""
    add_heading_paragraph(doc, '二、实验原理', level=1)

    if mode == 'images':
        for slide in principle_data.get('slides', []):
            img_path = slide.get('image')
            if img_path and Path(img_path).exists():
                add_image_paragraph(doc, img_path)
    elif mode == 'text':
        for slide in principle_data.get('slides', []):
            text = slide.get('text', '')
            if text:
                # Split into lines and add as paragraphs
                for line in text.split('\n'):
                    line = line.strip()
                    if line:
                        add_body_paragraph(doc, line, indent=True)
    elif mode == 'mixed':
        # Use text when available, images as fallback
        text_slides = {s['slide']: s for s in principle_data.get('slides_text', [])}
        image_slides = {s['slide']: s for s in principle_data.get('slides_images', [])}

        all_slide_nums = sorted(set(text_slides.keys()) | set(image_slides.keys()))
        for sn in all_slide_nums:
            text_entry = text_slides.get(sn)
            img_entry = image_slides.get(sn)

            if text_entry and text_entry.get('text', '').strip():
                for line in text_entry['text'].split('\n'):
                    line = line.strip()
                    if line:
                        add_body_paragraph(doc, line, indent=True)
            elif img_entry and Path(img_entry.get('image', '')).exists():
                add_image_paragraph(doc, img_entry['image'])


def build_section_3(doc, tasks: list[dict]):
    """三、实验内容 — each task has 4 sub-sections"""
    add_heading_paragraph(doc, '三、实验内容', level=1)

    for i, task in enumerate(tasks, 1):
        # Task heading
        title = task.get('title', f'实验任务{i}')
        add_heading_paragraph(doc, f'{i}．{title}', level=2)

        # Sub-sections
        for sub_key, sub_label in [
            ('steps', '实验步骤'),
            ('phenomena', '实验现象'),
            ('data_analysis', '数据记录、分析与处理'),
            ('conclusion', '实验结论'),
        ]:
            add_heading_paragraph(doc, sub_label, level=3)
            content = task.get(sub_key, '')
            if content:
                # Check if content contains code blocks (marked with ``````)
                parts = content.split('```')
                for pi, part in enumerate(parts):
                    if pi % 2 == 0:
                        # Normal text
                        for line in part.split('\n'):
                            line = line.strip()
                            if line:
                                add_body_paragraph(doc, line, indent=True)
                    else:
                        # Code block
                        add_code_paragraph(doc, part)

        # Insert task images if provided
        for img_path in task.get('images', []):
            if Path(img_path).exists():
                add_image_paragraph(doc, img_path)


def build_section_4(doc, suggestions: list[str]):
    """四、建议和体会"""
    add_heading_paragraph(doc, '四、建议和体会', level=1)
    for i, s in enumerate(suggestions, 1):
        add_body_paragraph(doc, f'{i}、{s}')


def build_section_5(doc, questions: list[dict]):
    """五、思考题"""
    add_heading_paragraph(doc, '五、思考题', level=1)
    if not questions:
        add_body_paragraph(doc, '无')
    else:
        for q in questions:
            question_text = q.get('question', '')
            answer_text = q.get('answer', '')
            if question_text:
                add_body_paragraph(doc, question_text, bold=True)
            if answer_text:
                add_body_paragraph(doc, answer_text, indent=True)


def main():
    parser = argparse.ArgumentParser(description='Generate 计算机组成原理实验报告 (.docx)')
    parser.add_argument('--input', required=True, help='JSON input file with report data')
    parser.add_argument('--output', required=True, help='Output .docx file path')
    args = parser.parse_args()

    input_path = Path(args.input)
    output_path = Path(args.output)

    if not input_path.exists():
        raise FileNotFoundError(f"Input not found: {input_path}")

    data = json.loads(input_path.read_text(encoding='utf-8'))

    # Required fields
    lab_number = data['lab_number']
    student_name = data['student_name']
    student_id = data['student_id']
    experiment_name = data['experiment_name']

    # Optional fields with defaults
    time_slot = data.get('time_slot', '')
    seat = data.get('seat', '')
    teacher = data.get('teacher', '')

    # Create document
    doc = Document()

    # Set default font
    style = doc.styles['Normal']
    style.font.name = '宋体'
    style.font.size = Pt(12)
    style.paragraph_format.line_spacing = 1.5
    from docx.oxml.ns import qn
    style.element.rPr.rFonts.set(qn('w:eastAsia'), '宋体')

    # Set page margins
    for section in doc.sections:
        section.top_margin = Cm(2.54)
        section.bottom_margin = Cm(2.54)
        section.left_margin = Cm(3.17)
        section.right_margin = Cm(3.17)

    # Build report
    lab_cn = lab_num_to_cn(lab_number)
    build_header(doc, lab_cn, student_name, student_id, time_slot, seat, teacher, experiment_name)

    # Section 1
    purposes = data.get('section_1_purposes', [])
    build_section_1(doc, purposes)

    # Section 2 (实验原理) — from PPT extraction data
    principle_data = data.get('section_2_principle', {})
    principle_mode = data.get('principle_mode', 'text')
    build_section_2(doc, principle_data, principle_mode)

    # Section 3
    tasks = data.get('section_3_tasks', [])
    build_section_3(doc, tasks)

    # Section 4
    suggestions = data.get('section_4_suggestions', [])
    build_section_4(doc, suggestions)

    # Section 5
    questions = data.get('section_5_questions', [])
    build_section_5(doc, questions)

    # Save
    output_path.parent.mkdir(parents=True, exist_ok=True)
    doc.save(str(output_path))
    print(f"Report saved to: {output_path}")


if __name__ == '__main__':
    main()
