// Forge boss asset TU: chimney_rooster. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/chimney_rooster_model.h"
#include "gameplay/forge_bosses/chimney_rooster_anim.h"
namespace ramen::forge_bosses {
bool pose_chimney_rooster(int clip,float seconds,Model& out) { out=forge::poseChimneyRooster(clip,seconds); return !out.parts.empty(); }
int clipCount_chimney_rooster() { return forge::kChimneyRoosterClipCount; }
int findClip_chimney_rooster(const char* id) { return forge::findChimneyRoosterClip(id); }
} // namespace ramen::forge_bosses
