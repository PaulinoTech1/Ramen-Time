// Forge boss asset TU: broth_broker. Generated headers are copied verbatim from the
// Ramen Forge Mode A export; this wrapper is the only hand-written glue.
#include "gameplay/forge_bosses/broth_broker_model.h"
#include "gameplay/forge_bosses/broth_broker_anim.h"
namespace ramen::forge_bosses {
bool pose_broth_broker(int clip,float seconds,Model& out) { out=forge::poseBrothBroker(clip,seconds); return !out.parts.empty(); }
int clipCount_broth_broker() { return forge::kBrothBrokerClipCount; }
int findClip_broth_broker(const char* id) { return forge::findBrothBrokerClip(id); }
} // namespace ramen::forge_bosses
