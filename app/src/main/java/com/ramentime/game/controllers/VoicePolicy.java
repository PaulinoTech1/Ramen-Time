package com.ramentime.game.controllers;
/** Pure voice policy and text shaping (Voice milestone, C4). No Android
 * APIs, no TTS: probe-tested on a plain JVM like MusicPolicy. The
 * speaker (VoiceSpeaker) owns the engine; this class owns the
 * decisions: when speech is allowed, how the packed native event is
 * read, and how display text is shaped for the ear. */
final class VoicePolicy {
 /** Natural reading cadence: 1.05x speed with a slightly warmer 0.96f
  * base pitch. The old 1.25x rate introduced robotic time-stretching
  * artifacts on Android TTS; 1.05x stays brisk without sounding synthetic. */
 static final float SPEECH_RATE=1.05f;
 static final float BASE_PITCH=0.96f;
 /** Settings row honesty (accessibility depth 3): the Reading voice
  * row names a failed or still-initialising engine instead of a
  * silent ON, and the Voice style row names a single installed voice
  * whose cycle press changes nothing. */
 static String readingVoiceLabel(boolean enabled,boolean ready,boolean failed) {
  if(!enabled) return "OFF";
  if(failed) return "ON (unavailable)";
  return ready ? "ON" : "ON (starting)";
 }
 static String voiceStyleLabel(String activeLabel,int voiceCount,boolean failed) {
  if(failed || voiceCount<=0) return "Unavailable";
  return voiceCount==1 ? activeLabel+" (only voice)" : activeLabel;
 }
 static boolean voiceStyleActs(int voiceCount,boolean ready) { return ready && voiceCount>1; }
 /** Rank candidate Android TTS voices so the speaker automatically picks
  * the most natural, high-quality local neural English voice instead of
  * the robotic engine default. Returns -1 for unusable voices. */
 static int scoreVoice(String name,String language,String country,int quality,boolean networkRequired,boolean notInstalled) {
  if(notInstalled || language==null || !language.equalsIgnoreCase("en")) return -1;
  int score=0;
  // Offline-first: strongly prefer installed on-device voices.
  if(!networkRequired) score+=1000;
  if("US".equalsIgnoreCase(country)) score+=200;
  else if("GB".equalsIgnoreCase(country) || "AU".equalsIgnoreCase(country) || "CA".equalsIgnoreCase(country)) score+=120;
  else score+=60;
  // Android Voice.QUALITY_* constants: VERY_HIGH=500, HIGH=400, NORMAL=300.
  if(quality>=500) score+=400;
  else if(quality>=400) score+=250;
  else if(quality>=300) score+=80;
  String lower=name==null?"":name.toLowerCase(java.util.Locale.ROOT);
  // Prefer Google's warmer modern local neural voice profiles on Pixel.
  if(lower.contains("-local")) score+=80;
  if(lower.contains("-tpf-") || lower.contains("-iom-") || lower.contains("-tpd-")) score+=140;
  else if(lower.contains("-sfg-") || lower.contains("-iob-") || lower.contains("-iol-")) score+=110;
  // Penalize legacy/robotic concatenative voices.
  if(lower.contains("espeak") || lower.contains("pico") || lower.contains("legacy") || lower.contains("compact")) score-=350;
  return score;
 }
 /** Friendly short label for a TTS voice in the Settings panel. */
 static String voiceDisplayName(String voiceName,int index) {
  if(voiceName==null || voiceName.isEmpty()) return "Natural "+(index+1);
  String lower=voiceName.toLowerCase(java.util.Locale.ROOT);
  String region=lower.contains("en-us")?"US":lower.contains("en-gb")?"UK":lower.contains("en-au")?"AU":"EN";
  return "Natural "+(index+1)+" ("+region+")";
 }
 /** Extract a leading character/boss speaker prefix ("Mara: hello" -> "Mara"),
  * or "" for narrator/HUD lines (skips system prefixes like "Next:", "Route to ...:",
  * "West gate:", "Settings:"). */
 static String extractSpeaker(String text) {
  if(text==null) return "";
  int colon=text.indexOf(':');
  if(colon<=1 || colon>32) return "";
  String candidate=text.substring(0,colon).trim();
  if(candidate.isEmpty() || candidate.contains("\n")) return "";
  // A speaker is a name, not a label: every word starts with a capital
  // (Mara, Chef Nino, COUNTER COOK, The Kettle Warden) and the
  // candidate carries no digits or label punctuation. Without this,
  // settings rows and system banners read as characters and their
  // labels are stripped before speaking ("Reduced motion: OFF" spoke
  // as a bare "OFF", "KAEDAMA CYCLE: ..." lost its heading).
  for(String word:candidate.split(" ")) {
   if(word.isEmpty() || !Character.isUpperCase(word.charAt(0))) return "";
   for(int i=0;i<word.length();i++) {
    char c=word.charAt(i);
    if(!Character.isLetter(c) && c!='\'' && c!='-' && c!='.' && c!='&') return "";
   }
  }
  String lower=candidate.toLowerCase(java.util.Locale.ROOT);
  if(lower.equals("quest") || lower.equals("next") || lower.equals("details") || lower.equals("detail")
     || lower.equals("seals") || lower.equals("plaques") || lower.equals("locals")
     || lower.equals("complete") || lower.equals("menu") || lower.equals("order")
     || lower.equals("total") || lower.equals("kaedama cycle")
     || lower.equals("limitless ajitama") || lower.equals("cast gameplay")
     || lower.equals("ramen qa lab") || lower.equals("back") || lower.equals("stop")
     || lower.startsWith("route to") || lower.startsWith("guarded gate")
     || lower.endsWith("gate") || lower.startsWith("player ")
     || lower.startsWith("reading voice") || lower.startsWith("voice style")
     || lower.startsWith("character voices") || lower.startsWith("ui scale")
     || lower.startsWith("render quality") || lower.startsWith("reduced motion")
     || lower.startsWith("passive telemetry")) return "";
  return candidate;
 }
 /** Who character-voices this line, or "" for the narrator. Narrator
  * surfaces (the pause menu and its settings/QA rows) are UI, not a
  * character: they always speak whole in the one reading voice, so a
  * row label is never mistaken for a speaker and stripped. */
 static String characterSpeaker(String text,boolean characterVoicesEnabled,boolean narratorSurface) {
  if(narratorSurface || !characterVoicesEnabled) return "";
  return extractSpeaker(text);
 }
 /** Strip the "Speaker: " prefix when a character voice speaks the line directly. */
 static String stripSpeakerPrefix(String text) {
  String sp=extractSpeaker(text);
  if(sp.isEmpty()) return text==null?"":text;
  int colon=text.indexOf(':');
  return colon>=0?text.substring(colon+1).trim():text;
 }
 /** Deterministic natural voice slot (0..voiceCount-1) for a named character so
  * different NPCs, chefs, and bosses each speak with their own consistent voice. */
 static int characterVoiceSlot(String speaker,int voiceCount) {
  if(speaker==null || speaker.isEmpty() || voiceCount<=1) return 0;
  int h=0x811c9dc5;
  for(int i=0;i<speaker.length();i++) { h^=Character.toLowerCase(speaker.charAt(i)); h*=16777619; }
  return Math.floorMod(h,voiceCount);
 }
 /** Subtle natural pitch multiplier per character (stays within human range 0.89..1.08). */
 static float characterPitch(String speaker) {
  if(speaker==null || speaker.isEmpty()) return 1.0f;
  String lower=speaker.toLowerCase(java.util.Locale.ROOT);
  // Angry voice (Boss 2026-12-14): Professor Anselm Crowe's monologue
  // drops pitch hard, scoped to this one speaker only; the global
  // voice and every other character are untouched.
  if(lower.equals("anselm crowe")) return 0.89f;
  // Preacher voice (Boss 2026-12-17): Brother Amos Tally sermons
  // low and carrying, scoped to this one speaker only.
  if(lower.equals("amos tally")) return 0.94f;
  // Conspiracy voice (Boss 2026-12-17): Silas Vane accuses low and
  // certain, scoped to this one speaker only.
  if(lower.equals("silas vane")) return 0.92f;
  // Awestruck voice (Boss 2026-12-17): Vera Lumen praises bright
  // and breathless, scoped to this one speaker only.
  if(lower.equals("vera lumen")) return 1.07f;
  // Cheering voice (Boss 2026-12-17): Marty Vale celebrates loud
  // and bright, scoped to this one speaker only.
  if(lower.equals("marty vale")) return 1.06f;
  // Reckoning voice (Boss 2026-12-17): Walter Pruitt counts the
  // cost low and dry, scoped to this one speaker only.
  if(lower.equals("walter pruitt")) return 0.95f;
  // Tallying voice (Boss 2026-12-17): Odell Fenn counts dry and
  // certain, scoped to this one speaker only.
  if(lower.equals("odell fenn")) return 0.98f;
  // Revolutionary voice (Boss 2026-12-17): Marisol Vega declares
  // bright and carrying, scoped to this one speaker only.
  if(lower.equals("marisol vega")) return 1.08f;
  // Deeper, resonant timbre for heavy bosses and titans.
  if(lower.contains("titan") || lower.contains("emperor") || lower.contains("warden")
     || lower.contains("rooster") || lower.contains("susano") || lower.contains("conductor")) return 0.90f;
  // Warm, clear coaching timbre for the Field Manual coach.
  if(lower.equals("coach")) return 0.98f;
  // Slightly brighter timbre for upbeat/energetic characters.
  if(lower.contains("chick") || lower.contains("bantam") || lower.contains("june")
     || lower.contains("mara") || lower.contains("mei") || lower.contains("elena")) return 1.05f;
  int h=characterVoiceSlot(speaker,5);
  float[] offsets={0.93f,0.97f,1.00f,1.03f,1.06f};
  return offsets[h];
 }
 /** Subtle natural cadence multiplier per character (0.96..1.05). */
 static float characterRate(String speaker) {
  if(speaker==null || speaker.isEmpty()) return 1.0f;
  // Angry voice: Crowe rants fast as well as low (see characterPitch).
  if(speaker.equalsIgnoreCase("anselm crowe")) return 1.14f;
  // Preacher cadence: Tally builds, he does not rant (see characterPitch).
  if(speaker.equalsIgnoreCase("amos tally")) return 1.08f;
  // Conspiracy cadence: Vane presses his case faster than Tally
  // preaches, slower than Crowe rants (see characterPitch).
  if(speaker.equalsIgnoreCase("silas vane")) return 1.11f;
  // Awestruck cadence: Lumen rushes her wonder (see characterPitch).
  if(speaker.equalsIgnoreCase("vera lumen")) return 1.12f;
  // Cheering cadence: Vale talks fast, word on the street
  // (see characterPitch).
  if(speaker.equalsIgnoreCase("marty vale")) return 1.13f;
  // Reckoning cadence: Pruitt measures his words (see
  // characterPitch).
  if(speaker.equalsIgnoreCase("walter pruitt")) return 1.04f;
  // Tallying cadence: Fenn counts steady (see characterPitch).
  if(speaker.equalsIgnoreCase("odell fenn")) return 1.04f;
  // Revolutionary cadence: Vega builds to the demand, she does
  // not rush it (see characterPitch).
  if(speaker.equalsIgnoreCase("marisol vega")) return 1.10f;
  int h=characterVoiceSlot(speaker,4);
  float[] offsets={0.96f,0.99f,1.02f,1.05f};
  return offsets[h];
 }
 static boolean shouldSpeak(boolean enabled,boolean muted,boolean ready,boolean closed) { return enabled && !muted && ready && !closed; }
 /** The packed native event is "<sequence>\n<stopSequence>\n<text>".
  * Malformed input yields -1 (sequence/stop) or "" (text): the poll
  * ignores a malformed event entirely and keeps its last-seen values. */
 static long parseSequence(String event) { return parseField(event,0); }
 static long parseStop(String event) { return parseField(event,1); }
 static String parseText(String event) {
  if(event==null) return "";
  int first=event.indexOf('\n'); if(first<0) return "";
  int second=event.indexOf('\n',first+1); if(second<0) return "";
  return event.substring(second+1);
 }
 private static long parseField(String event,int field) {
  if(event==null) return -1;
  int first=event.indexOf('\n'); if(first<0) return -1;
  String raw;
  if(field==0) raw=event.substring(0,first);
  else {
   int second=event.indexOf('\n',first+1); if(second<0) return -1;
   raw=event.substring(first+1,second);
  }
  try { long value=Long.parseLong(raw.trim()); return value<0?-1:value; } catch(NumberFormatException ignored) { return -1; }
 }
 /** Shape display text for speech. The caller applies HudText.readable()
  * first (button labels, tone tags, color codes); this step handles
  * what readable leaves behind: selection markers, separators, player
  * references, emoji, and leftover placeholders. Display text is never
  * modified; this shapes a copy for the ear only. */
 static String clean(String text) {
  if(text==null) return "";
  // Button symbols are drawn over their label text; the ear gets the label.
  String out=ButtonGlyphs.plain(text);
  out=out.replaceAll("\\[(SHOUT|EXCITED|WHISPER|LAUGH|THOUGHTFUL|NEUTRAL)\\] ?","");
  out=out.replaceAll(" #[0-9A-Fa-f]{6}","");
  out=out.replaceAll("(?m)^[>\\u203A] ","").replaceAll("(?m)^  ","");
  out=out.replace(" | ",", ").replace("\u00B7",",").replace("\u2014",", ");
  // Batch 3 hardening: arrows and breadcrumb separators read terribly
  // aloud ("greater than"), so routes read as "A to B" and breadcrumbs
  // as pauses. These run after the marker strip, so a line-start "> "
  // is already gone and only mid-line separators remain.
  out=out.replace(" -> "," to ").replace(" > ",", ");
  out=out.replaceAll("\\bP(1[0-2]|[1-9])\\b","Player $1");
  // Unrendered party-address templates never speak raw: the generic
  // placeholder unwrap below would read "{YOU_CAP}" as "YOU_CAP".
  // Rendering is upstream's job and hasUnrenderedPartyToken still
  // flags the leak; speech falls back to neutral words so a missed
  // render stays intelligible instead of speaking template syntax.
  out=out.replace("{YOU_CAP}","You").replace("{YOU}","you")
         .replace("{YOUR}","your").replace("{PARTY_CAP}","The party")
         .replace("{PARTY}","the party").replace("{NAMES}","everyone")
         .replace("{COUNT}","").replace("{COOK}","cook");
  out=out.replaceAll("\\{([^}]*)\\}","$1");
  StringBuilder kept=new StringBuilder(out.length());
  for(int i=0;i<out.length();) {
   int cp=out.codePointAt(i); i+=Character.charCount(cp);
   if(isSpeakable(cp)) kept.appendCodePoint(cp);
  }
  out=kept.toString().replaceAll("[ \\t]+"," ").replaceAll("\\n[ \\t]+","\n").replaceAll("\\n{2,}","\n").trim();
  return out;
 }
 private static boolean isSpeakable(int cp) {
  if(cp=='\n' || cp=='\t') return true;
  if(cp<0x20 || cp==0x7F) return false;
  if(cp>=0x1F000 && cp<=0x1FAFF) return false; // emoji blocks
  if(cp>=0x2600 && cp<=0x27BF) return false; // dingbats and symbols
  if(cp==0xFE0F) return false; // variation selector
  if(cp>=0x2000 && cp<=0x206F && cp!=0x2019 && cp!=0x201C && cp!=0x201D) return false; // general punctuation, except quotes
  return true;
 }
 /** Derive the pause-menu speakable from the composed pause menu text
  * (Batch 3). The display text is the source of truth, as in the
  * native voiceShapeModalText: the speakable is line surgery on what
  * the player sees, never duplicated literals. Line 0 is always the
  * "PAUSE MENU (...)" heading and is skipped; the caller applies
  * clean() afterwards. The menu speaks the SELECTION, not the whole
  * list: re-speaking all nine entries on every move would chatter,
  * and the player learns the list by moving through it. Panels
  * without a cursor speak their heading plus the one summary line
  * (quest progress, the rebind note); the character sheet is pure
  * status and stays visual beyond its heading. The Cast Gameplay
  * explanation speaks with its row, since it is the row's content.
  * Empty input, an unknown panel, or a menu with no selection marker
  * yields "" (silence, never a guess). */
 static String pauseSpeakable(String menu,int panel) {
  if(menu==null || menu.isEmpty()) return "";
  String[] lines=menu.split("\n",-1);
  if(lines.length<2) return "";
  if(panel==0) {
   for(int i=1;i<lines.length;i++) if(lines[i].startsWith("> ")) return lines[i].substring(2).trim();
   return "";
  }
  if(panel==1) return lines[1].trim();
  if(panel==2 || panel==4) return headAndTail(lines);
  if(panel==3) {
   for(int i=1;i<lines.length;i++) {
    if(!lines[i].startsWith(">> ")) continue;
    StringBuilder row=new StringBuilder(lines[i].substring(3).trim());
    // Footnote lines (the Cast Gameplay explanation, appended after
    // all rows) speak with the selected row: collect the indented
    // non-row lines that follow it, skipping the remaining rows.
    for(int j=i+1;j<lines.length;j++) {
     String next=lines[j];
     if(!next.startsWith(" ")) break;
     String trimmed=next.trim();
     if(trimmed.isEmpty()) continue;
     if(next.startsWith("   ") && next.indexOf(": ",3)>0) continue; // another settings row, not a footnote
     row.append('\n').append(trimmed);
    }
    return row.toString();
   }
   return "";
  }
  if(panel==5) {
   // RAMEN QA LAB (P5): like panel 3, the selected ">> " row plus
   // its footnote lines (the check's note and its last summary).
   // Row lines are skipped by exact name match, not by the panel-3
   // ": " heuristic: summaries contain ": " and must still speak.
   for(int i=1;i<lines.length;i++) {
    if(!lines[i].startsWith(">> ")) continue;
    StringBuilder row=new StringBuilder(lines[i].substring(3).trim());
    for(int j=i+1;j<lines.length;j++) {
     String next=lines[j];
     if(!next.startsWith(" ")) break;
     String trimmed=next.trim();
     if(trimmed.isEmpty() || isQaLabRow(trimmed)) continue;
     row.append('\n').append(trimmed);
    }
    return row.toString();
   }
   return "";
  }
  return "";
 }
 /** Rejects unrendered party-address template tokens ({YOU}, {YOU_CAP},
  * {YOUR}, {PARTY}, {PARTY_CAP}, {NAMES}, {COUNT}, {COOK}) so TTS never
  * speaks raw template syntax. */
 static boolean hasUnrenderedPartyToken(String text) {
  if(text==null || text.indexOf('{')<0) return false;
  return text.contains("{YOU}") || text.contains("{YOU_CAP}") || text.contains("{YOUR}")
      || text.contains("{PARTY}") || text.contains("{PARTY_CAP}") || text.contains("{NAMES}")
      || text.contains("{COUNT}") || text.contains("{COOK}");
 }
 private static boolean isQaLabRow(String trimmed) {
  for(String name:QaLabPolicy.NAMES) if(trimmed.startsWith(name+": ")) return true;
  return trimmed.startsWith("Back: ") || trimmed.startsWith("STOP: ");
 }
 /** First content line plus the last non-empty line (the quest summary
  * or the rebind note); a lone heading speaks alone. */
 private static String headAndTail(String[] lines) {
  String head=lines[1].trim();
  String tail="";
  for(int i=lines.length-1;i>1;i--) if(!lines[i].trim().isEmpty()) { tail=lines[i].trim(); break; }
  return tail.isEmpty() || tail.equals(head)?head:head+"\n"+tail;
 }
}
