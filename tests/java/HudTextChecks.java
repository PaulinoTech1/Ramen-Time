package com.ramentime.game.controllers;
/** Run directly on the host; verifies copy contracts without Android mocks. */
public final class HudTextChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  check(HudText.title("RAMEN TIME | PHOENIX FLOWER - PHASE II HP 234\nbody").equals("Phoenix Flower"),"boss title excludes technical status");
  check(HudText.partyLine("P1 June | HP 35 | Eggs 14"),"party readout is recognized");
  check(!HudText.partyLine("Do not feed human ramen to cats."),"dialogue cannot become a party card");
  check(HudText.readable("Do not feed human ramen to cats.").equals("Do not feed human ramen to cats."),"safety wording is preserved");
  check(HudText.readable("MENU: Ajitama 1t +8 | Shoyu Ramen 4t +35 |").equals("Menu\nAjitama — 1 ticket, +8 fullness\nShoyu Ramen — 4 tickets, +35 fullness"),"food prices and fullness are readable without changing values");
  check(HudText.readable("COUNTER COOK: Eat something.").contains("Eat something."),"authored cook dialogue is preserved");
  check(HudText.combatCue(3,6).contains("Your opening"),"recovery advises attacking rather than dodging a finished attack");
  check(HudText.combatCue(6,0).contains("prompt"),"transition explicitly calls attention to the QTE");
  for(int i=0;i<19;i++) {
   String cue=HudText.combatCue(1,i);
   check(cue.contains("\n") && cue.length()<140,"every warning has an attack and a short counter");
  }
  check(HudText.combatCue(1,-1).equals(HudText.combatCue(1,0)),"invalid negative attack is bounded");
  check(HudText.combatCue(1,99).equals(HudText.combatCue(1,18)),"invalid high attack is bounded");
  check(HudText.readable("CONVERSATION | Mira #AABBCC [WHISPER] hello").equals("CONVERSATION  ·  Mira hello"),"presentation metadata is hidden, dialogue remains");
  System.out.println("HUD text checks="+checks+" PASS");
 }
}
