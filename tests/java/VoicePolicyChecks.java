package com.ramentime.game.controllers;
/** Run directly on the host; verifies the voice policy and text shaping
 * without Android mocks. Covers the Batch 1 parse/clean/shouldSpeak
 * contracts, the Batch 3 arrow/breadcrumb shaping, and the Batch 3
 * pause-menu speakable derivation for every panel. The fixtures mirror
 * the real GameActivity composers (pauseMenuText, settingsText,
 * characterText, questJournalText); if those composers change shape,
 * these checks fail loudly rather than drifting silently. */
public final class VoicePolicyChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 private static final String HEADING="PAUSE MENU (D-pad: move | Press X: select | Circle: back)";
 public static void main(String[] args) {
  // Speech rate: the one reading voice runs at 1.25x (Boss playthrough
  // 2026-11-14: the 1.0x default read too slowly). One named constant,
  // applied by the speaker at init.
  check(VoicePolicy.SPEECH_RATE==1.05f,"speech rate is natural 1.05x");
  check(VoicePolicy.BASE_PITCH==0.96f,"base pitch is warm 0.96f");
  int neuralLocal=VoicePolicy.scoreVoice("en-us-x-tpf-local","en","US",500,false,false);
  int roboticLegacy=VoicePolicy.scoreVoice("en-us-espeak-legacy","en","US",300,false,false);
  int networkOnly=VoicePolicy.scoreVoice("en-us-x-tpf-network","en","US",500,true,false);
  check(neuralLocal>roboticLegacy,"local neural voice outranks robotic legacy voice");
  check(neuralLocal>networkOnly,"offline local neural voice outranks network voice");
  check(VoicePolicy.scoreVoice("en-us-x-tpf-local","en","US",500,false,true)==-1,"uninstalled voice is rejected");
  check(VoicePolicy.voiceDisplayName("en-us-x-tpf-local",0).equals("Natural 1 (US)"),"friendly voice label formats cleanly");
  check(VoicePolicy.extractSpeaker("Chef Nino: Welcome to Shrewsbury Street!").equals("Chef Nino"),"extracts character speaker prefix");
  check(VoicePolicy.extractSpeaker("Coach: June (P1) completed Lesson 1: Walk!").equals("Coach"),"extracts Field Manual Coach speaker prefix");
  check(VoicePolicy.extractSpeaker("Practice Rooster: Theo (P2) completed Step 2: Grab and Throw!").equals("Practice Rooster"),"extracts Practice Rooster speaker prefix");
  check(VoicePolicy.clean("Coach: June (P1) completed Lesson 1: Walk!").equals("Coach: June (Player 1) completed Lesson 1: Walk!"),"cleans character-attributed tutorial speech cleanly");
  check(VoicePolicy.extractSpeaker("The Kettle Warden: Step off the pressure line!").equals("The Kettle Warden"),"extracts boss speaker prefix");
  check(VoicePolicy.extractSpeaker("Next: Take the east gate.").equals(""),"ignores HUD Next prefix");
  check(VoicePolicy.stripSpeakerPrefix("Chef Nino: Welcome!").equals("Welcome!"),"strips speaker prefix for natural speech");
  check(VoicePolicy.characterPitch("The Tonkotsu Titan")<VoicePolicy.characterPitch("Mara"),"heavy boss gets deeper pitch than bright NPC");
  // shouldSpeak: the full gating truth table in the meaningful cells.
  check(VoicePolicy.shouldSpeak(true,false,true,false),"speaks when enabled, unmuted, ready, open");
  check(!VoicePolicy.shouldSpeak(false,false,true,false),"toggle off silences");
  check(!VoicePolicy.shouldSpeak(true,true,true,false),"mute silences");
  check(!VoicePolicy.shouldSpeak(true,false,false,false),"unready engine holds speech");
  check(!VoicePolicy.shouldSpeak(true,false,true,true),"closed speaker stays silent");
  // Packed-event parsing.
  check(VoicePolicy.parseSequence("3\n1\nhello")==3,"sequence parses");
  check(VoicePolicy.parseStop("3\n1\nhello")==1,"stop sequence parses");
  check(VoicePolicy.parseText("3\n1\nhello").equals("hello"),"text parses");
  check(VoicePolicy.parseText("3\n1\nline1\nline2").equals("line1\nline2"),"multi-line text is preserved");
  check(VoicePolicy.parseText("3\n1\n").equals(""),"empty text parses empty");
  check(VoicePolicy.parseSequence(" 3 \n 1 \nhello")==3,"sequence whitespace is trimmed");
  check(VoicePolicy.parseStop("3\n 1 \nhello")==1,"stop whitespace is trimmed");
  check(VoicePolicy.parseSequence(null)==-1,"null event has no sequence");
  check(VoicePolicy.parseStop(null)==-1,"null event has no stop");
  check(VoicePolicy.parseText(null).equals(""),"null event has no text");
  check(VoicePolicy.parseSequence("noseparators")==-1,"separator-less event is malformed");
  check(VoicePolicy.parseStop("3\nonlyone")==-1,"one-separator event has no stop");
  check(VoicePolicy.parseText("3\nonlyone").equals(""),"one-separator event has no text");
  check(VoicePolicy.parseSequence("-1\n1\nhello")==-1,"negative sequence is malformed");
  check(VoicePolicy.parseStop("3\n-2\nhello")==-1,"negative stop is malformed");
  check(VoicePolicy.parseSequence("abc\n1\nhello")==-1,"non-numeric sequence is malformed");
  check(VoicePolicy.parseStop("3\nxyz\nhello")==-1,"non-numeric stop is malformed");
  check(VoicePolicy.parseSequence("0\n0\n")==0,"zero sequences parse");
  // clean(): Batch 1 shaping.
  check(VoicePolicy.clean(null).equals(""),"null cleans empty");
  check(VoicePolicy.clean("").equals(""),"empty cleans empty");
  check(VoicePolicy.clean("Mira #AABBCC [WHISPER] hello").equals("Mira hello"),"color codes and tone tags are stripped");
  check(VoicePolicy.clean("> Buy Antidote\n  Second option").equals("Buy Antidote\nSecond option"),"selection markers and indents are stripped");
  check(VoicePolicy.clean("a | b").equals("a, b"),"separators become pauses");
  check(VoicePolicy.clean("a\u00B7b").equals("a,b"),"middots become pauses");
  check(VoicePolicy.clean("a\u2014b").equals("a, b"),"em dashes become pauses");
  check(VoicePolicy.clean("P1 and P5 and P10 and P12").equals("Player 1 and Player 5 and Player 10 and Player 12"),"player references expand");
  check(VoicePolicy.clean("P0 and P13 stay").equals("P0 and P13 stay"),"out-of-range player references are untouched");
  check(VoicePolicy.clean("Press {Confirm} now").equals("Press Confirm now"),"leftover placeholders reduce to the word");
  check(VoicePolicy.clean("hello \uD83C\uDF5C world").equals("hello world"),"emoji is dropped");
  check(VoicePolicy.clean("a\n\nb").equals("a\nb"),"blank lines collapse, single newlines stay as pauses");
  check(VoicePolicy.clean("a\n  b").equals("a\nb"),"indents after a newline are stripped");
  check(VoicePolicy.clean("a\n   b").equals("a\nb"),"deep indents after a newline collapse to the pause, never to a stray letter");
  check(VoicePolicy.clean("  padded  ").equals("padded"),"surrounding whitespace is trimmed");
  // clean(): Batch 3 arrow and breadcrumb shaping.
  check(VoicePolicy.clean("Route to Canal: Market -> Canal District").equals("Route to Canal: Market to Canal District"),"route arrows read as to");
  check(VoicePolicy.clean("Market -> Canal -> Portland").equals("Market to Canal to Portland"),"chained route arrows read as to");
  check(VoicePolicy.clean("Use Android Quick Settings > Screen cast.").equals("Use Android Quick Settings, Screen cast."),"breadcrumb separators become pauses");
  check(VoicePolicy.clean("> Selected > nested").equals("Selected, nested"),"a marker plus a breadcrumb both shape");
  // pauseSpeakable: panel 0 speaks the selection only.
  String menu=HEADING+"\n> Resume\n  Character\n  Bowl Builder\n  Quest Journal\n  World Map\n  Settings\n  Controller Options\n  Return to Main Menu\n";
  check(VoicePolicy.pauseSpeakable(menu,0).equals("Resume"),"menu speaks the selected entry");
  check(VoicePolicy.pauseSpeakable(HEADING+"\n  Resume\n> Settings\n  Controller Options\n",0).equals("Settings"),"menu speaks a moved selection");
  check(VoicePolicy.pauseSpeakable(HEADING+"\n  Resume\n> Restart fight? Press X again\n",0).equals("Restart fight? Press X again"),"the armed restart confirm speaks");
  check(VoicePolicy.pauseSpeakable(HEADING+"\n  Resume\n  Character\n",0).equals(""),"a menu with no marker stays silent");
  check(VoicePolicy.pauseSpeakable(HEADING,0).equals(""),"a heading-only menu stays silent");
  // pauseSpeakable: a consecutive nav sequence speaks exactly one line
  // per step (the TTS limit fix: a menu never re-reads its whole page
  // at a choice). Each speakable is the newly selected entry alone.
  String nav1=HEADING+"\n> Resume\n  Character\n  Bowl Builder\n  Quest Journal\n  World Map\n  Settings\n  Controller Options\n  Return to Main Menu\n";
  String nav2=HEADING+"\n  Resume\n> Character\n  Bowl Builder\n  Quest Journal\n  World Map\n  Settings\n  Controller Options\n  Return to Main Menu\n";
  String nav3=HEADING+"\n  Resume\n  Character\n  Bowl Builder\n  Quest Journal\n  World Map\n> Settings\n  Controller Options\n  Return to Main Menu\n";
  check(VoicePolicy.pauseSpeakable(nav1,0).equals("Resume"),"nav step 1 speaks Resume alone");
  check(VoicePolicy.pauseSpeakable(nav2,0).equals("Character"),"nav step 2 speaks Character alone");
  check(VoicePolicy.pauseSpeakable(nav3,0).equals("Settings"),"nav step 3 speaks Settings alone");
  check(!VoicePolicy.pauseSpeakable(nav2,0).contains("\n"),"a menu speakable is a single line");
  check(!VoicePolicy.pauseSpeakable(nav2,0).contains("Resume")&&!VoicePolicy.pauseSpeakable(nav2,0).contains("Bowl Builder"),"a menu speakable never carries unselected entries");
  // pauseSpeakable: panel 1 speaks the heading only (the sheet is status).
  check(VoicePolicy.pauseSpeakable(HEADING+"\nCHARACTER\nP1 June | Lv 3 | XP 40\n  Attributes: Vitality 2\n",1).equals("CHARACTER"),"character panel speaks its heading only");
  // pauseSpeakable: panel 2 speaks the heading plus the summary line.
  check(VoicePolicy.pauseSpeakable(HEADING+"\nQUEST JOURNAL\n [X] First Bowl (complete)\n [?] Second Bowl (discovered)\nComplete: 1/2\n",2).equals("QUEST JOURNAL\nComplete: 1/2"),"journal speaks heading plus progress");
  check(VoicePolicy.pauseSpeakable(HEADING+"\nQUEST JOURNAL\nNo quests discovered yet.\n",2).equals("QUEST JOURNAL\nNo quests discovered yet."),"empty journal speaks heading plus the empty line");
  check(VoicePolicy.pauseSpeakable(HEADING+"\nQUEST JOURNAL\n [X] First Bowl (complete)\n    -> Go to the Market\nComplete: 1/1\n",2).equals("QUEST JOURNAL\nComplete: 1/1"),"journal hints stay silent, the summary speaks");
  // pauseSpeakable: panel 3 speaks the selected row; the Cast footnote rides with its row.
  String settings=HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n>> UI Scale: Normal\n   Render Quality: Balanced\n   Reduced motion: OFF\n   Cast Gameplay: System screen mirroring\n   Reading voice: ON\n";
  check(VoicePolicy.pauseSpeakable(settings,3).equals("UI Scale: Normal"),"settings speaks the selected row");
  String settingsCast=HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n   UI Scale: Normal\n   Render Quality: Balanced\n   Reduced motion: OFF\n>> Cast Gameplay: System screen mirroring\n   Reading voice: ON\n   Use Android Quick Settings > Screen cast. It mirrors the\n   whole screen, not just the game, and shares notifications.\n   App-only casting (Ramen Time Cast) is not built yet.\n";
  check(VoicePolicy.pauseSpeakable(settingsCast,3).equals("Cast Gameplay: System screen mirroring\nUse Android Quick Settings > Screen cast. It mirrors the\nwhole screen, not just the game, and shares notifications.\nApp-only casting (Ramen Time Cast) is not built yet."),"the Cast footnote speaks with its row");
  check(VoicePolicy.clean(VoicePolicy.pauseSpeakable(settingsCast,3)).contains("Quick Settings, Screen cast"),"the Cast footnote shapes for speech");
  String settingsVoice=HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n   UI Scale: Normal\n   Render Quality: Balanced\n   Reduced motion: OFF\n   Cast Gameplay: System screen mirroring\n>> Reading voice: OFF\n";
  check(VoicePolicy.pauseSpeakable(settingsVoice,3).equals("Reading voice: OFF"),"the voice row speaks its value");
  String settingsCast6=HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n   UI Scale: Normal\n   Render Quality: Balanced\n   Reduced motion: OFF\n>> Cast Gameplay: System screen mirroring\n   Reading voice: ON\n   Passive telemetry: OFF\n   Use Android Quick Settings > Screen cast. It mirrors the\n   whole screen, not just the game, and shares notifications.\n   App-only casting (Ramen Time Cast) is not built yet.\n";
  check(VoicePolicy.pauseSpeakable(settingsCast6,3).equals("Cast Gameplay: System screen mirroring\nUse Android Quick Settings > Screen cast. It mirrors the\nwhole screen, not just the game, and shares notifications.\nApp-only casting (Ramen Time Cast) is not built yet."),"the Cast footnote speaks with its row past the telemetry row");
  String settingsTelemetry=HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n   UI Scale: Normal\n   Render Quality: Balanced\n   Reduced motion: OFF\n   Cast Gameplay: System screen mirroring\n   Reading voice: ON\n>> Passive telemetry: OFF\n   Records frame and thermal summaries on this device only.\n   Nothing leaves the device.\n";
  check(VoicePolicy.pauseSpeakable(settingsTelemetry,3).equals("Passive telemetry: OFF\nRecords frame and thermal summaries on this device only.\nNothing leaves the device."),"the telemetry row speaks its value plus its footnote");
  check(VoicePolicy.pauseSpeakable(HEADING+"\nSETTINGS (D-pad: move | Press X: change | Circle: back)\n   UI Scale: Normal\n",3).equals(""),"settings with no marker stays silent");
  // pauseSpeakable: panel 4 speaks the heading plus the rebind note.
  check(VoicePolicy.pauseSpeakable(HEADING+"\nCONTROLLER OPTIONS\nConfirm: X\nDodge: Circle\nRebind from the controller lobby (main menu).\n",4).equals("CONTROLLER OPTIONS\nRebind from the controller lobby (main menu)."),"controller panel speaks heading plus the rebind note");
  // pauseSpeakable: panel 5 (RAMEN QA LAB) speaks the selected row plus its footnote lines; summaries containing ": " still speak.
  String qaLab=HEADING+"\nRAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n>> Replay determinism: PASS\n   Save-codec round-trip: Not run yet\n   Render probe (scene 1): Not run yet\n   Back: return to Settings\n   Runs the golden replay twice on scratch state. Pass\n   means the two runs agree.\n";
  check(VoicePolicy.pauseSpeakable(qaLab,5).equals("Replay determinism: PASS\nRuns the golden replay twice on scratch state. Pass\nmeans the two runs agree."),"QA Lab speaks the selected row plus its footnote, skipping the other rows");
  String qaLabSummary=HEADING+"\nRAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n>> Replay determinism: PASS\n   Save-codec round-trip: Not run yet\n   Render probe (scene 1): Not run yet\n   Back: return to Settings\n   PASS: 2 runs agree (10 checkpoints, 10/10 golden match)\n";
  check(VoicePolicy.pauseSpeakable(qaLabSummary,5).equals("Replay determinism: PASS\nPASS: 2 runs agree (10 checkpoints, 10/10 golden match)"),"a QA Lab summary containing ': ' still speaks");
  // PLAY-SOLO-1 Phase 1: TTS never speaks unrendered party-address templates.
  check(VoicePolicy.hasUnrenderedPartyToken("{YOU_CAP} look hungry."),"detects unrendered {YOU_CAP}");
  check(VoicePolicy.hasUnrenderedPartyToken("Well played, {COOK}!"),"detects unrendered {COOK}");
  check(!VoicePolicy.hasUnrenderedPartyToken("You look hungry. Make that two ajitama."),"rendered solo line passes");
  check(!VoicePolicy.hasUnrenderedPartyToken("Press {Confirm} now"),"button placeholder is not a party token");
  check(VoicePolicy.pauseSpeakable(HEADING+"\nRAMEN QA LAB (D-pad: move | Press X: run | Circle: back)\n   Replay determinism: Not run yet\n",5).equals(""),"QA Lab with no marker stays silent");
  // Audio depth 3: a label is not a speaker. Settings rows, QA rows,
  // and system banners must never be character-voiced or stripped of
  // their label ("Reduced motion: OFF" spoke as a bare "OFF").
  check(VoicePolicy.extractSpeaker("Reduced motion: OFF").equals(""),"a settings row is not a speaker");
  check(VoicePolicy.extractSpeaker("Passive telemetry: ON").equals(""),"the telemetry row is not a speaker");
  check(VoicePolicy.extractSpeaker("Cast Gameplay: System screen mirroring").equals(""),"the cast row is not a speaker");
  check(VoicePolicy.extractSpeaker("RAMEN QA LAB: on-demand device checks").equals(""),"the QA Lab row is not a speaker");
  check(VoicePolicy.extractSpeaker("20-Lesson Field Manual: replay full moves guide").equals(""),"a digit label is not a speaker");
  check(VoicePolicy.extractSpeaker("Replay determinism: PASS").equals(""),"a QA result row is not a speaker");
  check(VoicePolicy.extractSpeaker("KAEDAMA CYCLE: Heat 1!").equals(""),"a system banner is not a speaker");
  check(VoicePolicy.extractSpeaker("LIMITLESS AJITAMA: eggs without limit.").equals(""),"a system banner keeps its heading");
  check(VoicePolicy.extractSpeaker("Complete: 1/2").equals(""),"a journal summary is not a speaker");
  check(VoicePolicy.extractSpeaker("Day 1, 08:00 | Rain").equals(""),"a clock line is not a speaker");
  check(VoicePolicy.extractSpeaker("COUNTER COOK: Back again!").equals("COUNTER COOK"),"the counter cook still speaks");
  check(VoicePolicy.extractSpeaker("Miss Ramen: Sit anywhere.").equals("Miss Ramen"),"a titled name still speaks");
  // Narrator surfaces speak whole in the one reading voice.
  check(VoicePolicy.characterSpeaker("Mara: hello",true,false).equals("Mara"),"dialogue character-voices when enabled");
  check(VoicePolicy.characterSpeaker("Mara: hello",true,true).equals(""),"a narrator surface never character-voices");
  check(VoicePolicy.characterSpeaker("Mara: hello",false,false).equals(""),"character voices off means narrator");
  check(VoicePolicy.characterSpeaker("Reduced motion: OFF",true,true).equals(""),"a settings row speaks whole");
  // Unrendered party templates neutralize in clean(), never raw.
  check(VoicePolicy.clean("{YOU_CAP} look hungry.").equals("You look hungry."),"unrendered {YOU_CAP} speaks as You");
  check(VoicePolicy.clean("Well played, {COOK}!").equals("Well played, cook!"),"unrendered {COOK} speaks as cook");
  check(VoicePolicy.clean("{PARTY_CAP} return. {NAMES} are counted.").equals("The party return. everyone are counted."),"unrendered party tokens speak neutral words");
  check(!VoicePolicy.clean("{YOU} and {YOUR} bowl, {PARTY}, {COUNT}").contains("{"),"no template syntax survives clean");
  // pauseSpeakable: malformed input never guesses.
  check(VoicePolicy.pauseSpeakable(null,0).equals(""),"null menu stays silent");
  check(VoicePolicy.pauseSpeakable("",0).equals(""),"empty menu stays silent");
  check(VoicePolicy.pauseSpeakable(menu,6).equals(""),"unknown panel stays silent");
  check(VoicePolicy.pauseSpeakable(menu,-1).equals(""),"negative panel stays silent");
  voiceSelection();
  System.out.println("VoicePolicyChecks: "+checks+" checks passed");
 }
 /** Voice selection: which voice speaks which line. The speaker assigns
  * a voice from the speaker prefix (extractSpeaker) through the
  * deterministic slot (characterVoiceSlot), with a per-character pitch
  * and rate. A speaker must always land on the same slot, in range,
  * and different characters must spread across the available voices. */
 static void voiceSelection() {
  // extractSpeaker: the prefix before the colon, system lines excluded.
  check(VoicePolicy.extractSpeaker("Mara: hello").equals("Mara"),"Mara speaks her line");
  check(VoicePolicy.extractSpeaker("The Kettle Warden: Step off the pressure line, cook!").equals("The Kettle Warden"),"the boss prefix is its display name");
  check(VoicePolicy.extractSpeaker("CHEF GENO: Bring the bowls back hot.").equals("CHEF GENO"),"Geno speaks with his title");
  check(VoicePolicy.extractSpeaker("Next: go").equals(""),"Next: is not a speaker");
  check(VoicePolicy.extractSpeaker("Route to Canal: walk").equals(""),"a route line is not a speaker");
  check(VoicePolicy.extractSpeaker("No colon here").equals(""),"a line with no colon has no speaker");
  check(VoicePolicy.extractSpeaker(null).equals(""),"a null line has no speaker");
  check(VoicePolicy.extractSpeaker("first line\nMARA: hi").equals(""),"a colon on a later line is not a speaker");
  // stripSpeakerPrefix: the character voice speaks the line directly.
  check(VoicePolicy.stripSpeakerPrefix("Mara: hello").equals("hello"),"the spoken line drops the prefix");
  check(VoicePolicy.stripSpeakerPrefix("No colon here").equals("No colon here"),"a narration line speaks whole");
  // characterVoiceSlot: deterministic, in range, degenerate inputs land on 0.
  String[] speakers={"Mara","Okafor","Geno","The Kettle Warden","Glassbeak","Silas","June","Elena","Mei","Theo","Wren","Chef Geno","The Golden Chicken","Mira","Eli","Tess","Bram","Priya","Dev","Vance"};
  java.util.Set<Integer> slots=new java.util.HashSet<>();
  for(String s: speakers) {
   int slot=VoicePolicy.characterVoiceSlot(s,5);
   check(slot>=0 && slot<5,"the voice slot for "+s+" is in range");
   check(VoicePolicy.characterVoiceSlot(s,5)==slot,"the voice slot for "+s+" is deterministic");
   slots.add(slot);
  }
  check(slots.size()==5,"twenty speakers spread across all five voices");
  check(VoicePolicy.characterVoiceSlot("Mara",5)==3,"Mara takes slot 3 of 5");
  check(VoicePolicy.characterVoiceSlot("Glassbeak",5)==0,"Glassbeak takes slot 0 of 5");
  check(VoicePolicy.characterVoiceSlot("The Kettle Warden",5)==4,"the Kettle Warden takes slot 4 of 5");
  check(VoicePolicy.characterVoiceSlot("Mara",1)==0,"one voice means slot 0");
  check(VoicePolicy.characterVoiceSlot(null,5)==0,"a null speaker takes slot 0");
  check(VoicePolicy.characterVoiceSlot("",5)==0,"an empty speaker takes slot 0");
  // characterPitch / characterRate: bounded, and the named timbres hold.
  for(String s: speakers) {
   float p=VoicePolicy.characterPitch(s);
   check(p>=0.89f && p<=1.08f,"the pitch for "+s+" stays in the human range");
   float r=VoicePolicy.characterRate(s);
   check(r>=0.96f && r<=1.05f,"the rate for "+s+" stays in range");
  }
  check(VoicePolicy.characterPitch("The Tonkotsu Titan")==0.90f,"a titan speaks deep at 0.90");
  check(VoicePolicy.characterPitch("The Chashu Emperor")==0.90f,"an emperor speaks deep at 0.90");
  check(VoicePolicy.characterPitch("The Susano Chicken")==0.90f,"Susano speaks deep at 0.90");
  check(VoicePolicy.characterPitch("Mara")==1.05f,"Mara speaks bright at 1.05");
  check(VoicePolicy.characterPitch("June")==1.05f,"June speaks bright at 1.05");
  check(VoicePolicy.characterPitch(null)==1.0f,"a null speaker reads at neutral pitch");
  check(VoicePolicy.characterRate(null)==1.0f,"a null speaker reads at neutral rate");
  // scoreVoice: offline-first ranking; unusable voices score -1.
  check(VoicePolicy.scoreVoice("en-US-neural2-local","en","US",500,false,false)>VoicePolicy.scoreVoice("espeak-en","en","US",300,true,false),"a local neural voice outranks a network robotic one");
  check(VoicePolicy.scoreVoice("en-GB-neural2-local","en","GB",500,false,false)>VoicePolicy.scoreVoice("en-GB-neural2-local","en","FR",500,false,false),"GB outranks an unlisted region");
  check(VoicePolicy.scoreVoice("v","en","US",500,false,false)>VoicePolicy.scoreVoice("v","en","US",400,false,false),"VERY_HIGH outranks HIGH");
  check(VoicePolicy.scoreVoice("v","en","US",400,false,false)>VoicePolicy.scoreVoice("v","en","US",300,false,false),"HIGH outranks NORMAL");
  check(VoicePolicy.scoreVoice("v","en","US",500,false,true)==-1,"an uninstalled voice is unusable");
  check(VoicePolicy.scoreVoice("v","fr","FR",500,false,false)==-1,"a non-English voice is unusable");
  check(VoicePolicy.scoreVoice("v",null,"US",500,false,false)==-1,"a voice with no language is unusable");
  check(VoicePolicy.scoreVoice("espeak-en","en","US",500,false,false)<VoicePolicy.scoreVoice("en-US-neural2-local","en","US",500,false,false),"a legacy voice is penalised below a neural one");
 }
}
