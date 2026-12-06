// Forge boss asset TU: lattice_bantam. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/lattice_bantam_model.h"
#include "gameplay/forge_bosses/lattice_bantam_anim.h"
namespace ramen::forge_bosses {
bool pose_lattice_bantam(int clip,float seconds,Model& out) { out=forge::poseLatticeBantam(clip,seconds); return !out.parts.empty(); }
int clipCount_lattice_bantam() { return forge::kLatticeBantamClipCount; }
int findClip_lattice_bantam(const char* id) { return forge::findLatticeBantamClip(id); }
} // namespace ramen::forge_bosses
