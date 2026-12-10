# Continuumatrice Cockatrice Feature Inventory

Status: Port 0 compatibility changes merged in PR #25, and the card-data contract and fixtures merged in PR #26. The developer reports that the current branch compiles locally. GitHub reports no workflow runs or commit statuses for the merge commits checked on 2026-12-09. The live two-player checks for custom piles, Essence, disconnect/reconnect, and replay remain pending. The direct MSE JSON adapter is proposed in MSE Templates PR #40.

## Summary

Continuumatrice is already a Cockatrice-derived C++/Qt client and server. The first porting step is therefore to preserve and selectively adapt existing systems, not reimplement the Cockatrice client, deck editor, multiplayer protocol, or replay framework.

The authoring-to-card-catalogue pipeline now has a deterministic JSON-manifest exporter and validator. A direct MSE adapter remains a separate integration; the manifest contract keeps MSE fields explicit without depending on private `.mse-set` parsing.

## Capability inventory

| Capability | Status in Continuumatrice | Evidence / implementation | Porting decision |
|---|---|---|---|
| Desktop client, card table, deck editor, database browser | Inherited, Continuumatrice-branded | The repository describes itself as a standalone client based on Cockatrice. Its EDHRec/Commander context and tab-menu entry points were removed in the Port 0 compatibility update. | Reuse the existing client and editor. Keep Magic-specific browser actions out of the Continuumatrice UI. |
| Multiplayer rooms, server synchronization, accounts, replay framework | Inherited, with a dedicated Continuum server target | Continuum-Servatrice is built from the existing Servatrice implementation and documents accounts, lobbies, rooms, replays, game synchronization, TCP/WebSocket, and MySQL. | Reuse. Verify fork-specific state across local and dedicated-server play. |
| Product identity and user data isolation | Fork-specific and implemented | Application identity is set in main.cpp; documentation lists Continuumatrice-specific app/profile/cache paths and continuumatrice:// handling. | Preserve. Do not claim or overwrite Cockatrice paths, executable, desktop entry, URL scheme, or user data. |
| Card database loading | Continuumatrice XML v4 plus legacy Cockatrice XML v4 input | README and the card-data guide now agree: the native root is continuumatrice_carddatabase; the parser also accepts cockatrice_carddatabase v4 input. | Preserve both supported roots in generated exports. |
| Card authoring export/import | JSON manifest exporter, validator, and contract/fixtures merged; MSE adapter review pending | `tools/continuum-card-export/export_cards.py` validates authoring data and emits deterministic native XML v4 plus matching optional art. The sibling MSE JSON exporter is proposed in [MSE Templates PR #40](https://github.com/Continuum-Universes-Studio/Continuum-Universes-MSE-Templates/pull/40); no MSE-generated manifest has been validated yet. | Keep the manifest adapter small; validate an actual MSE export against the schema and importer before claiming end-to-end authoring integration. |
| Card catalogue search | Essence, faction, numeric stats, and keyword search implemented | `faction:` searches the scalar faction property. `keyword:` / `keywords:` searches individual values in the comma-separated `keywords` property. MSE's `keyword_usage(card, unique:true)` is the appropriate structured source for populating that field; the XML exporter still needs to emit it. | Preserve precise metadata-backed search. Do not infer keyword names from rendered rules text. |
| Front / Support / Command presentation | Implemented as visual table rows | The battlefield guide maps XML tablerow 0/1/2 to Front/Support/Command and states that the server still sees one table zone. | Preserve as presentation. Do not treat these bands as independent gameplay zones without a separate rules decision. |
| Limbo / Refuge / Oblivion | Fork-specific, implemented as public server-backed piles | The special-piles guide describes three public piles, standard move/view interactions, and matching client/server requirements. Server_Player::setupZones registers each public zone. | Preserve stable wire names and shared local/dedicated server setup. Verify multiplayer, reconnect, and replay. |
| 16-type Essence pool | Fork-specific, implemented with server-owned counters | essence_counter.h defines the shared symbol order and P-to-D normalization. Server_Player initializes the counters and clamps balance changes. EssencePoolItem renders controls while reading server-owned CounterState. | Preserve the counter names/order and server authority. Do not add automatic generation, spending, or cost rules in this client-layer port unless separately specified. |
| Reconnect and replay of Essence / custom piles | Supported by the inherited state/protocol design; fresh end-to-end verification is pending | Project documentation states counter snapshots/replays/reconnect use the existing protocol and calls for manual verification of custom piles and counters. | Keep existing serialization. Validate rather than create a second replay/state system. |
| Magic Oracle / Scryfall catalogue download | Intentionally excluded | README states that no MTG catalogue is required and excludes automatic Magic imports; server hosting instructions use WITH_ORACLE=OFF. | Keep excluded from normal Continuumatrice builds and setup. |
| Magic-specific deck legality and EDHRec entry points | Magic-only UI entry points removed | The card-browser context actions, deck-editor signal chain, and Tabs-menu EDHRec action were removed. No Magic-specific deck legality was added. | Keep the generic client focused on Continuum Universes. Assess any other external integrations separately before exposing them. |
| Cross-platform release validation | Incomplete / unverified | README warns that packaging changes in draft pull requests are not released or validated and lists full multi-platform validation as separate engineering work. | Track separately after core card-data workflow; do not claim release readiness from source inspection alone. |

## Compatibility boundaries to preserve

- Keep the client application identity, settings/cache locations, executable/install identity, URL scheme, and launcher separate from Cockatrice.
- Keep the existing card loader backward-compatible with legacy Cockatrice XML while making the Continuumatrice format explicit.
- Keep Limbo, Refuge, and Oblivion public and registered in both local and dedicated server paths; their wire names are protocol identifiers.
- Keep Essence balances in server-authoritative runtime counters, not card definitions or UI-owned mutable values.
- D is the canonical Essence code. Normalize P to D only when reading legacy card data, snapshots, or replays; all new metadata and match state use D.
- Keep Front/Support/Command as display labels over the current shared table zone until game rules explicitly require another model.
- Preserve upstream attribution, license headers, and GPL obligations documented by the repository.

## Port 0 findings and resolution

1. **XML root documentation — fixed.** README now states that Continuumatrice XML v4 uses the continuumatrice_carddatabase root and that legacy cockatrice_carddatabase v4 remains accepted.
2. **Essence comment — fixed.** The server setup comment now agrees with the helper's canonical order: M,S,O,G,E,A,Q,C,J,B,R,L,V,T,D,N. D is canonical; P is a legacy input alias.
3. **Commander/EDHRec UI — fixed.** Removed the card-browser Commander detection and EDHRec actions, their deck-editor signal chain, the home-screen EDHRec button, and the top-level EDHRec tab action. The first desktop CI run caught the stale `HomeWidget` connection; it was removed with the unused member in commit `851f231`.
4. **Runtime verification — pending.** The user reports that the current branch compiles locally. The earlier desktop and CodeQL failure from the stale EDHRec home-screen connection was fixed in `851f231`; the earlier Servatrice Debian job compiled and linked but failed at package renaming, so its test step was skipped. GitHub reports no workflow runs or commit statuses for merge commits `1406978` (PR #25) and `8eb33b0` (PR #26), checked 2026-12-09. No two-player local or dedicated-server match has been reported, so custom piles, Essence, reconnect, and replay remain unverified.

## Manual smoke checklist

Port 0 changes are merged and the developer reports a successful local compile. GitHub currently shows no workflow runs/statuses for the merge commits. The following interactive checks remain pending.

- [ ] Launch Continuumatrice beside Cockatrice and verify separate process identity, profile paths, settings, and URL handler.
- [ ] Load a native Continuumatrice XML v4 set and a legacy Cockatrice XML v4 set; verify card lookup and matching custom images.
- [ ] Start a local two-player match and verify Front/Support/Command labels without changing the single table-zone protocol.
- [ ] Move cards to and from Limbo, Refuge, and Oblivion; verify visibility, view menus, counters, and both player orientations.
- [ ] Gain, spend, and set Essence; verify nonnegative server-enforced values and that spectators can observe but not modify them.
- [ ] Disconnect/reconnect and verify Essence balances and all three custom pile contents are restored.
- [ ] Replay the same match and verify the final Essence balances and pile contents match the live state.
- [ ] Repeat custom-state checks against a matching Continuum-Servatrice build.
- [ ] Verify Oracle/Magic catalogue downloading is absent from the normal Continuumatrice configuration.

## Recommended next steps

1. Review and run the direct MSE JSON adapter proposed in [MSE Templates PR #40](https://github.com/Continuum-Universes-Studio/Continuum-Universes-MSE-Templates/pull/40); validate its output against the schema and importer.
2. Update the MSE XML exporter to write `<prop><keywords>` from `keyword_usage(card, unique:true)`, then verify `keyword:` searches against a real exported set. The Continuumatrice reader and contract are ready for this field.
3. Continue issue #19 and #20 for remaining approved fields, especially the card-type vocabulary; do not add guessed semantics.
4. Complete issue #23's live replay/reconnect scenario. The upstream review procedure is in [continuumatrice-upstream-integration.md](continuumatrice-upstream-integration.md), proposed for issue #24.

## Source references

- [Continuumatrice README](../README.md)
- [Card data and profile isolation](continuumatrice-card-data.md)
- [Card export field contract](continuumatrice-card-contract.md)
- [Cockatrice upstream review procedure](continuumatrice-upstream-integration.md)
- [Special piles](continuumatrice-special-piles.md)
- [Essence pools](continuumatrice-match-essence.md)
- [Battlefield bands](continuumatrice-battlefield.md)
- [Continuum-Servatrice hosting](continuum-servatrice-hosting.md)
- [Application identity](../cockatrice/src/main.cpp)
- [Card database context actions](../cockatrice/src/interface/widgets/deck_editor/card_database_view.cpp)
- [Tabs menu and EDHRec entry point removal](../cockatrice/src/interface/widgets/tabs/tab_supervisor.cpp)
- [Special zones and server counters](../libcockatrice_network/libcockatrice/network/server/remote/game/server_player.cpp)
- [Essence protocol identifiers](../libcockatrice_utility/libcockatrice/utility/essence_counter.h)
- [Essence pool display](../cockatrice/src/game_graphics/player/essence_pool_item.cpp)
