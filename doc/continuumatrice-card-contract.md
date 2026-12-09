# Continuumatrice card-data contract

**Contract version:** 1 (JSON manifest to Continuumatrice XML v4)  
**Status:** Implemented source mapping; several authoring decisions remain open.

This document defines the boundary between authored static card metadata and the client’s existing card database. It does not define runtime rules, card legality, or mutable match state. The manifest schema and exporter are the executable contract; this document explains how its fields are represented and read.

## Field mapping

| Authoring field | XML v4 representation | Existing reader behavior | Contract |
|---|---|---|---|
| `sets[].code` | `<sets><set><name>` and the printing’s `<set>` text | `CardSet` short name; printing links to that set | Required stable set code. References are checked case-insensitively; exported spelling is preserved. |
| `sets[].name` | `<sets><set><longname>` | `CardSet` long name | Required display name. |
| `sets[].set_type` | `<sets><set><settype>` | Optional set property | Omit when absent. |
| `sets[].releasedate` | `<sets><set><releasedate>` | Optional set property | Omit when absent. |
| `cards[].name` | `<card><name>` | `CardInfo::getName()` | Required display name; duplicate names are rejected because the current database groups printings under one card name. |
| `cards[].text` | `<card><text>` | Card rules/flavor text | Optional authored text; no rules are evaluated by the catalogue. |
| `cards[].properties.type` | `<card><prop><type>` | `CardInfo::getCardType()` and existing type filters | Preserved text. The exporter does not impose a closed enum. |
| `cards[].properties.identity` | `<card><prop><identity>` | `CardInfo::getIdentity()`; legacy fallback to `alias` | A card alias/display identity, not Essence identity and not a new unique-ID system. |
| `cards[].properties.attack` | `<card><prop><attack>` | `CardInfo::getAttack()` and attack column/filter | Canonical static card stat. Legacy readers may fall back to `strength`, then the first component of `pt`. |
| `cards[].properties.armour` | `<card><prop><armour>` | `CardInfo::getArmour()` and armour column/filter | Canonical static card stat. Legacy readers may fall back to `armor`, then the middle component of a three-part `pt`. |
| `cards[].properties.health` | `<card><prop><health>` | `CardInfo::getHealth()` and health column/filter | Canonical static card stat. Legacy readers may fall back to `hp`, then the last component of `pt`. |
| `cards[].properties.essence` | `<card><prop><essence>` | `CardInfo::getEssenceTypes()` and Essence filter | Distinct authored Essence identity/types. D is canonical; legacy P is converted to D at this data boundary. Values are emitted in the canonical symbol order. |
| `cards[].properties.essencecost` | `<card><prop><essencecost>` | `CardInfo::getEssenceCost()` and cost filter/display | Optional authored cost. The exporter validates individual symbols and generic numeric amounts; it does not calculate or balance costs. |
| `cards[].properties.essencevalue` | `<card><prop><essencevalue>` | `CardInfo::getEssenceValue()` and value filter/display | Optional nonnegative numeric value. It is never derived from the authored cost. |
| Other `cards[].properties.*` | Child element with the same property name under `<prop>` | Retained in the `CardInfo` property map; only fields with explicit accessors/filters receive dedicated behavior | Pass-through text only. Unknown fields do not acquire gameplay semantics from being present. |
| `cards[].tablerow` | `<card><tablerow>` | Existing Front/Support/Command row presentation | `0` Front, `1` Support, `2` Command; omitted/null leaves placement unset. This is a placement hint, not a rule or legality check. |
| `cards[].token` | `<card><token>true</token>` | Existing token flag | Optional; omitted when false. |
| `cards[].printings[].set` | Printing `<set>` text | `CardInfo` set/printing collection | Must reference a declared set. |
| `cards[].printings[].number` | Printing `<set num="…">` | Printing collector number | Required; path separators and control characters are rejected. |
| `cards[].printings[].rarity` | Printing `<set rarity="…">` | Printing property; existing rarity filter | Optional text, preserved as authored. No rarity order is inferred by the exporter. |
| `cards[].printings[].uuid`, `muid` | Printing attributes `uuid`, `muid` | Existing printing metadata | Optional opaque identifiers; the exporter does not synthesize them. |
| `cards[].printings[].image` | Copied art under `pics/CUSTOM/`; not embedded in XML | Existing custom-art filename lookup | Optional local path contained beneath the manifest directory. Output name is `<card>_<set>_<number>.<ext>`. |

The native root is `<continuumatrice_carddatabase version="4">`. The parser also accepts legacy `<cockatrice_carddatabase version="4">` input. XML v4’s existing generic `<prop>` mechanism is used; this contract does not require a schema-version change.

## Essence boundary

The canonical Essence code is **D**. **P is accepted only as a legacy alias** and normalized to D when importing or exporting Essence metadata. The canonical order is `M,S,O,G,E,A,Q,C,J,B,R,L,V,T,D,N`.

`identity` and `essence` are separate fields: `identity` is a card alias/display value; `essence` is the card’s authored Essence identity/types. A card’s Essence cost and optional numeric Essence value are also separate properties. No value is inferred from another.

## Fixture coverage

`tools/continuum-card-export/examples/continuum-sample.json` is test data, not canon. Its `Fixture …` cards exercise several documented card-type categories, two sets, a card with multiple printings, Essence values/costs, one local art file, and printings with no art. The fixture intentionally contains no faction or keyword taxonomy and defines no abilities or deck rules.

## Open authoring decisions

These questions are intentionally not guessed by the exporter:

1. **Faction source and shape:** Which authoring field is authoritative, can a card have multiple factions, and how are multiple values represented?
2. **Keyword source and shape:** Which authoring field contains keyword values, and are they free-text labels, repeated values, or a delimited string? The exporter currently passes through `properties` without parsing keywords.
3. **Card-type vocabulary:** The exporter preserves the `type` string. Any enforced type hierarchy or subtype split needs an approved, versioned vocabulary.
4. **Rarity taxonomy and ordering:** Printing rarity is preserved as text. The exporter does not validate a canonical rarity list or assign sort order.
5. **Identity semantics:** `identity` currently means a display alias. If cards need a stable machine identity distinct from name/printing identifiers, that requires a separate approved field.
6. **MSE adapter mapping:** The current documentation maps the existing MSE fields `alias`, `strength`, `armor`, and `health` to the native identity/stat fields. Additional MSE authoring fields should be mapped only after their names and cardinality are confirmed.

## Related implementation

- [Exporter and manifest instructions](continuumatrice-card-export.md)
- [Card-field sorting and legacy stat fallbacks](continuumatrice-card-fields.md)
- [Native and legacy XML database behavior](continuumatrice-card-data.md)
