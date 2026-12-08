#!/usr/bin/env python3
"""Export a Continuumatrice authoring manifest to XML v4 and local card art."""

from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any


ESSENCE_ORDER = "MSOGEAQCJBRLVTDN"
ESSENCE_ALIASES = {"P": "D"}
IMAGE_EXTENSIONS = {".png", ".jpg", ".jpeg", ".webp", ".bmp", ".gif", ".svg"}
PROPERTY_NAME = re.compile(r"^[A-Za-z_][A-Za-z0-9_.-]*$")
COLLECTOR_NUMBER = re.compile(r"^[^/\\\x00-\x1f]+$")


class ExportError(ValueError):
    pass


def fail(where: str, message: str) -> None:
    raise ExportError(f"{where}: {message}")


def object_at(value: Any, where: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        fail(where, "must be an object")
    return value


def only_keys(value: dict[str, Any], allowed: set[str], where: str) -> None:
    extra = sorted(set(value) - allowed)
    if extra:
        fail(where, "unsupported field(s): " + ", ".join(extra))


def string_at(value: Any, where: str, *, required: bool = True) -> str | None:
    if value is None and not required:
        return None
    if not isinstance(value, str):
        fail(where, "must be a string")
    value = value.strip()
    if required and not value:
        fail(where, "must not be empty")
    return value


def normalize_identity(value: str, where: str) -> str:
    codes = value.upper().replace("P", "D")
    unknown = sorted(set(codes) - set(ESSENCE_ORDER))
    if unknown:
        fail(where, "unsupported Essence code(s): " + ", ".join(unknown))
    return "".join(code for code in ESSENCE_ORDER if code in codes)


def normalize_cost(value: str, where: str) -> str:
    """Validate authored tokens without calculating or reordering a cost."""
    result: list[str] = []
    index = 0
    while index < len(value):
        if value[index].isspace():
            index += 1
            continue
        if value[index] == "{":
            end = value.find("}", index + 1)
            if end < 0:
                fail(where, "unclosed Essence cost token")
            token = value[index + 1 : end].strip()
            if token.isdigit():
                result.append("{" + token + "}")
            elif len(token) == 1 and token.upper() in ESSENCE_ORDER + "P":
                result.append("{" + ESSENCE_ALIASES.get(token.upper(), token.upper()) + "}")
            else:
                fail(where, f"unsupported Essence cost token {{{token}}}")
            index = end + 1
            continue
        number = re.match(r"\d+", value[index:])
        if number:
            result.append(number.group(0))
            index += len(number.group(0))
            continue
        code = value[index].upper()
        if code not in ESSENCE_ORDER + "P":
            fail(where, f"unsupported Essence cost code {value[index]!r}")
        result.append(ESSENCE_ALIASES.get(code, code))
        index += 1
    return "".join(result)


def safe_image(source_root: Path, value: Any, where: str) -> Path | None:
    raw = string_at(value, where, required=False)
    if raw is None:
        return None
    relative = Path(raw)
    if relative.is_absolute() or ".." in relative.parts:
        fail(where, "must be a relative path inside the source directory")
    image = (source_root / relative).resolve()
    root = source_root.resolve()
    if image != root and root not in image.parents:
        fail(where, "resolves outside the source directory")
    if image.suffix.lower() not in IMAGE_EXTENSIONS:
        fail(where, "must use PNG, JPEG, WebP, BMP, GIF, or SVG")
    if not image.is_file():
        fail(where, f"image does not exist: {raw}")
    return image


def validate_manifest(data: Any, source_root: Path) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    root = object_at(data, "manifest")
    only_keys(root, {"schema_version", "sets", "cards"}, "manifest")
    if root.get("schema_version") != 1:
        fail("schema_version", "must be 1")

    sets_value = root.get("sets")
    if not isinstance(sets_value, list) or not sets_value:
        fail("sets", "must be a non-empty array")
    sets: list[dict[str, Any]] = []
    set_codes: set[str] = set()
    canonical_set_codes: dict[str, str] = {}
    for index, raw in enumerate(sets_value):
        where = f"sets[{index}]"
        item = object_at(raw, where)
        only_keys(item, {"code", "name", "set_type", "releasedate"}, where)
        code = string_at(item.get("code"), f"{where}.code")
        if not re.fullmatch(r"[A-Za-z0-9_-]+", code or ""):
            fail(f"{where}.code", "may contain only letters, digits, underscore, and hyphen")
        key = code.upper()
        if key in set_codes:
            fail(f"{where}.code", f"duplicate set code {code!r}")
        set_codes.add(key)
        canonical_set_codes[key] = code
        set_entry: dict[str, Any] = {
            "code": code,
            "name": string_at(item.get("name"), f"{where}.name"),
        }
        for field in ("set_type", "releasedate"):
            set_entry[field] = string_at(item.get(field), f"{where}.{field}", required=False)
        sets.append(set_entry)

    cards_value = root.get("cards")
    if not isinstance(cards_value, list) or not cards_value:
        fail("cards", "must be a non-empty array")
    cards: list[dict[str, Any]] = []
    names: set[str] = set()
    printing_keys: set[tuple[str, str]] = set()
    for index, raw in enumerate(cards_value):
        where = f"cards[{index}]"
        item = object_at(raw, where)
        only_keys(item, {"name", "text", "properties", "tablerow", "token", "printings"}, where)
        name = string_at(item.get("name"), f"{where}.name")
        key = (name or "").casefold()
        if key in names:
            fail(f"{where}.name", f"duplicate card name {name!r}; group its printings on one card")
        names.add(key)
        card: dict[str, Any] = {"name": name}
        card["text"] = string_at(item.get("text"), f"{where}.text", required=False)

        properties = object_at(item.get("properties", {}), f"{where}.properties")
        checked_properties: dict[str, str] = {}
        for prop_name in sorted(properties):
            if not isinstance(prop_name, str) or not PROPERTY_NAME.fullmatch(prop_name):
                fail(f"{where}.properties", f"invalid XML property name {prop_name!r}")
            prop_value = string_at(properties[prop_name], f"{where}.properties.{prop_name}", required=False)
            if prop_value is None:
                continue
            if prop_name == "essence":
                prop_value = normalize_identity(prop_value, f"{where}.properties.essence")
            elif prop_name == "essencecost":
                prop_value = normalize_cost(prop_value, f"{where}.properties.essencecost")
            elif prop_name == "essencevalue":
                try:
                    float(prop_value)
                except ValueError:
                    fail(f"{where}.properties.essencevalue", "must be numeric")
                if not re.fullmatch(r"\d+(?:\.\d+)?", prop_value):
                    fail(f"{where}.properties.essencevalue", "must be a nonnegative decimal number")
            checked_properties[prop_name] = prop_value
        card["properties"] = checked_properties

        row = item.get("tablerow")
        if row is not None and (isinstance(row, bool) or row not in (0, 1, 2)):
            fail(f"{where}.tablerow", "must be 0 (Front), 1 (Support), 2 (Command), or null")
        card["tablerow"] = row
        token = item.get("token", False)
        if not isinstance(token, bool):
            fail(f"{where}.token", "must be a boolean")
        card["token"] = token

        printings_value = item.get("printings")
        if not isinstance(printings_value, list) or not printings_value:
            fail(f"{where}.printings", "must be a non-empty array")
        printings: list[dict[str, Any]] = []
        for print_index, raw_printing in enumerate(printings_value):
            pwhere = f"{where}.printings[{print_index}]"
            printing = object_at(raw_printing, pwhere)
            only_keys(printing, {"set", "number", "rarity", "uuid", "muid", "image"}, pwhere)
            set_code = string_at(printing.get("set"), f"{pwhere}.set")
            canonical_code = canonical_set_codes.get((set_code or "").upper())
            if canonical_code is None:
                fail(f"{pwhere}.set", f"unknown set code {set_code!r}")
            number = string_at(printing.get("number"), f"{pwhere}.number")
            if not COLLECTOR_NUMBER.fullmatch(number or ""):
                fail(f"{pwhere}.number", "must not contain path separators or control characters")
            pkey = ((set_code or "").upper(), number or "")
            if pkey in printing_keys:
                fail(pwhere, f"duplicate printing {set_code} #{number}")
            printing_keys.add(pkey)
            entry: dict[str, Any] = {
                "set": canonical_code,
                "number": number,
                "rarity": string_at(printing.get("rarity"), f"{pwhere}.rarity", required=False),
                "uuid": string_at(printing.get("uuid"), f"{pwhere}.uuid", required=False),
                "muid": string_at(printing.get("muid"), f"{pwhere}.muid", required=False),
                "image": safe_image(source_root, printing.get("image"), f"{pwhere}.image"),
            }
            printings.append(entry)
        card["printings"] = sorted(printings, key=lambda p: (p["set"].casefold(), p["number"]))
        cards.append(card)

    return sorted(sets, key=lambda s: s["code"].casefold()), sorted(cards, key=lambda c: c["name"].casefold())


def build_xml(sets: list[dict[str, Any]], cards: list[dict[str, Any]]) -> bytes:
    database = ET.Element("continuumatrice_carddatabase", {"version": "4"})
    sets_node = ET.SubElement(database, "sets")
    for item in sets:
        node = ET.SubElement(sets_node, "set")
        ET.SubElement(node, "name").text = item["code"]
        ET.SubElement(node, "longname").text = item["name"]
        if item["set_type"] is not None:
            ET.SubElement(node, "settype").text = item["set_type"]
        if item["releasedate"] is not None:
            ET.SubElement(node, "releasedate").text = item["releasedate"]

    cards_node = ET.SubElement(database, "cards")
    for item in cards:
        node = ET.SubElement(cards_node, "card")
        ET.SubElement(node, "name").text = item["name"]
        if item["text"] is not None:
            ET.SubElement(node, "text").text = item["text"]
        if item["properties"]:
            props = ET.SubElement(node, "prop")
            for key, value in item["properties"].items():
                ET.SubElement(props, key).text = value
        for printing in item["printings"]:
            attrs = {"num": printing["number"]}
            for attr in ("uuid", "muid", "rarity"):
                if printing[attr] is not None:
                    attrs[attr] = printing[attr]
            ET.SubElement(node, "set", attrs).text = printing["set"]
        if item["token"]:
            ET.SubElement(node, "token").text = "true"
        if item["tablerow"] is not None:
            ET.SubElement(node, "tablerow").text = str(item["tablerow"])
    ET.indent(database, space="  ")
    return b'<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(database, encoding="utf-8") + b"\n"


def output_image_name(card_name: str, printing: dict[str, Any]) -> str:
    # Matches the client's Name_Set_Collector import scheme.
    stem = f"{card_name}_{printing['set']}_{printing['number']}"
    stem = re.sub(r"[\\/:*?\"<>|\x00-\x1f]", "_", stem).strip()
    return stem + printing["image"].suffix.lower()


def export(manifest_path: Path, output_dir: Path, *, check_only: bool = False) -> int:
    try:
        document = json.loads(manifest_path.read_text(encoding="utf-8"))
    except OSError as exc:
        fail(str(manifest_path), str(exc))
    except json.JSONDecodeError as exc:
        fail(str(manifest_path), f"invalid JSON at line {exc.lineno}, column {exc.colno}: {exc.msg}")

    sets, cards = validate_manifest(document, manifest_path.resolve().parent)
    xml = build_xml(sets, cards)
    images = [(output_image_name(card["name"], printing), printing["image"])
              for card in cards for printing in card["printings"] if printing["image"] is not None]
    image_names = [name.casefold() for name, _ in images]
    if len(set(image_names)) != len(image_names):
        fail("images", "two printing images resolve to the same output filename")
    if check_only:
        print(f"Valid: {len(cards)} cards, {len(sets)} sets, {len(images)} images")
        return 0

    output_dir = output_dir.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)
    custom_dir = output_dir / "pics" / "CUSTOM"
    custom_dir.mkdir(parents=True, exist_ok=True)
    # Stage all writes so validation or I/O failures never leave a partial cards.xml.
    with tempfile.TemporaryDirectory(prefix=".continuum-card-export-", dir=output_dir) as staging_name:
        staging = Path(staging_name)
        staged_xml = staging / "cards.xml"
        staged_xml.write_bytes(xml)
        staged_images = staging / "images"
        staged_images.mkdir()
        for name, source in images:
            shutil.copyfile(source, staged_images / name)
        for name, _ in images:
            (staged_images / name).replace(custom_dir / name)
        staged_xml.replace(output_dir / "cards.xml")
    print(f"Exported {len(cards)} cards, {len(sets)} sets, {len(images)} images to {output_dir}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="JSON authoring manifest")
    parser.add_argument("output", type=Path, nargs="?", help="output directory (default: ./continuum-export)")
    parser.add_argument("--check", action="store_true", help="validate inputs without writing output")
    args = parser.parse_args()
    try:
        return export(args.manifest, args.output or Path("continuum-export"), check_only=args.check)
    except ExportError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
