package com.ramentime.game.controllers;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** Hex codec checks: the JNI text bridge must round-trip record texts
 * and display names exactly, and reject malformed hex strictly. */
public final class HexTextChecks {
 private static int checks;
 private static void check(boolean ok,String why) { ++checks; if(!ok) throw new AssertionError(why); }
 public static void main(String[] args) {
  check(HexText.encode("Noor").equals("4e6f6f72"),"a display name encodes to lowercase hex");
  check(HexText.encode("").equals(""),"an empty string encodes to empty");
  check(HexText.encode((String)null).equals(""),"a null string encodes to empty");
  check(HexText.encode((byte[])null).equals(""),"null bytes encode to empty");
  check(HexText.encode(new byte[]{0,15,-1}).equals("000fff"),"byte values encode with leading zeros");
  check(Arrays.equals(HexText.decode("4e6f6f72"),"Noor".getBytes(StandardCharsets.UTF_8)),"hex decodes to the original bytes");
  check(Arrays.equals(HexText.decode("4E6F6F72"),"Noor".getBytes(StandardCharsets.UTF_8)),"uppercase hex decodes");
  check(HexText.decode("").length==0,"empty hex decodes to empty bytes");
  check(HexText.decode(null)==null,"null hex decodes to null");
  check(HexText.decode("4e6")==null,"odd-length hex is rejected");
  check(HexText.decode("4g")==null,"a non-hex digit is rejected");
  check(HexText.decode("4e6f6g")==null,"a bad digit late in the string is rejected");
  check(HexText.decodeToString("4e6f6f72").equals("Noor"),"hex decodes to the original string");
  check(HexText.decodeToString("zz")==null,"malformed hex decodes to null, never a partial value");
  String accented="Ram\u00e9n \u732b";
  check(HexText.decodeToString(HexText.encode(accented)).equals(accented),"UTF-8 names round-trip exactly");
  byte[] record={82,84,80,82,79,70,73,76,69,32,49,10,0,-1,127};
  check(Arrays.equals(HexText.decode(HexText.encode(record)),record),"record bytes round-trip exactly, including NUL and high bytes");
  System.out.println("HexText checks="+checks+" PASS");
 }
}
