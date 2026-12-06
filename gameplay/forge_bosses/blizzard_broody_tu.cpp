// Forge boss asset TU: blizzard_broody. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/blizzard_broody_model.h"
#include "gameplay/forge_bosses/blizzard_broody_anim.h"
namespace ramen::forge_bosses {
bool pose_blizzard_broody(int clip,float seconds,Model& out) { out=forge::poseBlizzardBroody(clip,seconds); return !out.parts.empty(); }
int clipCount_blizzard_broody() { return forge::kBlizzardBroodyClipCount; }
int findClip_blizzard_broody(const char* id) { return forge::findBlizzardBroodyClip(id); }
} // namespace ramen::forge_bosses
