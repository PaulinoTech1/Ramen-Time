## Current progression extension

Session owns CampaignProgress; Arena derives four Soy values at simulation time. Original opening always applies None; rematches use saved loadouts. RTPROGRESS1 is separate, bounded/transactional; existing record layouts remain. RTARENA2 damage bound now37 for Aged eggs; older APK downgrades may reject active upgraded projectiles. Bounded revision/modal/outcome flags trigger a single-editor save batch on semantic changes, not per frame. Resolved defeat freezes combat and late joining cannot undo it. Farewell derives from persisted defeat tick. Music silence uses the existing backend. See progression.md; physical/disk-durability acceptance deferred.

Current indoor rule (owner update): Session::outdoors() gates environmental weather. Interiors, counter dialogue, arrival and combat have no rain rendering, wet surface effects, weather HUD or rain-driven actor response. Exterior/district streets retain weather and the global clock continues. Market opening HUD is compact; touch row hides with assigned controllers; lobby Options enters Continue. See latest_codex_delivery.md. Owner confirmed independent two-player movement; indoor rendered screenshot and relevant host checks passed.

## Current extension: walk-in opening

MarketOpening now owns bounded four-walker exterior/interior navigation alongside its existing dialogue/entrance/fight states. Session still owns all progression; there is no parallel opening engine. Android NEW GAME resets a separate market-campaign save slot, retaining legacy arena-checkpoint; CONTINUE selects the new slot when present. Error on initializing a new slot is surfaced rather than proceeding without persistence.

Scene transitions move the party once, rearm interaction edges and impose30 ticks of doorway cooldown. Interior collision uses circle-expanded counter/table AABBs with axis sliding. Confirm requires proximity. RTOPEN2 adds walking/cooldown fields with max_digits10 float serialization, checksum/range/obstruction validation and transactional loading; RTOPEN1 remains accepted. Other save schemas unchanged. Existing mandatory fortune is deferred until entry, not deleted. Native snapshot count stays55, stage indices3/4 mean walking; Java uses stage!=2 for opening classification.

Decorative egg scatter is240 bounded deterministic presentation samples, uploaded as one geometry batch using the existing VBO enlarged to138240 bytes. No decorative physics actors or additional GPU resources. Collectibles and pooled projectiles remain in Arena. No measured speedup claimed. Camera remains the shared oblique external view; it is not a full follow/orbit camera.

# Architecture (current through Phase 13)

Android-only native C++20/GLES3 game under :app, with the existing :controller-diagnostics module and Java controller lobby. No required network/cloud runtime, city dataset, optional inference or desktop target. Official Gradle/CMake build uses Android Studio JBR; the earlier bootstrap/build-reset descriptions are historical, not the current architecture.

## Ownership and thread model
ControllerActivity/Controllers own event-driven discovery, descriptor-based four-slot reservations, remappable buttons and normalized axes on UI thread. Disconnected identities remain reserved and ambiguous reclamation is explicit. GameActivity publishes a synchronized40-float control packet plus separate collectMask, and invokes native commands for counter/cat/exploration. Native Session and all JNI save/restore/render access share arenaMutex. GL thread consumes up to6 fixed1/60-second steps per callback, bounded100ms catch-up; excess time is discarded. This is local co-op, not network lockstep or a real-time clock.

Session owns MarketOpening, Arena, Restaurant, Narrative, MarketCat, Weather and DistrictWorld. Opening -> unchanged three-phase fight -> post-fight counter or walking mode. Walking is allowed after victory OR team-down, not during opening/live combat or active dialogue/cat menu. Its four walkers are separate presentation/traversal actors; they do not revive or alter encounter HP/ammo. One shared fixed oblique view per small area, whole-party gate transitions; no split-screen or cross-area party split.

## Contracts
Input per player10 floats: moveX/moveZ, aimX/aimZ, quick-throw edge, connected, dodge edge, charge held, cancel edge, interact held; Square uses collectMask. Output stays59 floats: four10-float player rows, global40..45 bossHP/tick/state/attack/phase/outcome,46..49 opening stage/line/selection/ajitama,50 counter-open,51..54 fullness,55..58 PIG-03 Tyrant presentation (trial/judgment/aroma/trial-correct, 0 for any other fight). Outcome45 adds3=walking; existing0/1/2 combat outcomes unchanged. During walking, arena rows remain frozen checkpoint data, not walker positions; world HUD uses worldText JNI. prepareArenaFrame skips encounter presence/cancellation mutation while walking, preserving checkpoints across controller changes. Combat routing otherwise remains unchanged.

Triangle uses the existing Soy sauce binding as post-fight EXPLORE DISTRICT access; it does not add/unlock a combat ability. Cross/R1 at the cyan gate travels; stick walks. Touch uses existing lower-left movement/right-half confirm plus an EXPLORE DISTRICT button. Square/RAMEN COUNTER at Market returns to the restaurant; Canal cannot open Market interactions remotely. Explicit rematch/opening replay returns to Market and unloads walking detail while keeping persistent discoveries and all other records.

## Existing systems
Arena owns4 players/64 pooled eggs, swept3D egg hurt-volume collision, supplies, revive/cure and three GoldenChicken phases with final white-chicken walk-off. Restaurant owns trays/tickets/fullness/hunger; Narrative owns THE RIGHT RAMEN's six encounters/flags/event ledger; MarketCat owns the SAME stray's trust/adoption/hunger/schedule. Weather owns the deterministic Clear/Gathering/Rain/Easing cycle and cosmetic wetness/rain. Domain Expansion remains locked. No original story text or cat-safe notice was rewritten in Phase13.

## Bounded procedural world residency
Two stable area IDs: Market0 and Canal1, each a compact16x12 local stage with walk bounds x[-7,7],z[-3.8,3.8]. Market is already inside the Canal District: these are two subareas, not separate cities. Gate travel abstracts the short connecting walk; it is not a surveyed coordinate transform or continuous city-scale terrain. Walking speed2.4 local units/s is configured simulation behavior, not measured device cadence.

Eight lightweight chunk records (4/area). DistrictWorld owns exactly2 reusable ChunkDetail slots; one nearest party-centroid chunk holds8 high-detail props, next2 mid-detail props, next draws1 low proxy without a detail payload, remaining5 (including all4 other-area chunks) are persistent-unloaded. Fixed4-item insertion sort/arrays, no per-step heap allocation, in-place generation only when residency IDs/LOD change. Shared primitive GLES buffer draws only current-area detail, not both full areas. No background disk streamer, textures/interiors or city-scale asset bundle is claimed. Pop-in/hysteresis/true asynchronous I/O remain future work.

Chunk eviction zeros disposable detail payloads and never owns/delete Session story/cat/economy/weather/checkpoint facts. Floor/connectors remain walkable regardless of decoration residency. A simple Market-counter AABB and outer walking bounds prevent obvious counter/building traversal; no general navigation/city collision solver or NPC body collision. Fixed party-centroid detail prioritization may need tuning when4 players spread out.

## Persistence
Independent bounded explicit records: RTARENA2 (schema1 migration,64KiB), RTOPEN1, RTMEAL1, RTSTORY1, RTCAT1, RTWEATHER1, new RTWORLD1 (each small record <=1KiB). Checksum, supported-version/range/trailing-data checks and transactional restore; no raw struct dumps. RTWORLD stores exploring/area/visited mask/visit counters/four positions; disposable detail rebuilds on load, gates require release/cooldown. Scene compatibility rejects exploring saves over opening/live combat/open counter/dialogue. Missing/corrupt world defaults Market independently of older progress. Records remain lifecycle-captured, not one atomic world transaction; abrupt death before save can lose recent changes. Checksums are corruption detection, not anti-tamper.

GameActivity captures Bundle/private prefs keys fight/opening/meal/story/cat/weather/world and restores once on Activity creation. Surface-only recreation rebuilds GPU resources, not campaign state. Paused/unfocused rendering is on-demand and fixed-step simulation stops; focus loss clears controller actions/feedback. Process recreation remains hardware-unverified for this APK.

## Rendering / measurements
Original placeholder boxes and one shared oblique camera; existing96-line/3072-byte bounded rain pass remains unchanged. Market opening/combat/counter keep their original render paths; walking uses drawDistrict and only current-area cached props. Market walking retains customer/cat familiar positions and rain shelter; Canal uses brick ramen facades, street ribbons, buried-canal blue paving and a Kelley Square direction marker. No environmental sound engine, reflections/terrain streaming/TPU added. FrameTiming callback/submission observations are not GPU/display completion or sustained FPS. Phase13 has no device installation or game performance measurements.

## Geography / attribution
All coordinates, geometry, street ribbons, fictional storefront names and interpretive markers are hand-authored original schematic game content. No OpenStreetMap/MassGIS data, map tiles, imagery, logos, business menus/hours/prices or building footprints were imported; no ODbL/MassGIS dataset attribution obligation was introduced. Do not treat this scene as a navigation or accessibility map.
Fact-check references consulted2026-11-07: https://www.worcesterpublicmarket.org/place (Market on Green Street at Kelley Square; Blackstone Canal buried beneath Harding Street), https://thecanaldistrict.com/the-history/ (district street/canal history, via search excerpt; direct fetch returned500). Only geographic facts informed the original layout; no page prose or maps copied. The blue line is interpretive paving for the BURIED historical canal, not a claim of an existing open canal. Every commercial storefront is a fictional ramen shop, with no real-world business claims.

## NPC memory

Selective persistent NPC memory lives in `gameplay/npc_memory.h` and is
documented in `docs/narrative/npc_memory.md`. RTNPCMEM 1 is a versioned
bounded record (18 subjects x 7 numbers, under 2 KiB, cap 4096, hash
header, transactional load); an absent record migrates to an empty store.
Authoritative story state is never duplicated: WinterRomance, Narrative,
HospitalVisitor, NpcRoster, Technocopia, and BossProgress stay the owners
of their facts, and memory reads them through a snapshot at talk time.

## Upscaler

Milestone 1 (engine plumbing, no ML; 2026-11-14) renders the scene to an offscreen target at an internal resolution and presents a GPU base upscale to the default framebuffer. The frame flow: `GameActivity_frame` calls `GlUpscaler::beginScene()` before clearing (binding the scene target, or the default framebuffer when bypassed) and `GlUpscaler::present()` after all scene drawing, inside the measured `CpuRendering` scope; when the upscaler is active it replaces the D10 render-scaling path for that frame, and when bypassed the D10 path behaves exactly as before. Three debug modes, Off (native resolution, the default for this milestone), GPU-only (half-resolution scene plus base upscale), and GPU-plus-model (native resolution with the null backend); the mode is a debug button in `GameActivity`, never saved. The `Backend` seam (`app/src/main/cpp/upscale/backend.h`) is the interface a TPU backend will implement; only `NullBackend` exists. Pure logic (model manifest parser, frame bundle and resolution selection, base-filter reference, miss policy, thermal policy) lives header-only under `gameplay/upscale/` with no GL, JNI, Android, or ML dependency, and is host-tested. A model manifest is a small text file (`RTUPSCALE 1` header, `key=value` lines: name, build, input/output sizes, output kind, per-slot tensor specs); the parser and its rejection rules are `gameplay/upscale/manifest.h`. The design and milestone plan live in the Ramen-TPU repository. The 60 FPS figure is the confirmed project target, not a measured result.
