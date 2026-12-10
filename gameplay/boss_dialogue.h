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

// Phase/stage transition announcements (boss roster depth 2). Only the
// Golden Chicken (phases 2-3) and the Susano Chicken (stages 2-5) change
// phase mid-fight; every other boss is single-phase and returns empty,
// so no boss ever claims a phase it does not have. Phase/stage 1 is the
// intro, not a transition. Each line names what actually changes, in
// the counterplay card's own terms, so the announcement teaches.
inline std::string bossPhaseLine(BossId id,int phase) {
 if(id==BossId::GoldenChicken) {
  if(phase==2) return "The Golden Chicken: Phase 2, Phoenix Flower! Scream rings and burnt eggs now. Stay clear of the rings!";
  if(phase==3) return "The Golden Chicken: Phase 3, Poltriumph! Grabs, ricochets, and poison. Dodge the pull!";
  return "";
 }
 if(id==BossId::SusanoChicken) {
  if(phase==2) return "The Susano Chicken: Stage 2. Falling Armory now. Weave through the blades!";
  if(phase==3) return "The Susano Chicken: Stage 3. My repeats turn predictable. Punish the pattern!";
  if(phase==4) return "The Susano Chicken: Stage 4. District Fold walls rise. Clear them before they close!";
  if(phase==5) return "The Susano Chicken: Stage 5, ENRAGED. Feather Verdict ends this. Save your dodges!";
  return "";
 }
 return "";
}
// Enrage onset (boss roster depth 2). Only the Golden Chicken enrages
// mid-fight (at or below a quarter of the pool: the scream gains a
// second pulse and recoveries shorten). Susano stage 5 fights enraged
// from the stage change, which bossPhaseLine already names.
inline std::string bossEnrageLine(BossId id) {
 if(id==BossId::GoldenChicken) return "The Golden Chicken: ENRAGED! The scream now pulses twice. Keep moving!";
 return "";
}
// Attempt memory (boss roster depth 2): a boss the party has wiped on
// remembers it at the next intro. Empty before any defeat. The attempt
// number is defeats+1, derived from the durable defeatCount the wipe
// tail now records.
inline std::string bossMemoryLine(BossId id,int defeatCount) {
 if(defeatCount<=0) return "";
 const std::string attempt=" Attempt "+std::to_string(defeatCount+1)+".";
 switch(id) {
  case BossId::KettleWarden: return "The Kettle Warden: Back on the pressure line, cook? The kettle remembers the last boil."+attempt;
  case BossId::CensusHen: return "The Census Hen: Your file is still open, cook. The audit resumes where it stopped."+attempt;
  case BossId::Glassbeak: return "Glassbeak: The glass kept your reflection, cook. Shatter it this time."+attempt;
  case BossId::RailConductor: return "The Rail Conductor: Same platform, cook. This train remembers who missed it."+attempt;
  case BossId::BrineMatriarch: return "The Brine Matriarch: The lake kept your seasoning, cook. Prove it deeper this time."+attempt;
  case BossId::ChalkComb: return "The Chalk Comb: Your last proof is still on the board, cook. Show your work again."+attempt;
  case BossId::LatticeBantam: return "The Lattice Bantam: The last stress test is on file, cook. Load it again."+attempt;
  case BossId::BlizzardBroody: return "The Blizzard Broody: The snow kept your tracks, cook. Walk them warmer this time."+attempt;
  case BossId::OrchardHen: return "The Orchard Hen: The orchard remembers the last harvest, cook. Earn the bowl again."+attempt;
  case BossId::ChimneyRooster: return "The Chimney Rooster: The flue still smells of your last fire, cook. Control it this time."+attempt;
  case BossId::Bellringer: return "The Bellringer: The bells remember your last rhythm, cook. Keep time this time."+attempt;
  case BossId::ArchivistChick: return "The Archivist Chick: Your last recipe is filed under unfinished, cook. Revise it."+attempt;
  case BossId::BrothBroker: return "The Broth Broker: The market remembers your last position, cook. Trade smarter this time."+attempt;
  case BossId::LanternFowl: return "The Lantern Fowl: The lantern kept your shadow, cook. Step into the light again."+attempt;
  case BossId::GoldenChicken: return "The Golden Chicken: Four ajitama again, cook? I remember every attempt."+attempt;
  case BossId::ChashuEmperor: return "The Chashu Emperor: The pork house remembers your last serving, cook. Carve deeper this time."+attempt;
  case BossId::TonkotsuTitan: return "The Tonkotsu Titan: The broth remembers your last pressure, cook. Brace again."+attempt;
  case BossId::TruffleTyrant: return "The Truffle Tyrant: The court remembers your last aroma, cook. Present a worthier bowl."+attempt;
  case BossId::SusanoChicken: return "The Susano Chicken: The Fifth Bowl remembers you, cook. Every district watches again."+attempt;
  default: return "";
 }
}
} // namespace ramen
