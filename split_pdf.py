from pathlib import Path
from pypdf import PdfReader, PdfWriter

def split_pdf(input_path: str, output_dir: str) -> None:
    in_path = Path(input_path)
    out_dir = Path(output_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    reader = PdfReader(in_path)
    for i, page in enumerate(reader.pages, start=1):
        writer = PdfWriter()
        writer.add_page(page)
        out_file = out_dir / f"{in_path.stem}_page_{i}.pdf"
        with out_file.open("wb") as f:
            writer.write(f)

if __name__ == "__main__":
    import sys
    if len(sys.argv) != 3:
        print("Usage: python split_pdf.py input.pdf output_dir")
        raise SystemExit(1)
    split_pdf(sys.argv[1], sys.argv[2])