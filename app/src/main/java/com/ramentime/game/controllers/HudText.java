package com.ramentime.game.controllers;
import java.util.Locale;
/** Presentation only: no game state or authored dialogue changes. */
final class HudText {
 static String title(String text) {
  String first=text.split("\n",2)[0].replace("RAMEN TIME | ","").replaceAll(" HP \\d+","").replaceAll(" - PHASE I{1,3}","");
  if(first.startsWith("PAUSED")) return "Paused";
  if(first.equals(first.toUpperCase(Locale.ROOT))) {
   StringBuilder out=new StringBuilder();
   for(String word:first.toLowerCase(Locale.ROOT).split(" ")) {
    if(out.length()>0) out.append(' ');
    if(!word.isEmpty()) out.append(Character.toUpperCase(word.charAt(0))).append(word.substring(1));
   }
   first=out.toString();
  }
  return first.replace(" - Phase ","  ·  Phase ").replace(" | ","  ·  ");
 }
 static boolean partyLine(String line) { return line.matches("P[1-4] .*\\| HP .*\\| Eggs .*"); }
 static String readable(String line) {
  if(line.startsWith("STEAM LANTERN RAMEN COUNTER")) return "Steam Lantern Ramen\nPay with noodle tickets.";
  if(line.startsWith("COUNTER COOK: ")) return "Cook\n“"+line.substring("COUNTER COOK: ".length())+"”\n";
  if(line.startsWith("MENU: ")) {
   StringBuilder menu=new StringBuilder("Menu\n");
   for(String item:line.substring(6).split("\\|")) {
    java.util.regex.Matcher food=java.util.regex.Pattern.compile("(.+?) (\\d+)t \\+(\\d+)").matcher(item.trim());
    if(food.matches()) menu.append(food.group(1)).append(" — ").append(food.group(2)).append(food.group(2).equals("1")?" ticket":" tickets").append(", +").append(food.group(3)).append(" fullness\n");
    else if(!item.trim().isEmpty()) menu.append(item.trim()).append('\n');
   }
   return menu.toString().trim();
  }
  return line.replaceAll(" #[0-9A-Fa-f]{6}","")
   .replaceAll("\\[(SHOUT|EXCITED|WHISPER|LAUGH|THOUGHTFUL|NEUTRAL)\\] ?","")
   .replace(" | ","  ·  ").replaceAll("^> ?","› ");
 }
 static String combatCue(int stage,int attack) {
  if(stage==5) return "Keep moving. You can hit the chicken in flight.";
  if(stage==0) return "It's closing in. Aim your next throw.";
  if(stage==3) return "Your opening! Land a charged throw.";
  if(stage==6) return "Phase change — watch for the dodge prompt.";
  String[] names={"Ground blast","Flame breath","Electric egg","Dive","Flame teleport","Phoenix scream","Burnt egg","Poison peck","Grab","Charging rush","Golden egg guard","Thunderclap","Scramble","Royal peck","False Phoenix","Floor frenzy","Spiral peck","Ricochet rush","Pinball peck"};
  String[] counters={"Leave the ring or dodge the impact.","Bait the cone, then step aside when it locks.","Step away from the glowing paths.","Move clear of the marked cross.","Get out of the purple ring.","Leave the wide ring or time your dodge.","Dodge the glowing paths. Avoid burning patches.","Dodge the beak. A teammate can help cure poison.","Stay out of reach or dodge the grab.","Step off its path. Bait it into a wall.","Wait for an opening between the golden eggs.","Dodge the first blast, then the wider second pulse.","Move away from the marked crosses.","Don't linger beside the chicken.","Watch the real chicken, not the shadows.","Stay off the next glowing ring.","Move away from the circling beak.","Watch its path after each wall bounce.","Watch the rebound, then dodge the beak."};
  int i=Math.max(0,Math.min(names.length-1,attack));
  return (stage==1?"Get ready: ":"Now: ")+names[i]+"\n"+counters[i];
 }
}
