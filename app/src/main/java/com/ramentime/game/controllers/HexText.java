package com.ramentime.game.controllers;

import java.nio.charset.StandardCharsets;

/** Lowercase hex codec for the JNI text bridge (Phase F). Record texts
 * and display names cross the bridge hex-encoded so line-based
 * encodings stay parseable; the C++ side uses hexEncodeBytes /
 * hexDecodeBytes (save_migration.h) and hexEncodeName
 * (character_profiles.h). Decode is strict: odd length or a non-hex
 * digit returns null, never a partial value. Android-free. */
final class HexText {
 private HexText() {}
 static String encode(byte[] bytes) {
  if(bytes==null) return "";
  StringBuilder out=new StringBuilder(bytes.length*2);
  for(byte b:bytes) { out.append(Character.forDigit((b>>4)&0xf,16)); out.append(Character.forDigit(b&0xf,16)); }
  return out.toString();
 }
 static String encode(String text) {
  return text==null?"":encode(text.getBytes(StandardCharsets.UTF_8));
 }
 static byte[] decode(String hex) {
  if(hex==null || (hex.length()%2)!=0) return null;
  byte[] out=new byte[hex.length()/2];
  for(int i=0;i<out.length;i++) {
   int hi=Character.digit(hex.charAt(i*2),16),lo=Character.digit(hex.charAt(i*2+1),16);
   if(hi<0 || lo<0) return null;
   out[i]=(byte)((hi<<4)|lo);
  }
  return out;
 }
 static String decodeToString(String hex) {
  byte[] bytes=decode(hex);
  return bytes==null?null:new String(bytes,StandardCharsets.UTF_8);
 }
}
