# Exporting Continuumatrice card sets

The field-by-field manifest/XML/loader contract and unresolved authoring decisions are documented in [Continuumatrice card-data contract](continuumatrice-card-contract.md).

`tools/continuum-card-export/export_cards.py` converts a small JSON authoring manifest into the native Continuumatrice XML v4 database and copies optional local art into the client's `pics/CUSTOM/` directory. It uses only Python's standard library and does not contact Magic or Scryfall services.

## Run it

The exporter is wired into the CMake build. Configure with your manifest and output directory, then build its target:

```bash
cmake -S . -B build \
  -DCONTINUUMATRICE_CARD_MANIFEST=/path/to/card-set.json \
  -DCONTINUUMATRICE_CARD_EXPORT_DIR="$PWD/build/continuum-card-export"
cmake --build build --target continuumatrice-card-export
```

If `CONTINUUMATRICE_CARD_MANIFEST` is not set, CMake uses the fictional sample manifest. The CMake targets are available when a Python 3 interpreter is found during configuration.

The output contains:

```text
build/continuum-card-export/
  cards.xml
  pics/CUSTOM/Fixture Vanguard_CUX_001.svg
```

The example is deliberately fictional. It includes two sets, a card with two printings, an Essence cost, an image, and a printing without art. `--check` validates the manifest and referenced art without writing files:

```bash
python3 tools/continuum-card-export/export_cards.py \
  tools/continuum-card-export/examples/continuum-sample.json --check
```

The exporter sorts sets, cards, printings, and properties for repeatable output. Re-running it replaces `cards.xml` and art files with matching generated names; it leaves unrelated art files alone. Keep the JSON and source art as the editable source. Treat the generated XML and copied images as build output.

## Manifest mapping

The full JSON Schema is in `tools/continuum-card-export/manifest.schema.json`. `schema_version` is `1`; `sets` lists each set once, and each card's `printings` references those set codes. Cards with multiple printings are entered once and list all printings under that card. To validate without generating output, run `cmake --build build --target continuumatrice-card-export-check`.

| Manifest field | Continuumatrice XML v4 |
| --- | --- |
| `sets[].code`, `name`, `set_type`, `releasedate` | `<sets><set><name>`, `<longname>`, optional `<settype>`, `<releasedate>` |
| `cards[].name`, `text` | `<card><name>`, optional `<text>` |
| `cards[].properties` | Child elements of `<prop>`; keys are XML element names and values are text |
| `cards[].tablerow` | Optional `<tablerow>`: `0` Front, `1` Support, `2` Command |
| `cards[].token` | Optional `<token>true</token>` |
| `printings[].set`, `number`, `rarity`, `uuid`, `muid` | One `<set>` printing with matching text and attributes |
| `printings[].image` | Optional source art copied to `pics/CUSTOM/<card>_<set>_<number>.<ext>` |

Card properties use the existing field contract in [Continuumatrice card fields](continuumatrice-card-fields.md). In particular, the manifest uses `identity`, `attack`, `armour`, and `health` for the native properties. Other string properties can pass through unchanged. `essence` accepts the canonical 16 symbols and legacy `P`; the exporter normalizes `P` to `D` and writes identities in canonical order. `essencecost` accepts single symbols (bare or braced) and generic numeric amounts. It rejects unknown symbols and MTG-specific compound cost syntax rather than guessing. `essencevalue`, when present, must be a nonnegative number and is never derived from cost.

Each card needs at least one printing, and each printing must reference a declared set and have a collector number. Art is optional. When `image` is supplied, the path must stay inside the manifest's directory, point to an existing PNG, JPEG, WebP, BMP, GIF, or SVG file, and have an image filename extension. The copied filename follows the client's `Name_Set_Collector` lookup pattern. The exporter rejects duplicate card names, duplicate set/collector pairs, unsafe image paths, and unknown manifest keys with location-specific errors.

This JSON format is the source adapter contract. An MSE export-template adapter can generate it while keeping MSE's internal field identifiers stable; no changes to the `.mse-set` source format are required for XML generation. It deliberately does not define gameplay rules, deck legality, card aliases beyond the documented `identity` property, or new card categories. The CMake integration exposes both `continuumatrice-card-export` and `continuumatrice-card-export-check` without adding either target to the default build.
