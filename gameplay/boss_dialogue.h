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
  "The Chashu Emperor: A second audience? The braise is deep and the imperial stamp is warm. Seven ways, same as before.",
  "Kitchen open, chashu sliced thick for the whole roundabout. Imperial portions, neighborhood prices."},
 {BossId::TonkotsuTitan,
  "The Tonkotsu Titan: Beneath the buried canal, the broth boils for forty-eight hours! Brace for full collagen pressure!",
  "The Tonkotsu Titan: Silky emulsion... Not a single split drop. The underground broth lab salutes you!",
  "The Tonkotsu Titan: The emulsion holds and you do not, cook. Vessel Nine keeps boiling. Return when you can stand the pressure.",
  "The Tonkotsu Titan: Back below the canal by choice. The vessels remember your spoon work. Forty-eight hours, same as always.",
  "Lab counter open, broth silky. Science you can eat, served to anyone who finds the stairs."},
 {BossId::TruffleTyrant,
  "The Truffle Tyrant: Only the most refined aroma survives my court! Let's judge whether your bowl is worthy!",
  "The Truffle Tyrant: Exquisite balance... I concede the table. The tasting room is yours; order the Truffle Mayu whenever you return.",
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
// Party-true voice (boss depth pass 3): a boss facing a party speaks to
// the party, in character, instead of addressing one cook. Solo lines
// above stay byte-identical. Templates render through party_address, so
// counts and cook/cooks agree at every party size up to twelve.
inline constexpr std::array<const char*,kBossCount> kBossPartyIntros{{
 "The Kettle Warden: Step off the pressure line, {COOK}! {COUNT} bowls on my line and Canal District law still says three ajitama. Show me broth that holds!",
 "The Census Hen: Pencils up, {PARTY}! Portland Street audits every noodle, every egg, and every one of you right now!",
 "Glassbeak: Welcome to the Common's glass garden, {COOK}! {COUNT} reflections in my glass. Mind the glare, or every bowl shatters!",
 "The Rail Conductor: All aboard Union Station, {PARTY}! One group ticket, seven minutes behind schedule. Tickets or eggs, all of you!",
 "The Brine Matriarch: Quinsigamond Lake runs deep and salty, {COOK}! Step onto the shallows together and prove your seasoning!",
 "The Chalk Comb: Class is in session near Clark, {PARTY}! Show your work. Dividing by zero is forbidden, even as a group project!",
 "The Lattice Bantam: Load-bearing check on Norwich Street! Let's stress-test those bowls at full RPM, {COOK}!",
 "The Blizzard Broody: A Worcester whiteout rolls in on {PARTY}! Keep every broth steaming if you can stand the chill together!",
 "The Orchard Hen: Fresh scallions and crisp harvest from Green Hill, {COOK}! Nobody in this party leaves the orchard without earning their bowl!",
 "The Chimney Rooster: Vernon Hill's flues are roaring, {PARTY}! Can the {COUNT} of you handle the smoke and wok-hei heat?",
 "The Bellringer: Hear the bells across the hill, {COOK}! Every strike echoes back for each of you. Keep the rhythm together!",
 "The Archivist Chick: Quiet in the stacks, {PARTY}! Let us see if your recipes belong in Worcester's permanent record!",
 "The Broth Broker: Opening bell on Shrewsbury Street, {COOK}! Broth futures spike when {COUNT} buyers walk in. Put your eggs where your mouths are!",
 "The Lantern Fowl: Lincoln Square's lantern opens its eye on {PARTY}! Step into the light and show your true technique, all of you!",
 "The Golden Chicken: Back in the Worcester Public Market, {COOK}! Four ajitama, fourteen seals. Show me everything the {COUNT} of you have learned!",
 "The Chashu Emperor: Slow-braised perfection rules Kelley Square, {PARTY}! Step up together and taste the weight of the pork house!",
 "The Tonkotsu Titan: Beneath the buried canal, the broth boils for forty-eight hours, {COOK}! Brace together for full collagen pressure!",
 "The Truffle Tyrant: Only the most refined aroma survives my court, {PARTY}! Let us judge whether your bowls are worthy!",
 "The Susano Chicken: Beyond the hidden gate, every district of Worcester converges, {COOK}! Draw your ladles. Face the Fifth Bowl together!",
}};
inline constexpr std::array<const char*,kBossCount> kBossPartyOutros{{
 "The Kettle Warden: Hiss... pressure's dropping for {PARTY}. Fine, four ajitama it is. The Canal kitchen is yours!",
 "The Census Hen: My ledger balances to the last scallion, {COOK}! Stamp it approved. Portland Street is open to all of you!",
 "Glassbeak: Clear as morning light over the Common... {YOU_CAP} saw right through my reflections. Well played, {COOK}!",
 "The Rail Conductor: Punching every ticket... right on time after all, {PARTY}. Clear track ahead across Worcester!",
 "The Brine Matriarch: Balanced to the drop, {COOK}... The lake approves your broth. Take the Brine Seal with pride, all of you!",
 "The Chalk Comb: Q.E.D. ... Your proof holds up, {PARTY}. The lecture hall and Main Street are yours!",
 "The Lattice Bantam: Zero structural failure! Solid engineering, {COOK}. The machine shop tips its cap to the {COUNT} of you!",
 "The Blizzard Broody: Still warm, every bowl, even through the snow. For once, a chicken respects your kitchen, {COOK}!",
 "The Orchard Hen: Bumper crop this season, {PARTY}... Take the finest scallions and the Harvest Seal!",
 "The Chimney Rooster: The smoke clears and the aroma stays! Fine fire control, {COOK}. The flue is clear for all of you!",
 "The Bellringer: A clean final chime for {PARTY}... The echo settles in peace. Well fought on the Common!",
 "The Archivist Chick: Filed under Worcester Classics, {COOK}! Your bowls earn a gilded bookmark and the Archive Seal!",
 "The Broth Broker: Closing bell, {PARTY}! You cornered the market fair and square. The trading floor is yours!",
 "The Lantern Fowl: The flame settles warm and steady, {COOK}... You have earned the Lantern Seal and clear roads ahead!",
 "The Golden Chicken: Magnificent, {COOK}! Every broth, every dodge, every egg. Worcester remembers this table!",
 "The Chashu Emperor: Tender to the bone, {PARTY}... Take my finest chashu recipe. You earned every slice!",
 "The Tonkotsu Titan: Silky emulsion, {COOK}... Not a single split drop. The underground broth lab salutes you!",
 "The Truffle Tyrant: Exquisite balance, {PARTY}... I concede the table. Take the Truffle Mayu with my compliments!",
 "The Susano Chicken: The crownless bowl is yours, {COOK}. Fourteen seals, every street open. Worcester remembers this meal forever!",
}};
inline std::string bossIntroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossIntroLine(id);
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return renderPartyTemplate(kBossPartyIntros[static_cast<std::size_t>(idx)],view);
}
inline std::string bossOutroFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossOutroLine(id);
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return renderPartyTemplate(kBossPartyOutros[static_cast<std::size_t>(idx)],view);
}

// Entry flavor (boss depth pass 4): the routing branches used to
// overwrite the fight-start banner with these lines, so the boss
// intro (and the attempt-memory line, and every party intro) never
// showed in a normal campaign order. The flavor now rides the
// start banner between the intro and the accepted order, one home
// here; Golden and Susano have no routing flavor and stay empty.
inline constexpr std::array<const char*,kBossCount> kBossEntryFlavor{{
 "The Kettle Warden seals the vents. The pressure house hums.",
 "The Census Hen audits the ledger office. Every bowl must be counted.",
 "Glassbeak refracts the Common. The glass garden glints.",
 "The Rail Conductor checks the timetable. You are seven minutes behind schedule.",
 "The Brine Matriarch tests the broth. Your salinity is 0.3 percent under.",
 "The Chalk Comb looks up from its proof. \"You divided by zero. THAT STEP WAS LEFT AS AN EXERCISE.\"",
 "The Lattice Bantam does not look up from its lattice. \"Your bowl has a load-bearing error. I have marked it.\"",
 "The Blizzard Broody does not turn. \"Still warm. ... You've done well. For once, a chicken does not insult the player.\"",
 "The Orchard Hen answers before you speak. \"The scallions were taken without asking. I have kept the ledger.\"",
 "The Chimney Rooster fans the soot with one wing. \"Your flue is reversed. I have marked it.\"",
 "The Bellringer shrugs. \"You rang. The echo is coming back.\"",
 "The Archivist Chick does not look up. \"I have read your last three moves. Change your pattern.\"",
 "The Broth Broker drums his belly. \"Broth futures, priced on nothing. A temporary correction, I assure you.\"",
 "The Lantern Fowl opens its great eye. \"Behold. The lighting is perfect.\"",
 "",
 "The Chashu Emperor rules the pork house. The roast is rolling.",
 "The Tonkotsu Titan stirs the underground laboratory. The broth is tense.",
 "The Truffle Tyrant holds court in the truffle house. The critics are watching.",
 "",
}};
inline const char* bossEntryFlavor(BossId id) {
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return kBossEntryFlavor[static_cast<std::size_t>(idx)];
}
// Party-true wipe, rematch, and memory voice (boss depth pass 4):
// intro/outro learned to address a party in pass 3, but the boss
// still spoke to one cook on the wipe offer, at the sparring
// counter, and on the retry intro. Solo lines stay byte-identical;
// templates render through party_address like the party intros.
inline constexpr std::array<const char*,kBossCount> kBossPartyWipes{{
 "The Kettle Warden: Pressure holds, {COOK}. The Canal Miso-Tonkotsu stays on my side of the line until the {COUNT} of you vent smarter.",
 "The Census Hen: Audit failed, {COOK}. Every egg accounted for, including the ones you dropped. File again together when ready.",
 "Glassbeak: The garden keeps its glare today, {PARTY}. Come back when your angles are honest.",
 "The Rail Conductor: Missed connection, {COOK}. The Departure Shoyu leaves without you. Next train, sharper timing from all of you.",
 "The Brine Matriarch: The shallows send you back seasoned but beaten, {PARTY}. The lake is patient. Return balanced, together.",
 "The Chalk Comb: Proof incomplete, {COOK}. Your triangles betrayed you. Office hours are whenever the {COUNT} of you dare return.",
 "The Lattice Bantam: Structural failure at the bowl joint, {COOK}. Tolerance exceeded. Rebuild together and retest.",
 "The Blizzard Broody: The whiteout wins today, {PARTY}. Warm your hands and come back through the snow.",
 "The Orchard Hen: The orchard keeps its harvest today, {COOK}. Scallions are asked for and earned. Try again, all of you.",
 "The Chimney Rooster: Smoke got in your eyes, {COOK}. The flue keeps its draft. Come back breathing easier, together.",
 "The Bellringer: The echo outlasted you, {PARTY}. Rest between tolls, then climb and ring again.",
 "The Archivist Chick: Your attempt is recorded, {COOK}, under unfinished. The stacks keep every draft. Revise together and return.",
 "The Broth Broker: Margin called, {COOK}. The Ramenomy does not forgive overextension. Rebuild your position, all of you.",
 "The Lantern Fowl: The light dims on you today, {PARTY}. It does not go out. Follow it back when ready.",
 "The Golden Chicken: Not yet, {COOK}. Four ajitama broke the rule; beating me takes everything the city taught the {COUNT} of you. Return.",
 "The Chashu Emperor: The roast rolls on without you, {COOK}. Kelley Square keeps its emperor today. Return hungrier, together.",
 "The Tonkotsu Titan: The emulsion holds and you do not, {PARTY}. Vessel Nine keeps boiling. Return when you can stand the pressure.",
 "The Truffle Tyrant: Judged, {COOK}, and found wanting. The cloche stays closed. Refine together, then petition again.",
 "The Susano Chicken: The Fifth Bowl waits, {PARTY}. Every district sent you; return when every district believes in you again.",
}};
inline constexpr std::array<const char*,kBossCount> kBossPartyRematches{{
 "The Kettle Warden: Back for another pressure check, {COOK}? The kettle remembers the {COUNT} of you. Mind the valves this time.",
 "The Census Hen: A voluntary re-audit, {PARTY}? How civic. Pencils up, the Commuter Shoyu Express leaves when I say so.",
 "Glassbeak: You return to the glass together. Good. Reflections are only boring the first time, {COOK}.",
 "The Rail Conductor: Returning passengers! Track Two, same schedule. Let us see if the {COUNT} of you learned the timetable.",
 "The Brine Matriarch: The lake remembers your salt, {COOK}. Step out again together, and mind the undertow this time.",
 "The Chalk Comb: A retake, freely chosen, {PARTY}? Admirable. The Axiom Shoyu is on the board. Show your work.",
 "The Lattice Bantam: Back for a second load test, {COOK}? The gantry is calibrated. Bring the same bowls, stronger.",
 "The Blizzard Broody: You crossed the snowfield again by choice, {PARTY}. The kiosk respects stubbornness. So do I.",
 "The Orchard Hen: Back among the crates, {COOK}? The rows remember your footwork. Harvest rules still apply to all of you.",
 "The Chimney Rooster: Another round in the smoke, {PARTY}? The wok is already hot. Mind the draft lanes.",
 "The Bellringer: You return to the chamber by choice, {COOK}. Softly, then. The room remembers your rhythm.",
 "The Archivist Chick: A second reading, {PARTY}? The Margin-Note Miso is catalogued and waiting. Quietly, now.",
 "The Broth Broker: Back to the pit voluntarily, {COOK}? Volatility suits the {COUNT} of you. The Exchange Bowl is priced and ready.",
 "The Lantern Fowl: You found the lit path again, {PARTY}. One lantern per bowl, same as before. Show me more.",
 "The Golden Chicken: Again, at the counter where it started, {COOK}. Order boldly. I hold nothing back for friends.",
 "The Chashu Emperor: A second audience, {PARTY}? The braise is deep and the imperial stamp is warm. Seven ways, same as before.",
 "The Tonkotsu Titan: Back below the canal by choice, {COOK}. The vessels remember your spoon work. Forty-eight hours, same as always.",
 "The Truffle Tyrant: A repeat tasting, {PARTY}? Bold. The Critic's Portion is plated. My palate has not softened.",
 "The Susano Chicken: You came back beyond the gate by choice, {COOK}. Five rings, same count. Draw your ladles.",
}};
inline std::string bossWipeFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossWipeLine(id);
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return renderPartyTemplate(kBossPartyWipes[static_cast<std::size_t>(idx)],view);
}
inline std::string bossRematchFor(BossId id,const PartyView& view) {
 if(view.solo()) return bossRematchLine(id);
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 return renderPartyTemplate(kBossPartyRematches[static_cast<std::size_t>(idx)],view);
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
inline constexpr std::array<const char*,kBossCount> kBossMemoryTemplates{{
 "The Kettle Warden: Back on the pressure line, {COOK}? The kettle remembers the last boil.",
 "The Census Hen: Your file is still open, {COOK}. The audit resumes where it stopped.",
 "Glassbeak: The glass kept your reflection, {COOK}. Shatter it this time.",
 "The Rail Conductor: Same platform, {COOK}. This train remembers who missed it.",
 "The Brine Matriarch: The lake kept your seasoning, {COOK}. Prove it deeper this time.",
 "The Chalk Comb: Your last proof is still on the board, {COOK}. Show your work again.",
 "The Lattice Bantam: The last stress test is on file, {COOK}. Load it again.",
 "The Blizzard Broody: The snow kept your tracks, {COOK}. Walk them warmer this time.",
 "The Orchard Hen: The orchard remembers the last harvest, {COOK}. Earn the bowl again.",
 "The Chimney Rooster: The flue still smells of your last fire, {COOK}. Control it this time.",
 "The Bellringer: The bells remember your last rhythm, {COOK}. Keep time this time.",
 "The Archivist Chick: Your last recipe is filed under unfinished, {COOK}. Revise it.",
 "The Broth Broker: The market remembers your last position, {COOK}. Trade smarter this time.",
 "The Lantern Fowl: The lantern kept your shadow, {COOK}. Step into the light again.",
 "The Golden Chicken: Four ajitama again, {COOK}? I remember every attempt.",
 "The Chashu Emperor: The pork house remembers your last serving, {COOK}. Carve deeper this time.",
 "The Tonkotsu Titan: The broth remembers your last pressure, {COOK}. Brace again.",
 "The Truffle Tyrant: The court remembers your last aroma, {COOK}. Present a worthier bowl.",
 "The Susano Chicken: The Fifth Bowl remembers you, {COOK}. Every district watches again.",
}};
inline std::string bossMemoryFor(BossId id,int defeatCount,const PartyView& view) {
 if(defeatCount<=0) return "";
 const int idx=static_cast<int>(id);
 if(idx<0 || idx>=kBossCount) return "";
 // Boss depth 5: defeatCount saturates at 100000 in the durable
 // record; a corrupt larger value clamps instead of overflowing
 // the attempt number.
 const int attempt=defeatCount>=100000?100001:defeatCount+1;
 return renderPartyTemplate(kBossMemoryTemplates[static_cast<std::size_t>(idx)],view)+
        " Attempt "+std::to_string(attempt)+".";
}
inline std::string bossMemoryLine(BossId id,int defeatCount) {
 return bossMemoryFor(id,defeatCount,makePartyView(1u));
}
} // namespace ramen
