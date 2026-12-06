// Forge boss asset TU: archivist_chick. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/archivist_chick_model.h"
#include "gameplay/forge_bosses/archivist_chick_anim.h"
namespace ramen::forge_bosses {
bool pose_archivist_chick(int clip,float seconds,Model& out) { out=forge::poseArchivistChick(clip,seconds); return !out.parts.empty(); }
int clipCount_archivist_chick() { return forge::kArchivistChickClipCount; }
int findClip_archivist_chick(const char* id) { return forge::findArchivistChickClip(id); }
} // namespace ramen::forge_bosses
