from pathlib import Path
from pypdf import PdfReader, PdfWriter

def merge_pdfs(input_paths, output_path: str) -> None:
    writer = PdfWriter()
    for p in input_paths:
        reader = PdfReader(str(p))
        for page in reader.pages:
            writer.add_page(page)
    with open(output_path, "wb") as f:
        writer.write(f)

if __name__ == "__main__":
    import sys
    if len(sys.argv) < 3:
        print("Usage: python merge_pdfs.py output.pdf input1.pdf input2.pdf ...")
        raise SystemExit(1)
    output = sys.argv[1]
    inputs = [Path(p) for p in sys.argv[2:]]
    merge_pdfs(inputs, output)