# Continuumatrice card catalogue search

The card database keeps the existing free-text search and supports Continuum card metadata through the search box and Essence picker. Searches are combined with `AND` by default; use `OR` or parentheses to broaden a query.

## Examples

| Search | Finds |
|---|---|
| `Dragorian` | Cards whose names contain “Dragorian”. |
| `type:Character` | Cards whose card type contains “Character”. |
| `set:CUX` | Cards with a printing in set `CUX`. `e:CUX` is also accepted. |
| `r:fixture` | Cards with a printing whose authored rarity is `fixture`. Rarity values are preserved as authored. |
| `faction:"Imperial Coalition"` | Cards whose scalar `faction` property contains “Imperial Coalition”. |
| `keyword:Flight` | Cards whose exported keyword list contains a keyword name matching “Flight”. `keywords:` is also accepted. |
| `type:Character AND faction:"Imperial Coalition"` | Character cards matching that faction. |
| `attack>=5 armour>=2 health>=8` | Cards meeting all three numeric stat conditions. `atk`, `armor`, and `hp` remain accepted aliases. |

Select Essence symbols with the **Essence** picker next to the search box. Its mode controls whether selected symbols are included, excluded, or matched exactly. The “Essence identity” mode reads the native `essence` property; older Cockatrice data can still fall back to `coloridentity`.

Faction is a scalar text property in the current MSE game and XML exporter. The keyword filter reads the dedicated comma-separated `keywords` property; it does not parse rendered rules text. The MSE exporter should populate this property with `keyword_usage(card, unique:true)` so repeated uses of the same keyword appear once.

## Search behavior

- Free text searches card names and localized names.
- Type, set, rarity, faction, and numeric stat terms combine with free text.
- Set and rarity matches inspect printings, so a card matches if any printing satisfies the term.
- Faction, keyword, and rarity matching are case-insensitive. Faction and keyword names use substring matching; quote values containing spaces.
- Empty optional fields do not match a query for that field.

The search filters static card metadata only. It does not evaluate card rules or alter match state.
