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
  check(HudText.readable("> Buy Antidote").startsWith("\u203a "),"selected menu option keeps its selection marker");
  check(HudText.title("RAMEN TIME | POLTRIUMPH - PHASE III HP 5").equals("Poltriumph"),"final boss title remains compact");
  check(HudText.readable("CONVERSATION | Mira #AABBCC [WHISPER] hello").equals("CONVERSATION  ·  Mira hello"),"presentation metadata is hidden, dialogue remains");
  check(HudText.readable("Cross/R1: continue.").startsWith("Press X"),"confirmation instruction uses Press X");
  check(HudText.readable("College of the Holy Cross").equals("College of the Holy Cross"),"button wording does not rename places");
  check(HudText.partyLine("P5 Noor | HP 40 | Eggs 3"),"party readout is recognized for slot 5");
  check(HudText.partyLine("P10 Reed | HP 40 | Eggs 3"),"party readout is recognized for slot 10");
  check(HudText.partyLine("P12 Lou | HP 40 | Eggs 3"),"party readout is recognized for slot 12");
  check(!HudText.partyLine("P0 June | HP 40 | Eggs 3"),"slot 0 is not a party readout");
  check(!HudText.partyLine("P13 X | HP 40 | Eggs 3"),"slot 13 is not a party readout");
  System.out.println("HUD text checks="+checks+" PASS");
 }
}
