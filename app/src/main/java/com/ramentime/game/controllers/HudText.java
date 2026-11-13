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
 static boolean partyLine(String line) { return line.matches("P(1[0-2]|[1-9]) .*\\| HP .*\\| Eggs .*"); }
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
  return line.replace("Cross/R1","Press X / R1").replace("Cross to","Press X to").replace("Cross:","Press X:").replace("Cross or","Press X or").replaceAll(" #[0-9A-Fa-f]{6}","")
   .replaceAll("\\[(SHOUT|EXCITED|WHISPER|LAUGH|THOUGHTFUL|NEUTRAL)\\] ?","")
   .replace(" | ","  ·  ").replaceAll("^> ?","› ");
 }
}
