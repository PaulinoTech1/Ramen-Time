// Forge boss asset TU: truffle_tyrant. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/truffle_tyrant_model.h"
#include "gameplay/forge_bosses/truffle_tyrant_anim.h"
namespace ramen::forge_bosses {
bool pose_truffle_tyrant(int clip,float seconds,Model& out) { out=forge::poseTruffleTyrant(clip,seconds); return !out.parts.empty(); }
int clipCount_truffle_tyrant() { return forge::kTruffleTyrantClipCount; }
int findClip_truffle_tyrant(const char* id) { return forge::findTruffleTyrantClip(id); }
} // namespace ramen::forge_bosses
