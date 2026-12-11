#!/usr/bin/env python3
"""Verify content fidelity between the source PPTX and src/content.json."""

import json
import re
import sys
from pathlib import Path

from pptx import Presentation
from pptx.enum.shapes import MSO_SHAPE_TYPE

ROOT = Path(__file__).resolve().parent.parent
PPTX = (
    Path(sys.argv[1]).expanduser().resolve()
    if len(sys.argv) > 1
    else ROOT.parent / "documentos" / "presentacion.pptx"
)
CONTENT = ROOT / "src" / "content.json"


def norm(value: str) -> str:
    value = value.replace("\u00a0", " ").replace("\u200b", "")
    return re.sub(r"\s+", " ", value).strip()


def shape_texts(shapes):
    for shape in shapes:
        if shape.shape_type == MSO_SHAPE_TYPE.GROUP:
            yield from shape_texts(shape.shapes)
        if shape.has_text_frame:
            for paragraph in shape.text_frame.paragraphs:
                text = "".join(run.text for run in paragraph.runs)
                if norm(text):
                    yield text
        if shape.has_table:
            for row in shape.table.rows:
                for cell in row.cells:
                    if norm(cell.text):
                        yield cell.text


def json_texts(value, key=None):
    if isinstance(value, dict):
        for child_key, child in value.items():
            yield from json_texts(child, child_key)
    elif isinstance(value, list):
        for child in value:
            yield from json_texts(child, key)
    elif isinstance(value, str):
        if key in {"alt", "key", "variant", "id"}:
            return
        if norm(value):
            yield value


def main() -> int:
    if not PPTX.exists():
        print(
            f"PPTX not found: {PPTX}\n"
            "Pass the original PPTX path as the first argument.",
            file=sys.stderr,
        )
        return 2
    if not CONTENT.exists():
        print(f"Content JSON not found: {CONTENT}", file=sys.stderr)
        return 2

    presentation = Presentation(PPTX)
    pptx_units = []
    for slide in presentation.slides:
        pptx_units.extend(shape_texts(slide.shapes))
        if slide.has_notes_slide:
            notes = slide.notes_slide.notes_text_frame.text
            if norm(notes):
                pptx_units.append(notes)

    content = json.loads(CONTENT.read_text(encoding="utf-8"))
    deck_units = list(json_texts(content))

    pptx_all = norm(" ".join(pptx_units))
    deck_all = norm(" ".join(deck_units))

    missing = sorted({norm(unit) for unit in pptx_units if norm(unit) not in deck_all})
    extra = sorted({norm(unit) for unit in deck_units if norm(unit) not in pptx_all})

    print(f"PPTX text blocks: {len(pptx_units)}")
    print(f"Deck text blocks: {len(deck_units)}")

    if missing:
        print("\nMissing from deck:")
        for unit in missing:
            print(f"  - {unit}")

    if extra:
        print("\nPresent in deck but not found in PPTX:")
        for unit in extra:
            print(f"  - {unit}")

    if missing or extra:
        return 1

    print("\nContent check: OK. Every PPTX text block is present verbatim.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
