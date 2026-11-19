package com.ramentime.game.controllers;
import java.util.HashSet;
import java.util.Set;
/** Run directly on the host; verifies the Boss Suite best-times
 * policy (Batch S3, D-S2) without Android mocks: the prefs file
 * name and schema keys, the results-trailer parser (valid and
 * malformed shapes), store-if-better, the persisted delta wording,
 * and the display augmentation that replaces the session-scoped
 * native lines with persisted lines. The trailer format and the
 * four native delta wordings mirror BossSuite::resultsText
 * natively; if the native shape changes, the boss_suite_s3 host
 * suite fails loudly rather than this probe drifting silently.
 * The SharedPreferences read/write itself is Android-only and is
 * verified by the review checklist plus the device check, not
 * here. */
public final class BossSuiteTimesChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static String victoryCard(String bestLine,String deltaLine) {
  String card="BOSS SUITE RESULTS\nThe Kettle Warden - Victory in 0:01.66\nTier: Fresh | Party: 1 at start\n"+bestLine+"\n";
  if(deltaLine!=null) card+=deltaLine+"\n";
  return card+"Attempts: 1\nPress {Confirm}: retry | {Dodge}: boss select\nsuite-result row=0 tier=0 party=1 ticks=100 victory=1 attempts=1";
 }
 public static void main(String[] args) {
  // Prefs file identity: separate from every campaign prefs file.
  check(BossSuiteTimes.PREFS_NAME.equals("boss-suite-times"),"the suite prefs file is named exactly boss-suite-times");
  check(BossSuiteTimes.SCHEMA_VERSION==1,"the prefs file schema version is 1");
  check(BossSuiteTimes.KEY_SCHEMA.equals("schema_version"),"the schema key is schema_version");
  String[] campaignFiles={"arena-checkpoint","market-campaign","profiles","display","new-game-empty"};
  for(String name:campaignFiles) check(!BossSuiteTimes.PREFS_NAME.equals(name),"the suite prefs file differs from the campaign file "+name);
  check(BossSuiteTimes.ROW_COUNT==20,"the schema sizes 20 rows");
  check(BossSuiteTimes.TIER_COUNT==3,"the schema sizes 3 tiers");
  // Key space: 20 rows x 3 tiers, no collisions within or across namespaces.
  Set<String> bestKeys=new HashSet<>(),recordKeys=new HashSet<>();
  for(int row=0;row<20;row++) for(int tier=0;tier<3;tier++) {
   check(BossSuiteTimes.bestKey(row,tier).equals("best_"+row+"_"+tier),"the best key pins its shape for row "+row+" tier "+tier);
   check(BossSuiteTimes.recordKey(row,tier).equals("record_"+row+"_"+tier),"the record key pins its shape for row "+row+" tier "+tier);
   check(bestKeys.add(BossSuiteTimes.bestKey(row,tier)),"the best keys are distinct");
   check(recordKeys.add(BossSuiteTimes.recordKey(row,tier)),"the record keys are distinct");
   check(!bestKeys.contains(BossSuiteTimes.recordKey(row,tier)),"the best and record namespaces never collide");
  }
  check(bestKeys.size()==60 && recordKeys.size()==60,"the schema holds 60 best keys and 60 record keys");
  check(BossSuiteTimes.validRow(0) && BossSuiteTimes.validRow(19) && !BossSuiteTimes.validRow(-1) && !BossSuiteTimes.validRow(20),"row validity spans 0..19 exactly");
  check(BossSuiteTimes.validTier(0) && BossSuiteTimes.validTier(2) && !BossSuiteTimes.validTier(-1) && !BossSuiteTimes.validTier(3),"tier validity spans 0..2 exactly");
  // Trailer parsing: the valid shape, including the Opening row 14 and the last row 19.
  BossSuiteTimes.Result parsed=BossSuiteTimes.parseTrailer("BOSS SUITE RESULTS\nX\nsuite-result row=14 tier=2 party=12 ticks=123456 victory=1 attempts=7");
  check(parsed!=null,"the Opening-row trailer parses");
  check(parsed.row==14 && parsed.tier==2 && parsed.party==12 && parsed.ticks==123456 && parsed.victory && parsed.attempts==7,"the Opening-row trailer fields read exactly");
  BossSuiteTimes.Result last=BossSuiteTimes.parseTrailer("BOSS SUITE RESULTS\nX\nsuite-result row=19 tier=2 party=12 ticks=123456 victory=1 attempts=7");
  check(last!=null,"the last-row trailer parses");
  check(last.row==19 && last.tier==2 && last.party==12 && last.ticks==123456 && last.victory && last.attempts==7,"the last-row trailer fields read exactly");
  check(BossSuiteTimes.parseTrailer("no trailer here")==null,"text without a trailer parses to null");
  check(BossSuiteTimes.parseTrailer(null)==null,"null text parses to null");
  check(BossSuiteTimes.parseTrailer("")==null,"empty text parses to null");
  check(BossSuiteTimes.parseTrailer("suite-result ")==null,"a bare trailer prefix parses to null");
  String[] malformed={
   "suite-result row=0 tier=0 party=1 ticks=100 victory=1",
   "suite-result row=0 tier=0 party=1 ticks=100 victory=1 attempts=1 extra=2",
   "suite-result row=0 row=1 tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=20 tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=-1 tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=3 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=0 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=13 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=1 ticks=-5 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=1 ticks=100 victory=2 attempts=1",
   "suite-result row=0 tier=0 party=1 ticks=100 victory=1 attempts=-1",
   "suite-result row=x tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=1 ticks=10x victory=1 attempts=1",
   "suite-result row= tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row0 tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=0  tier=0 party=1 ticks=100 victory=1 attempts=1",
   "suite-result row=0 tier=0 party=1 ticks=9999999999999999999999 victory=1 attempts=1"
  };
  for(String bad:malformed) check(BossSuiteTimes.parseTrailer(bad)==null,"malformed trailer rejected: "+bad);
  check(BossSuiteTimes.parseTrailer("suite-result ticks=100 attempts=1 victory=1 party=1 tier=0 row=0")!=null,"field order does not matter to the parser");
  // Strip: trailer lines go, everything else stays byte-identical.
  check(BossSuiteTimes.stripTrailer(null).equals(""),"stripping null yields empty");
  String select="BOSS SUITE\nTier: Fresh | P1 chooses\nLevel 1 | Ordinary Ceramic Bowl | 1 technique | Apprentice | No sauce\n> The Kettle Warden\nPress {Confirm}: fight";
  check(BossSuiteTimes.stripTrailer(select)==select,"select text without a trailer returns unchanged");
  String card=victoryCard("Best this session: 0:01.66","First victory this session");
  String stripped=BossSuiteTimes.stripTrailer(card);
  check(!stripped.contains("suite-result"),"the trailer is stripped");
  check(stripped.equals(card.substring(0,card.lastIndexOf("\nsuite-result "))), "stripping removes only the trailer line");
  check(BossSuiteTimes.stripTrailer("suite-result row=99").equals(""),"a malformed trailer line is still stripped, never displayed");
  // Result identity: every field matters, including attempts.
  BossSuiteTimes.Result a=new BossSuiteTimes.Result(0,0,1,100,true,1);
  BossSuiteTimes.Result b=new BossSuiteTimes.Result(0,0,1,100,true,2);
  BossSuiteTimes.Result c=new BossSuiteTimes.Result(0,0,1,100,true,1);
  check(!BossSuiteTimes.resultKey(a).equals(BossSuiteTimes.resultKey(b)),"the attempt count disambiguates identical runs");
  check(BossSuiteTimes.resultKey(a).equals(BossSuiteTimes.resultKey(c)),"identical results share an identity");
  check(BossSuiteTimes.fingerprint(a).equals("1:100"),"the record fingerprint pins its shape");
  // Store-if-better: first victory, faster, slower, tie, defeat.
  check(BossSuiteTimes.shouldStore(a,null),"a first victory stores");
  check(BossSuiteTimes.shouldStore(a,200L),"a faster victory stores");
  check(!BossSuiteTimes.shouldStore(a,50L),"a slower victory never stores");
  check(!BossSuiteTimes.shouldStore(a,100L),"a tie never stores");
  check(BossSuiteTimes.shouldStore(a,-1L),"a corrupt negative prior best reads as no best, so the victory stores");
  BossSuiteTimes.Result defeat=new BossSuiteTimes.Result(0,0,1,100,false,1);
  check(!BossSuiteTimes.shouldStore(defeat,null),"a defeat never stores, even with no prior best");
  check(!BossSuiteTimes.shouldStore(defeat,200L),"a defeat never stores, even when faster than the best");
  check(!BossSuiteTimes.shouldStore(null,null),"a null result never stores");
  // Delta wording: honest when no prior best exists, exact margins otherwise.
  check(BossSuiteTimes.deltaLine(a,null,null).equals("First victory"),"no prior best reads as a first victory, never a delta against nothing");
  check(BossSuiteTimes.deltaLine(a,200L,null).equals("New best, ahead by 0:01.66"),"a record reads as a new best ahead by the exact margin");
  check(BossSuiteTimes.deltaLine(a,100L,"1:100").equals("New best"),"a tie with the record fingerprint reads as the record run (rotation recompute)");
  check(BossSuiteTimes.deltaLine(a,100L,"2:100").equals("Tied with best"),"a tie with a different fingerprint reads as a tie");
  check(BossSuiteTimes.deltaLine(a,100L,null).equals("Tied with best"),"a tie with no fingerprint reads as a tie");
  check(BossSuiteTimes.deltaLine(a,50L,null).equals("Behind best by 0:00.83"),"a slower run reads behind by the exact margin");
  check(BossSuiteTimes.deltaLine(defeat,null,null)==null,"a defeat carries no delta line");
  check(BossSuiteTimes.deltaLine(defeat,50L,null)==null,"a defeat carries no delta line even with a stored best");
  check(BossSuiteTimes.deltaLine(null,null,null)==null,"a null result carries no delta line");
  check(BossSuiteTimes.deltaLine(a,-5L,null).equals("First victory"),"a corrupt negative prior best reads as a first victory");
  // Best line and formatter reuse.
  check(BossSuiteTimes.bestLine(null).equals("No victory yet"),"no stored best reads as no victory yet");
  check(BossSuiteTimes.bestLine(3661L).equals("Best: 1:01.01"),"the best line formats through the shared formatter");
  check(BossSuiteTimes.bestLine(-3L).equals("No victory yet"),"a corrupt negative best reads as no victory yet");
  check(BossSuiteTimes.formatTicks(100).equals(FightHudPolicy.suiteTime(100)),"the tick formatter delegates to the shared formatter");
  check(BossSuiteTimes.formatTicks(Long.MAX_VALUE).equals(FightHudPolicy.suiteTime(Integer.MAX_VALUE)),"an extreme tick count clamps instead of overflowing");
  check(BossSuiteTimes.formatTicks(-9).equals("0:00.00"),"a negative tick count clamps to zero");
  // Native delta contract: the four wordings, and only those.
  check(BossSuiteTimes.isNativeDeltaLine("First victory this session"),"the first-victory native line is recognized");
  check(BossSuiteTimes.isNativeDeltaLine("New best this session, ahead by 0:01.66"),"the new-best native line is recognized");
  check(BossSuiteTimes.isNativeDeltaLine("Tied with the session best"),"the tied native line is recognized");
  check(BossSuiteTimes.isNativeDeltaLine("Behind the session best by 0:00.83"),"the behind native line is recognized");
  check(!BossSuiteTimes.isNativeDeltaLine("Attempts: 1"),"the attempts line is not a delta line");
  check(!BossSuiteTimes.isNativeDeltaLine("Best this session: 0:01.66"),"the best line is not a delta line");
  check(!BossSuiteTimes.isNativeDeltaLine(null),"null is not a delta line");
  check(!BossSuiteTimes.isNativeDeltaLine("New best"),"the persisted wording is not a native line");
  // Augment: the displayed card replaces session lines with persisted lines.
  String shown=BossSuiteTimes.augment(victoryCard("Best this session: 0:01.66","First victory this session"),null,null);
  check(shown.contains("Best: 0:01.66"),"a first victory shows its own time as the persisted best");
  check(shown.contains("First victory") && !shown.contains("First victory this session"),"a first victory shows the persisted wording, never the session wording");
  check(!shown.contains("Best this session"),"the session best line is replaced, never kept beside the persisted line");
  check(!shown.contains("suite-result"),"the augmented card carries no trailer");
  check(shown.endsWith("Press {Confirm}: retry | {Dodge}: boss select"),"the hints stay last on the augmented card");
  String behind=BossSuiteTimes.augment(victoryCard("Best this session: 0:00.83","Behind the session best by 0:00.83"),50L,null);
  check(behind.contains("Best: 0:00.83"),"a slower run shows the kept persisted best");
  check(behind.contains("Behind best by 0:00.83") && !behind.contains("Behind the session best"),"a slower run shows the persisted delta, never the session delta");
  String record=BossSuiteTimes.augment(victoryCard("Best this session: 0:01.66","New best this session, ahead by 0:01.66"),200L,null);
  check(record.contains("Best: 0:01.66") && record.contains("New best, ahead by 0:01.66"),"a record shows the new best and the persisted margin");
  // Defeat augment: best line replaced, no delta added.
  String defeatCard="BOSS SUITE RESULTS\nThe Kettle Warden - The party fell at 0:01.66\nTier: Fresh | Party: 1 at start\nNo victory yet this session\nAttempts: 1\nPress {Confirm}: retry | {Dodge}: boss select\nsuite-result row=0 tier=0 party=1 ticks=100 victory=0 attempts=1";
  String defeatShown=BossSuiteTimes.augment(defeatCard,50L,null);
  check(defeatShown.contains("Best: 0:00.83"),"a defeat shows the persisted best");
  check(!defeatShown.contains("Behind best") && !defeatShown.contains("First victory") && !defeatShown.contains("New best") && !defeatShown.contains("Tied"),"a defeat gains no delta line");
  check(!defeatShown.contains("suite-result"),"the defeat card carries no trailer");
  String defeatFresh=BossSuiteTimes.augment(defeatCard,null,null);
  check(defeatFresh.contains("No victory yet"),"a defeat with no stored best reads as no victory yet");
  // Fallbacks: no native best line, no trailer, null.
  String noBestLine="BOSS SUITE RESULTS\nX\nAttempts: 1\nPress {Confirm}: retry | {Dodge}: boss select\nsuite-result row=0 tier=0 party=1 ticks=100 victory=1 attempts=1";
  String fallback=BossSuiteTimes.augment(noBestLine,null,null);
  check(fallback.indexOf("Best: 0:01.66")<fallback.indexOf("Press {Confirm}: retry"),"without a native best line the persisted lines insert before the hints");
  check(BossSuiteTimes.augment(select,null,null).equals(select),"select text passes through augmentation unchanged");
  check(BossSuiteTimes.augment(null,null,null).equals(""),"null text augments to empty");
  check(BossSuiteTimes.augment("suite-result row=99 tier=0 party=1 ticks=1 victory=1 attempts=1",null,null).equals(""),"a malformed trailer augments to stripped text and persists nothing");
  System.out.println("BossSuiteTimesChecks: "+checks+" checks passed");
 }
}
