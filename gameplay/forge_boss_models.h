#pragma once
// Forge boss visuals: the single integration surface for the Ramen Forge
// boss assets (25 assets: 14 regionals, 3 Golden phases, 3 pigs, 5 Susano
// stages). Selection is keyed off the registry BossId plus a variant
// (Golden phase 1-3, Susano stage 1-5, 0 otherwise). The returned model
// is placed at (x,y,z) facing +Z, matching the procedural boss builders,
// and is drawn through the dynamic GpuScene::model() path by the caller.
// Visual only: no sim, encounter, hit-timing, save, or input state is
// read or written here. On any failure (unknown id, invalid mesh) the
// function returns false with `out` untouched, and the caller falls back
// to the existing procedural boss model, so a boss is never invisible.
//
// Known limits (named, not worked around): Glassbeak and Blizzard Broody
// orbiting shards are static geometry (Forge clips have no per-part
// orbit channel); Lantern Fowl glow reads as lit colour only (the engine
// shader has no emissive channel); there is no hurt or defeat clip, so
// hurt uses the idle clip plus the existing hit-flash channel and the
// defeat state is not drawn by the fight path.
#include "boss_registry.h"
#include "bosses/golden_chicken.h"
#include "mesh.h"
#include "forge_morph.h"
namespace ramen {
// Builds the Forge boss model for one frame. `attackOrdinal` is the
// boss's current signature-attack index in registry order (Golden:
// global 0-9 across phases; Susano: 0-3 within the stage; others 0-2).
// Clips map to visual states only: Approach/Flight/Recovery/Transition
// use the idle clip, Telegraph/Execute use the current attack's clip,
// hurt (hitFlash > 0) keeps the state clip and applies the flash.
bool forgeBossModel(BossId id,int variant,int attackOrdinal,BossState state,int ticks,float hitFlash,float x,float y,float z,Model& out);
// Clip count for the asset behind (id,variant), or 0 when there is none.
int forgeBossClipCount(BossId id,int variant);
// Asset index 0-24 behind (id,variant), or -1 when there is none.
int forgeBossAssetIndex(BossId id,int variant);
// Renderer R5 (forgemorph): the same boss frame as forgeBossModel, as the
// GPU keyframe playback needs it (gameplay/forge_morph.h): the asset, the
// two keyframes and weight the pose blends, the placement, and the
// sanitized hit flash. No vertices are decoded. Same selection (clip from
// state/attack, time from ticks) and the same fail-closed rules as
// forgeBossModel; false leaves `out` untouched.
struct ForgeBossFrame { int asset{-1}; const ForgeMorphAsset* data{}; int fa{},fb{}; float w{}; float x{},y{},z{}; float flash{}; };
bool forgeBossFrame(BossId id,int variant,int attackOrdinal,BossState state,int ticks,float hitFlash,float x,float y,float z,ForgeBossFrame& out);
// Morph data for asset 0-24 (nullptr otherwise).
const ForgeMorphAsset* forgeMorphAsset(int assetIndex);
// The generated pose of asset 0-24 (tests compare the GPU decomposition with it).
bool forgeAssetPose(int assetIndex,int clip,float seconds,Model& out);
} // namespace ramen
