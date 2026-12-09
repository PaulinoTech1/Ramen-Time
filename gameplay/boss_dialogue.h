#pragma once
#include "boss_registry.h"
#include "party_address.h"
#include <string>
namespace ramen {
// Bespoke Worcester-flavored boss intro and outro lines for all 19 bosses.
// Every line starts with "<DisplayName>: " so VoiceSpeaker automatically
// assigns each boss their own consistent character voice.
struct BossDialoguePair {
 BossId id;
 const char* intro;
 const char* outro;
};
inline constexpr std::array<BossDialoguePair,kBossCount> kBossDialogues{{
 {BossId::KettleWarden,
  "The Kettle Warden: Step off the pressure line, cook! Three ajitama is Canal District law — let's see if your broth holds!",
  "The Kettle Warden: Hiss... pressure's dropping. Fine — four ajitama it is. The Canal kitchen is yours!"},
 {BossId::CensusHen,
  "The Census Hen: Pencils up on Portland Street! Every noodle, every egg, every bowl gets audited right now!",
  "The Census Hen: My ledger... balanced to the last scallion! Stamp it approved — Portland Street is open!"},
 {BossId::Glassbeak,
  "Glassbeak: Welcome to the Common's glass garden! Watch the glare — one wrong step and your bowl shatters!",
  "Glassbeak: Clear as morning light over the Common... You saw right through my reflections. Well played, cook!"},
 {BossId::RailConductor,
  "The Rail Conductor: All aboard Union Station! Your ramen is seven minutes behind schedule — tickets or eggs!",
  "The Rail Conductor: Punching your ticket... right on time after all. Clear track ahead across Worcester!"},
 {BossId::BrineMatriarch,
  "The Brine Matriarch: Quinsigamond Lake runs deep and salty! Step onto the shallows and prove your seasoning!",
  "The Brine Matriarch: Balanced to the drop... The lake approves your broth. Take the Brine Seal with pride!"},
 {BossId::ChalkComb,
  "The Chalk Comb: Class is in session near Clark! Show your work — dividing by zero in a ramen bowl is forbidden!",
  "The Chalk Comb: Q.E.D. ... Your proof holds up. The lecture hall — and Main Street — are yours!"},
 {BossId::LatticeBantam,
  "The Lattice Bantam: Load-bearing check on Norwich Street! Let's stress-test that bowl at full RPM!",
  "The Lattice Bantam: Zero structural failure! Solid engineering, cook — the machine shop tips its cap!"},
 {BossId::BlizzardBroody,
  "The Blizzard Broody: A Worcester winter whiteout rolls in! Keep your broth steaming if you can stand the chill!",
  "The Blizzard Broody: Still warm... even through the snow. For once, a chicken respects your kitchen!"},
 {BossId::OrchardHen,
  "The Orchard Hen: Fresh scallions and crisp harvest from Green Hill! Nobody leaves this orchard without earning their bowl!",
  "The Orchard Hen: Bumper crop this season... Take the finest scallions and the Harvest Seal!"},
 {BossId::ChimneyRooster,
  "The Chimney Rooster: Vernon Hill's flues are roaring! Can you handle the smoke and wok-hei heat?",
  "The Chimney Rooster: The smoke clears and the aroma stays! Fine fire control, cook — the flue is clear!"},
 {BossId::Bellringer,
  "The Bellringer: Hear the bells across the hill! Every strike echoes back twice — keep the rhythm!",
  "The Bellringer: A clean final chime... The echo settles in peace. Well fought on the Common!"},
 {BossId::ArchivistChick,
  "The Archivist Chick: Quiet in the stacks! Let's see if your recipe belongs in Worcester's permanent record!",
  "The Archivist Chick: Filed under Worcester Classics! Your bowl earns a gilded bookmark and the Archive Seal!"},
 {BossId::BrothBroker,
  "The Broth Broker: Opening bell on Shrewsbury Street! Broth futures are spiking — put your eggs where your mouth is!",
  "The Broth Broker: Closing bell! You cornered the market fair and square — the trading floor is yours!"},
 {BossId::LanternFowl,
  "The Lantern Fowl: Lincoln Square's lantern opens its eye! Step into the light and show your true technique!",
  "The Lantern Fowl: The flame settles warm and steady... You've earned the Lantern Seal and clear roads ahead!"},
 {BossId::GoldenChicken,
  "The Golden Chicken: Back in the Worcester Public Market! Four ajitama, fourteen seals — show me everything you've learned!",
  "The Golden Chicken: Magnificent! Every broth, every dodge, every egg — Worcester's finest cook stands before me!"},
 {BossId::ChashuEmperor,
  "The Chashu Emperor: Slow-braised perfection rules Kelley Square! Step up and taste the weight of the pork house!",
  "The Chashu Emperor: Tender to the bone... Take my finest chashu recipe — you earned every slice!"},
 {BossId::TonkotsuTitan,
  "The Tonkotsu Titan: Beneath the buried canal, the broth boils for forty-eight hours! Brace for full collagen pressure!",
  "The Tonkotsu Titan: Silky emulsion... Not a single split drop. The underground broth lab salutes you!"},
 {BossId::TruffleTyrant,
  "The Truffle Tyrant: Only the most refined aroma survives my court! Let's judge whether your bowl is worthy!",
  "The Truffle Tyrant: Exquisite balance... I concede the table. The tasting room is yours; order the Truffle Mayu whenever you return."},
 {BossId::SusanoChicken,
  "The Susano Chicken: Beyond the hidden gate, every district of Worcester converges. Draw your ladle — face the Fifth Bowl!",
  "The Susano Chicken: The crownless bowl is yours. Fourteen seals, every street open — Worcester remembers this meal forever!"},
}};
inline const char* bossIntroLine(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return kBossDialogues[static_cast<std::size_t>(idx)].intro;
}
inline const char* bossOutroLine(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return kBossDialogues[static_cast<std::size_t>(idx)].outro;
}
inline std::string bossIntroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossIntroLine(id);
 if(id==BossId::KettleWarden) return renderPartyTemplate("The Kettle Warden: Step off the pressure line, {COOK}! Three ajitama is Canal District law — let's see if {YOUR} broth holds!",view);
 if(id==BossId::LatticeBantam) return "The Lattice Bantam: Load-bearing check on Norwich Street! Let's stress-test those bowls at full RPM!";
 return bossIntroLine(id);
}
inline std::string bossOutroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossOutroLine(id);
 if(id==BossId::Glassbeak) return renderPartyTemplate("Glassbeak: Clear as morning light over the Common... {YOU_CAP} saw right through my reflections. Well played, {COOK}!",view);
 if(id==BossId::LatticeBantam) return renderPartyTemplate("The Lattice Bantam: Zero structural failure! Solid engineering, {COOK} — the machine shop tips its cap!",view);
 if(id==BossId::ChimneyRooster) return renderPartyTemplate("The Chimney Rooster: The smoke clears and the aroma stays! Fine fire control, {COOK} — the flue is clear!",view);
 if(id==BossId::GoldenChicken) return renderPartyTemplate("The Golden Chicken: Magnificent! Every broth, every dodge, every egg — Worcester's finest {COOK} stand before me!",view);
 return bossOutroLine(id);
}
} // namespace ramen
