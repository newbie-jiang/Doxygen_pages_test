from pathlib import Path
from pypdf import PdfReader

for pdf_path in Path('.').glob('*.pdf'):
    reader = PdfReader(str(pdf_path))
    text_parts = []
    for page in reader.pages:
        page_text = page.extract_text() or ''
        text_parts.append(page_text)
    output_path = pdf_path.with_suffix('.txt')
    output_path.write_text('\n'.join(text_parts), encoding='utf-8')
    print(f"Extracted {pdf_path} -> {output_path}")
