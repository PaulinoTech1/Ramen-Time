package com.ramentime.game.controllers;

/** Pad-family button naming (controller depth audit, 2026-12-09).
 * Prompts named every pad with PlayStation shapes: an Xbox player was
 * told to press Square and Circle, buttons that do not exist on their
 * pad, and Confirm read "X" where their bottom button is A. Android
 * keycodes are positional (BUTTON_A is always the bottom face button),
 * so the printed label is a function of the pad family, resolved from
 * the USB vendor id. Sony keeps the shipped naming exactly. Nintendo
 * Pro labels sit swapped against the position codes. Unknown vendors
 * get Android letter naming, never PlayStation shapes. Android-free:
 * keycode values mirror KeyEvent, like PromptLabels. */
public final class PadLabels {
 public enum Family { SONY,XBOX,NINTENDO,GENERIC }
 public static final int VENDOR_SONY=0x054C,VENDOR_MICROSOFT=0x045E,VENDOR_NINTENDO=0x057E;
 private static final int A=96,B=97,X=99,Y=100,L1=102,R1=103,L2=104,R2=105,THUMBL=106,THUMBR=107,START=108,SELECT=109,MODE=110;
 private PadLabels() {}
 public static Family family(int vendorId) {
  switch(vendorId) {
   case VENDOR_SONY: return Family.SONY;
   case VENDOR_MICROSOFT: return Family.XBOX;
   case VENDOR_NINTENDO: return Family.NINTENDO;
   default: return Family.GENERIC;
  }
 }
 /** Inline glyphs for Sony face buttons in on-screen instructions. */
 public static String visualLabel(Family family,int keyCode) {
  if(family==Family.SONY) {
   switch(keyCode) {
    case A: return "✕";
    case B: return "◯";
    case X: return "□";
    case Y: return "△";
    default: break;
   }
  }
  return label(family,keyCode);
 }
 /** The printed label for a positional gamepad keycode on this family.
  * Unknown keycodes get a neutral "Button <code>" name, never empty. */
 public static String label(Family family,int keyCode) {
  if(family==null) family=Family.GENERIC;
  switch(family) {
   case SONY:
    switch(keyCode) {
     case A: return "X"; case B: return "Circle"; case X: return "Square"; case Y: return "Triangle";
     case L1: return "L1"; case R1: return "R1"; case L2: return "L2"; case R2: return "R2";
     case THUMBL: return "L3"; case THUMBR: return "R3"; case START: return "Options"; case SELECT: return "Create"; case MODE: return "PS";
     default: break;
    }
    break;
   case XBOX:
    switch(keyCode) {
     case A: return "A"; case B: return "B"; case X: return "X"; case Y: return "Y";
     case L1: return "LB"; case R1: return "RB"; case L2: return "LT"; case R2: return "RT";
     case THUMBL: return "L3"; case THUMBR: return "R3"; case START: return "Menu"; case SELECT: return "View"; case MODE: return "Xbox";
     default: break;
    }
    break;
   case NINTENDO:
    switch(keyCode) {
     case A: return "B"; case B: return "A"; case X: return "Y"; case Y: return "X";
     case L1: return "L"; case R1: return "R"; case L2: return "ZL"; case R2: return "ZR";
     case THUMBL: return "L3"; case THUMBR: return "R3"; case START: return "+"; case SELECT: return "-"; case MODE: return "Home";
     default: break;
    }
    break;
   default:
    switch(keyCode) {
     case A: return "A"; case B: return "B"; case X: return "X"; case Y: return "Y";
     case L1: return "LB"; case R1: return "RB"; case L2: return "LT"; case R2: return "RT";
     case THUMBL: return "L3"; case THUMBR: return "R3"; case START: return "Start"; case SELECT: return "Select"; case MODE: return "Mode";
     default: break;
    }
    break;
  }
  if(keyCode>=188 && keyCode<=203) return "Button "+(keyCode-187); // BUTTON_1..BUTTON_16
  return "Button "+keyCode;
 }
}
