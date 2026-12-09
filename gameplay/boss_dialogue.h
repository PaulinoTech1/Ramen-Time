#pragma once
#include "boss_registry.h"
#include "boss_shops.h"
#include "party_address.h"
#include <string>
namespace ramen {
// Bespoke Worcester-flavored boss lines for all 19 bosses: intro,
// outro, wipe (the boss's voice on the retry offer after a party
// wipe), rematch (sparring, distinct from the first-fight intro),
// and the chef reaction that closes the victory banner. Every
// boss line starts with "<DisplayName>: " so VoiceSpeaker
// automatically assigns each boss their own consistent character
// voice. The chef reaction body is authored here; its speaker
// prefix is composed from the shop spec so the chef name has one
// home (gameplay/boss_shops.h) and can never drift from the shop.
struct BossDialogueSet {
 BossId id;
 const char* intro;
 const char* outro;
 const char* wipe;
 const char* rematch;
 const char* chefReaction; // body only; prefix composed from the shop spec
};
inline constexpr std::array<BossDialogueSet,kBossCount> kBossDialogues{{
 {BossId::KettleWarden,
  "The Kettle Warden: Step off the pressure line, cook! Three ajitama is Canal District law, and let's see if your broth holds!",
  "The Kettle Warden: Hiss... pressure's dropping. Fine, four ajitama it is. The Canal kitchen is yours!",
  "The Kettle Warden: Pressure holds, cook. The Canal Miso-Tonkotsu stays on my side of the line until you vent smarter.",
  "The Kettle Warden: Back for another pressure check? The kettle remembers you. Mind the valves this time.",
  "Steam off, stools out. The Pressure Kettle serves the whole Canal now, four ajitama and no fines."},
 {BossId::CensusHen,
  "The Census Hen: Pencils up on Portland Street! Every noodle, every egg, every bowl gets audited right now!",
  "The Census Hen: My ledger... balanced to the last scallion! Stamp it approved, Portland Street is open!",
  "The Census Hen: Audit failed, cook. Every egg accounted for, including the ones you dropped. File again when ready.",
  "The Census Hen: A voluntary re-audit? How civic. Pencils up, the Commuter Shoyu Express leaves when I say so.",
  "The counter is open and the ledger is public. First bowl for the neighborhood, counted twice, charged once."},
 {BossId::Glassbeak,
  "Glassbeak: Welcome to the Common's glass garden! Watch the glare, one wrong step and your bowl shatters!",
  "Glassbeak: Clear as morning light over the Common... You saw right through my reflections. Well played, cook!",
  "Glassbeak: The garden keeps its glare today. Come back when your angles are honest, cook.",
  "Glassbeak: You return to the glass. Good. Reflections are only boring the first time.",
  "Sun through the conservatory, broth clear as glass. The Common eats in the light again."},
 {BossId::RailConductor,
  "The Rail Conductor: All aboard Union Station! Your ramen is seven minutes behind schedule, tickets or eggs!",
  "The Rail Conductor: Punching your ticket... right on time after all. Clear track ahead across Worcester!",
  "The Rail Conductor: Missed connection, cook. The Departure Shoyu leaves without you. Next train, sharper timing.",
  "The Rail Conductor: Returning passenger! Track Two, same schedule. Let us see if you learned the timetable.",
  "Counter open, trains on time. Union Station eats between departures again."},
 {BossId::BrineMatriarch,
  "The Brine Matriarch: Quinsigamond Lake runs deep and salty! Step onto the shallows and prove your seasoning!",
  "The Brine Matriarch: Balanced to the drop... The lake approves your broth. Take the Brine Seal with pride!",
  "The Brine Matriarch: The shallows send you back seasoned but beaten. The lake is patient, cook. Return balanced.",
  "The Brine Matriarch: The lake remembers your salt. Step out again, and mind the undertow this time.",
  "Shack open, lake calm. Rowers eat first, arguments about salt after."},
 {BossId::ChalkComb,
  "The Chalk Comb: Class is in session near Clark! Show your work, dividing by zero in a ramen bowl is forbidden!",
  "The Chalk Comb: Q.E.D. ... Your proof holds up. The lecture hall, and Main Street, are yours!",
  "The Chalk Comb: Proof incomplete. Your triangles betrayed you, cook. Office hours are whenever you dare return.",
  "The Chalk Comb: A retake, freely chosen? Admirable. The Axiom Shoyu is on the board. Show your work.",
  "Lecture over, counter open. Students eat free on proof of appetite."},
 {BossId::LatticeBantam,
  "The Lattice Bantam: Load-bearing check on Norwich Street! Let's stress-test that bowl at full RPM!",
  "The Lattice Bantam: Zero structural failure! Solid engineering, cook, the machine shop tips its cap!",
  "The Lattice Bantam: Structural failure at the bowl joint, cook. Tolerance exceeded. Rebuild and retest.",
  "The Lattice Bantam: Back for a second load test? The gantry is calibrated. Bring the same bowl, stronger.",
  "Machine shop counter open past midnight again. Tolerance checked twice, served to everyone."},
 {BossId::BlizzardBroody,
  "The Blizzard Broody: A Worcester winter whiteout rolls in! Keep your broth steaming if you can stand the chill!",
  "The Blizzard Broody: Still warm... even through the snow. For once, a chicken respects your kitchen!",
  "The Blizzard Broody: The whiteout wins today, cook. Warm your hands and come back through the snow.",
  "The Blizzard Broody: You crossed the snowfield again by choice. The kiosk respects stubbornness. So do I.",
  "Kiosk open, broth hot enough for the whole footbridge. Snow outside, steam inside."},
 {BossId::OrchardHen,
  "The Orchard Hen: Fresh scallions and crisp harvest from Green Hill! Nobody leaves this orchard without earning their bowl!",
  "The Orchard Hen: Bumper crop this season... Take the finest scallions and the Harvest Seal!",
  "The Orchard Hen: The orchard keeps its harvest today. Scallions are asked for, cook, and earned. Try again.",
  "The Orchard Hen: Back among the crates? The rows remember your footwork. Harvest rules still apply.",
  "Shed open, crates full. Green Hill eats what it grows, and now it shares."},
 {BossId::ChimneyRooster,
  "The Chimney Rooster: Vernon Hill's flues are roaring! Can you handle the smoke and wok-hei heat?",
  "The Chimney Rooster: The smoke clears and the aroma stays! Fine fire control, cook, the flue is clear!",
  "The Chimney Rooster: Smoke got in your eyes, cook. The flue keeps its draft. Come back breathing easier.",
  "The Chimney Rooster: Another round in the smoke? The wok is already hot. Mind the draft lanes.",
  "Flues clear, wok roaring for the neighborhood. Vernon Hill smells like dinner again."},
 {BossId::Bellringer,
  "The Bellringer: Hear the bells across the hill! Every strike echoes back twice, keep the rhythm!",
  "The Bellringer: A clean final chime... The echo settles in peace. Well fought on the Common!",
  "The Bellringer: The echo outlasted you, cook. Rest between tolls, then climb and ring again.",
  "The Bellringer: You return to the chamber by choice. Softly, then. The room remembers your rhythm.",
  "Bowls on felt, bells at rest. The counter serves in the quiet between tolls."},
 {BossId::ArchivistChick,
  "The Archivist Chick: Quiet in the stacks! Let's see if your recipe belongs in Worcester's permanent record!",
  "The Archivist Chick: Filed under Worcester Classics! Your bowl earns a gilded bookmark and the Archive Seal!",
  "The Archivist Chick: Your attempt is recorded, cook, under unfinished. The stacks keep every draft. Revise and return.",
  "The Archivist Chick: A second reading? The Margin-Note Miso is catalogued and waiting. Quietly, now.",
  "Reading room open, margin notes welcome. The stacks serve anyone who whispers."},
 {BossId::BrothBroker,
  "The Broth Broker: Opening bell on Shrewsbury Street! Broth futures are spiking, put your eggs where your mouth is!",
  "The Broth Broker: Closing bell! You cornered the market fair and square, the trading floor is yours!",
  "The Broth Broker: Margin called, cook. The Ramenomy does not forgive overextension. Rebuild your position.",
  "The Broth Broker: Back to the pit voluntarily? Volatility suits you. The Exchange Bowl is priced and ready.",
  "Exchange counter open, prices honest. Shrewsbury Street trades in bowls again."},
 {BossId::LanternFowl,
  "The Lantern Fowl: Lincoln Square's lantern opens its eye! Step into the light and show your true technique!",
  "The Lantern Fowl: The flame settles warm and steady... You've earned the Lantern Seal and clear roads ahead!",
  "The Lantern Fowl: The light dims on you today, cook. It does not go out. Follow it back when ready.",
  "The Lantern Fowl: You found the lit path again. One lantern per bowl, same as before. Show me more.",
  "Every lantern lit, every stool taken. Lincoln Square glows past closing."},
 {BossId::GoldenChicken,
  "The Golden Chicken: Back in the Worcester Public Market! Four ajitama, fourteen seals, show me everything you've learned!",
  "The Golden Chicken: Magnificent! Every broth, every dodge, every egg, Worcester's finest cook stands before me!",
  "The Golden Chicken: Not yet, cook. Four ajitama broke the rule; beating me takes everything the city taught you. Return.",
  "The Golden Chicken: Again, at the counter where it started. Order boldly, cook. I hold nothing back for friends.",
  "Sit. The counter is yours as much as mine. Four ajitama, served without fear, at the number one shop in the city."},
 {BossId::ChashuEmperor,
  "The Chashu Emperor: Slow-braised perfection rules Kelley Square! Step up and taste the weight of the pork house!",
  "The Chashu Emperor: Tender to the bone... Take my finest chashu recipe, you earned every slice!",
  "The Chashu Emperor: The roast rolls on without you, cook. Kelley Square keeps its emperor today. Return hungrier.",
  "The Chashu Emperor: A second audience? The braise is deep and the seal is warm. Seven ways, same as before.",
  "Kitchen open, chashu sliced thick for the whole roundabout. Imperial portions, neighborhood prices."},
 {BossId::TonkotsuTitan,
  "The Tonkotsu Titan: Beneath the buried canal, the broth boils for forty-eight hours! Brace for full collagen pressure!",
  "The Tonkotsu Titan: Silky emulsion... Not a single split drop. The underground broth lab salutes you!",
  "The Tonkotsu Titan: The emulsion holds and you do not, cook. Vessel Nine keeps boiling. Return when you can stand the pressure.",
  "The Tonkotsu Titan: Back below the canal by choice. The vessels remember your spoon work. Forty-eight hours, same as always.",
  "Lab counter open, broth silky. Science you can eat, served to anyone who finds the stairs."},
 {BossId::TruffleTyrant,
  "The Truffle Tyrant: Only the most refined aroma survives my court! Let's judge whether your bowl is worthy!",
  "The Truffle Tyrant: Exquisite balance... I concede the table. Take the Truffle Mayu with my compliments!",
  "The Truffle Tyrant: Judged, cook, and found wanting. The cloche stays closed. Refine, then petition again.",
  "The Truffle Tyrant: A repeat tasting? Bold. The Critic's Portion is plated. My palate has not softened.",
  "Tasting room open to the street. One bowl each, judged kindly, priced fairly."},
 {BossId::SusanoChicken,
  "The Susano Chicken: Beyond the hidden gate, every district of Worcester converges. Draw your ladle, face the Fifth Bowl!",
  "The Susano Chicken: The crownless bowl is yours. Fourteen seals, every street open, Worcester remembers this meal forever!",
  "The Susano Chicken: The Fifth Bowl waits, cook. Every district sent you; return when every district believes in you again.",
  "The Susano Chicken: You came back beyond the gate by choice. Five rings, same count. Draw your ladle.",
  "The Fifth Bowl Counter is quiet now. Sit, cook. You ordered once and answered in person."},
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
inline const char* bossWipeLine(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return kBossDialogues[static_cast<std::size_t>(idx)].wipe;
}
inline const char* bossRematchLine(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return kBossDialogues[static_cast<std::size_t>(idx)].rematch;
}
// The chef's reaction after the boss falls, closing the victory
// banner: the shop is liberated and serving again. Speaker prefix
// comes from the shop spec (one home for chef names); for the two
// Geno counters that prefix carries his full title, per canon.
inline std::string bossChefReactionLine(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return std::string(bossShopSpec(id).chefName)+": "+
        kBossDialogues[static_cast<std::size_t>(idx)].chefReaction;
}
inline std::string bossIntroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossIntroLine(id);
 if(id==BossId::KettleWarden) return renderPartyTemplate("The Kettle Warden: Step off the pressure line, {COOK}! Three ajitama is Canal District law, and let's see if {YOUR} broth holds!",view);
 if(id==BossId::LatticeBantam) return "The Lattice Bantam: Load-bearing check on Norwich Street! Let's stress-test those bowls at full RPM!";
 return bossIntroLine(id);
}
inline std::string bossOutroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossOutroLine(id);
 if(id==BossId::Glassbeak) return renderPartyTemplate("Glassbeak: Clear as morning light over the Common... {YOU_CAP} saw right through my reflections. Well played, {COOK}!",view);
 if(id==BossId::LatticeBantam) return renderPartyTemplate("The Lattice Bantam: Zero structural failure! Solid engineering, {COOK}, the machine shop tips its cap!",view);
 if(id==BossId::ChimneyRooster) return renderPartyTemplate("The Chimney Rooster: The smoke clears and the aroma stays! Fine fire control, {COOK}, the flue is clear!",view);
 if(id==BossId::GoldenChicken) return renderPartyTemplate("The Golden Chicken: Magnificent! Every broth, every dodge, every egg, Worcester's finest {COOK} stand before me!",view);
 return bossOutroLine(id);
}
} // namespace ramen
