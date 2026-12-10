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
| `type:Character AND faction:"Imperial Coalition"` | Character cards matching that faction. |
| `attack>=5 armour>=2 health>=8` | Cards meeting all three numeric stat conditions. `atk`, `armor`, and `hp` remain accepted aliases. |

Select Essence symbols with the **Essence** picker next to the search box. Its mode controls whether selected symbols are included, excluded, or matched exactly. The “Essence identity” mode reads the native `essence` property; older Cockatrice data can still fall back to `coloridentity`.

Faction is a scalar text property in the current MSE game and XML exporter. Keyword names are not exported as a separate property; they appear within the card's rules text. Use ordinary text search when looking for wording, but that does not distinguish a keyword from the same word in rules text. A dedicated keyword filter depends on a future explicit keyword field in the card-data contract.

## Search behavior

- Free text searches card names and localized names.
- Type, set, rarity, faction, and numeric stat terms combine with free text.
- Set and rarity matches inspect printings, so a card matches if any printing satisfies the term.
- Faction and rarity matching are case-insensitive. Faction uses a substring match; quote values containing spaces.
- Empty optional fields do not match a query for that field.

The search filters static card metadata only. It does not evaluate card rules or alter match state.
