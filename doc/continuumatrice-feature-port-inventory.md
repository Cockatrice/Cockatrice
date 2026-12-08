# Continuumatrice Cockatrice Feature Inventory

Status: implementation audit for issue #16. This document records current repository behavior from source and project documentation. It does not claim that the listed client/server paths have passed a fresh build or live-match validation.

## Summary

Continuumatrice is already a Cockatrice-derived C++/Qt client and server. The first porting step is therefore to preserve and selectively adapt existing systems, not reimplement the Cockatrice client, deck editor, multiplayer protocol, or replay framework.

The highest-value missing feature is the authoring-to-card-catalogue pipeline. The current repository documents XML v4 loading and image matching, but says a repeatable exporter/converter from Magic Set Editor or the canonical card source remains separate work.

## Capability inventory

| Capability | Status in Continuumatrice | Evidence / implementation | Porting decision |
|---|---|---|---|
| Desktop client, card table, deck editor, database browser | Inherited, Continuumatrice-branded | The repository describes itself as a standalone client based on Cockatrice. The inherited deck database view still contains an EDHRec/Commander context action. | Reuse the existing client and editor. Audit and remove or disable Magic-only context actions that have no Continuum Universes purpose. |
| Multiplayer rooms, server synchronization, accounts, replay framework | Inherited, with a dedicated Continuum server target | Continuum-Servatrice is built from the existing Servatrice implementation and documents accounts, lobbies, rooms, replays, game synchronization, TCP/WebSocket, and MySQL. | Reuse. Verify fork-specific state across local and dedicated-server play. |
| Product identity and user data isolation | Fork-specific and implemented | Application identity is set in main.cpp; documentation lists Continuumatrice-specific app/profile/cache paths and continuumatrice:// handling. | Preserve. Do not claim or overwrite Cockatrice paths, executable, desktop entry, URL scheme, or user data. |
| Card database loading | Fork-specific boundary over inherited XML v4 parsing | The card-data guide documents Continuumatrice XML v4 and legacy Cockatrice XML v4 support, customsets, card images, and image matching. | Preserve compatibility with existing sets. Resolve the documentation conflict noted below before changing the root/schema contract. |
| Card authoring export/import | Missing pipeline | The card-data guide says MSE's project format is not XML v4 and calls for an export script/template or conversion pipeline. README also lists a native importer as separate work. | Implement after the card field contract is agreed; do not connect to Magic/Scryfall downloads. |
| Front / Support / Command presentation | Implemented as visual table rows | The battlefield guide maps XML tablerow 0/1/2 to Front/Support/Command and states that the server still sees one table zone. | Preserve as presentation. Do not treat these bands as independent gameplay zones without a separate rules decision. |
| Limbo / Refuge / Oblivion | Fork-specific, implemented as public server-backed piles | The special-piles guide describes three public piles, standard move/view interactions, and matching client/server requirements. Server_Player::setupZones registers each public zone. | Preserve stable wire names and shared local/dedicated server setup. Verify multiplayer, reconnect, and replay. |
| 16-type Essence pool | Fork-specific, implemented with server-owned counters | essence_counter.h defines the shared symbol order and P-to-D normalization. Server_Player initializes the counters and clamps balance changes. EssencePoolItem renders controls while reading server-owned CounterState. | Preserve the counter names/order and server authority. Do not add automatic generation, spending, or cost rules in this client-layer port unless separately specified. |
| Reconnect and replay of Essence / custom piles | Supported by the inherited state/protocol design; fresh end-to-end verification is pending | Project documentation states counter snapshots/replays/reconnect use the existing protocol and calls for manual verification of custom piles and counters. | Keep existing serialization. Validate rather than create a second replay/state system. |
| Magic Oracle / Scryfall catalogue download | Intentionally excluded | README states that no MTG catalogue is required and excludes automatic Magic imports; server hosting instructions use WITH_ORACLE=OFF. | Keep excluded from normal Continuumatrice builds and setup. |
| Magic-specific deck legality and external services | Inherited residue / intentionally excluded pending audit | card_database_view.cpp contains Commander detection and EDHRec menu actions. The README says Continuumatrice does not enforce game rules automatically. | Do not carry over Magic legality assumptions. Review and remove or gate EDHRec actions as part of the baseline cleanup. |
| Cross-platform release validation | Incomplete / unverified | README warns that packaging changes in draft pull requests are not released or validated and lists full multi-platform validation as separate engineering work. | Track separately after core card-data workflow; do not claim release readiness from source inspection alone. |

## Compatibility boundaries to preserve

- Keep the client application identity, settings/cache locations, executable/install identity, URL scheme, and launcher separate from Cockatrice.
- Keep the existing card loader backward-compatible with legacy Cockatrice XML while making the Continuumatrice format explicit.
- Keep Limbo, Refuge, and Oblivion public and registered in both local and dedicated server paths; their wire names are protocol identifiers.
- Keep Essence balances in server-authoritative runtime counters, not card definitions or UI-owned mutable values.
- Treat P-to-D as a legacy-boundary migration only. New metadata and match state should use D.
- Keep Front/Support/Command as display labels over the current shared table zone until game rules explicitly require another model.
- Preserve upstream attribution, license headers, and GPL obligations documented by the repository.

## Audit findings to resolve

1. **README/schema wording conflicts with the card-data guide.** README says the inherited card XML root remains, while the card-data guide says Continuumatrice generates/accepts a Continuumatrice-specific root and also accepts the legacy Cockatrice root. Confirm the parser and settle on one accurate description before implementing the exporter.
2. **Stale Essence comment in server setup.** server_player.cpp initializes counters by iterating EssenceCounter::symbols(), whose current order uses D, but the nearby comment still lists P. Update the comment when this source area is next edited.
3. **Commander/EDHRec residue remains in the generic card browser.** The repository's product boundary excludes Magic-specific workflows, but card_database_view.cpp still exposes EDHRec card/Commander actions. Decide whether to remove or hide these.
4. **Live-state behavior is documented but not freshly verified.** The special-piles guide says the change was not compiled or visually run; the Essence guide says its implementation was not compiled or tested in a live match. Do not mark replay/reconnect parity as verified until the smoke scenarios below pass.

## Manual smoke checklist

This checklist is proposed for maintainers; it was not run as part of this documentation audit.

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

1. Resolve the XML-root wording and approved card-field mapping in issue #17.
2. Implement the repeatable authoring-source exporter and validator in issue #18.
3. Adapt the card database/search and deck editor only after the field contract and confirmed game rules are available.
4. Use issue #23 to verify custom state through replay/reconnect; use issue #24 to make upstream updates reviewable.

## Source references

- [Continuumatrice README](../README.md)
- [Card data and profile isolation](continuumatrice-card-data.md)
- [Special piles](continuumatrice-special-piles.md)
- [Essence pools](continuumatrice-match-essence.md)
- [Battlefield bands](continuumatrice-battlefield.md)
- [Continuum-Servatrice hosting](continuum-servatrice-hosting.md)
- [Application identity](../cockatrice/src/main.cpp)
- [Card database context actions](../cockatrice/src/interface/widgets/deck_editor/card_database_view.cpp)
- [Special zones and server counters](../libcockatrice_network/libcockatrice/network/server/remote/game/server_player.cpp)
- [Essence protocol identifiers](../libcockatrice_utility/libcockatrice/utility/essence_counter.h)
- [Essence pool display](../cockatrice/src/game_graphics/player/essence_pool_item.cpp)
