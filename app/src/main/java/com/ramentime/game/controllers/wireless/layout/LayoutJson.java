package com.ramentime.game.controllers.wireless.layout;

import java.util.*;

/** Minimal strict JSON parser + serializer. Android-free, zero dependencies.
 * Exists because the JVM checks run without the Android runtime (org.json is
 * unavailable there) and the layout format must parse identically on the JVM
 * and on device. Strict on purpose: duplicate keys in one object, trailing
 * garbage, trailing commas, single quotes, comments, NaN/Infinity literals,
 * leading-zero numbers, and raw control characters in strings are all
 * rejected. Nesting is capped at 32 levels. Values are plain Java objects:
 * LinkedHashMap (objects, insertion order kept), ArrayList, String, Double,
 * Boolean, null. Numbers always parse to Double; the canonical writer prints
 * integral values without a decimal point. */
public final class LayoutJson {
 private LayoutJson() {}
 public static final int MAX_DEPTH=32;
 /** Parse failure. The message carries the byte offset of the fault. */
 public static final class ParseException extends RuntimeException {
  private static final long serialVersionUID=1L;
  ParseException(String message,int pos) { super(message+" at offset "+pos); }
 }
 private static final class Parser {
  final String text; int pos;
  Parser(String text) { this.text=text; }
  ParseException fail(String message) { return new ParseException(message,pos); }
  void ws() { while(pos<text.length()) { char c=text.charAt(pos); if(c==' '||c=='\t'||c=='\n'||c=='\r') pos++; else break; } }
  Object value(int depth) {
   if(depth>MAX_DEPTH) throw fail("nesting too deep");
   ws();
   if(pos>=text.length()) throw fail("unexpected end of input");
   char c=text.charAt(pos);
   if(c=='{') return object(depth);
   if(c=='[') return array(depth);
   if(c=='"') return string();
   if(c=='t') return literal("true",Boolean.TRUE);
   if(c=='f') return literal("false",Boolean.FALSE);
   if(c=='n') return literal("null",null);
   if(c=='-'||(c>='0'&&c<='9')) return number();
   throw fail("unexpected character '"+c+"'");
  }
  Object literal(String word,Object result) {
   if(!text.startsWith(word,pos)) throw fail("bad literal");
   pos+=word.length();
   return result;
  }
  Map<String,Object> object(int depth) {
   pos++; // {
   Map<String,Object> map=new LinkedHashMap<>();
   ws();
   if(pos<text.length()&&text.charAt(pos)=='}') { pos++; return map; }
   while(true) {
    ws();
    if(pos>=text.length()||text.charAt(pos)!='"') throw fail("expected object key");
    String key=string();
    if(map.containsKey(key)) throw fail("duplicate key \""+key+"\"");
    ws();
    if(pos>=text.length()||text.charAt(pos)!=':') throw fail("expected ':'");
    pos++;
    map.put(key,value(depth+1));
    ws();
    if(pos>=text.length()) throw fail("unterminated object");
    char c=text.charAt(pos++);
    if(c=='}') return map;
    if(c!=',') throw fail("expected ',' or '}'");
   }
  }
  List<Object> array(int depth) {
   pos++; // [
   List<Object> list=new ArrayList<>();
   ws();
   if(pos<text.length()&&text.charAt(pos)==']') { pos++; return list; }
   while(true) {
    list.add(value(depth+1));
    ws();
    if(pos>=text.length()) throw fail("unterminated array");
    char c=text.charAt(pos++);
    if(c==']') return list;
    if(c!=',') throw fail("expected ',' or ']'");
   }
  }
  String string() {
   pos++; // opening quote
   StringBuilder s=new StringBuilder();
   while(true) {
    if(pos>=text.length()) throw fail("unterminated string");
    char c=text.charAt(pos++);
    if(c=='"') return s.toString();
    if(c=='\\') {
     if(pos>=text.length()) throw fail("unterminated escape");
     char e=text.charAt(pos++);
     switch(e) {
      case '"': s.append('"'); break;
      case '\\': s.append('\\'); break;
      case '/': s.append('/'); break;
      case 'b': s.append('\b'); break;
      case 'f': s.append('\f'); break;
      case 'n': s.append('\n'); break;
      case 'r': s.append('\r'); break;
      case 't': s.append('\t'); break;
      case 'u': {
       if(pos+4>text.length()) throw fail("bad unicode escape");
       try { s.append((char)Integer.parseInt(text.substring(pos,pos+4),16)); } catch(NumberFormatException ex) { throw fail("bad unicode escape"); }
       pos+=4; break;
      }
      default: throw fail("bad escape '\\"+e+"'");
     }
    } else if(c<0x20) {
     throw fail("control character in string");
    } else {
     s.append(c);
    }
   }
  }
  Double number() {
   int start=pos;
   if(pos<text.length()&&text.charAt(pos)=='-') pos++;
   if(pos>=text.length()) throw fail("bad number");
   if(text.charAt(pos)=='0') { pos++; }
   else if(text.charAt(pos)>='1'&&text.charAt(pos)<='9') { while(pos<text.length()&&Character.isDigit(text.charAt(pos))) pos++; }
   else throw fail("bad number");
   if(pos<text.length()&&text.charAt(pos)=='.') {
    pos++;
    if(pos>=text.length()||!Character.isDigit(text.charAt(pos))) throw fail("bad number");
    while(pos<text.length()&&Character.isDigit(text.charAt(pos))) pos++;
   }
   if(pos<text.length()&&(text.charAt(pos)=='e'||text.charAt(pos)=='E')) {
    pos++;
    if(pos<text.length()&&(text.charAt(pos)=='+'||text.charAt(pos)=='-')) pos++;
    if(pos>=text.length()||!Character.isDigit(text.charAt(pos))) throw fail("bad number");
    while(pos<text.length()&&Character.isDigit(text.charAt(pos))) pos++;
   }
   double v;
   try { v=Double.parseDouble(text.substring(start,pos)); } catch(NumberFormatException ex) { throw fail("bad number"); }
   if(!Double.isFinite(v)) throw fail("non-finite number");
   return v;
  }
 }
 /** Parse a JSON document. Throws ParseException on any malformation. */
 public static Object parse(String text) {
  if(text==null) throw new ParseException("null input",0);
  Parser p=new Parser(text);
  Object v=p.value(0);
  p.ws();
  if(p.pos<text.length()) throw p.fail("trailing data");
  return v;
 }
 /** Canonical number form: integral values print without a decimal point,
  * everything else uses Double.toString (shortest round-trip). Deterministic:
  * the same double always prints the same text. */
 public static String number(double v) {
  if(v==Math.rint(v)&&Math.abs(v)<1e15) return Long.toString((long)v);
  return Double.toString(v);
 }
 static void escape(String s,StringBuilder out) {
  out.append('"');
  for(int i=0;i<s.length();i++) {
   char c=s.charAt(i);
   switch(c) {
    case '"': out.append("\\\""); break;
    case '\\': out.append("\\\\"); break;
    case '\b': out.append("\\b"); break;
    case '\f': out.append("\\f"); break;
    case '\n': out.append("\\n"); break;
    case '\r': out.append("\\r"); break;
    case '\t': out.append("\\t"); break;
    default:
     if(c<0x20) { out.append(String.format("\\u%04x",(int)c)); }
     else out.append(c);
   }
  }
  out.append('"');
 }
 private static void write(Object v,StringBuilder out,int indent,int depth,boolean pretty) {
  if(v==null) { out.append("null"); return; }
  if(v instanceof Boolean||v instanceof Double) { out.append(v instanceof Double?number((Double)v):v.toString()); return; }
  if(v instanceof String) { escape((String)v,out); return; }
  if(v instanceof Map) {
   Map<?,?> m=(Map<?,?>)v;
   if(m.isEmpty()) { out.append("{}"); return; }
   out.append('{');
   boolean first=true;
   for(Map.Entry<?,?> e:m.entrySet()) {
    if(!first) out.append(',');
    first=false;
    if(pretty) { out.append('\n'); for(int i=0;i<(depth+1)*indent;i++) out.append(' '); }
    escape(String.valueOf(e.getKey()),out);
    out.append(pretty?": ":":");
    write(e.getValue(),out,indent,depth+1,pretty);
   }
   if(pretty) { out.append('\n'); for(int i=0;i<depth*indent;i++) out.append(' '); }
   out.append('}');
   return;
  }
  if(v instanceof List) {
   List<?> list=(List<?>)v;
   if(list.isEmpty()) { out.append("[]"); return; }
   out.append('[');
   boolean first=true;
   for(Object item:list) {
    if(!first) out.append(',');
    first=false;
    if(pretty) { out.append('\n'); for(int i=0;i<(depth+1)*indent;i++) out.append(' '); }
    write(item,out,indent,depth+1,pretty);
   }
   if(pretty) { out.append('\n'); for(int i=0;i<depth*indent;i++) out.append(' '); }
   out.append(']');
   return;
  }
  throw new IllegalArgumentException("unserializable value: "+v.getClass());
 }
 /** Compact serialization. Map order is preserved (LinkedHashMap). */
 public static String stringify(Object v) { StringBuilder out=new StringBuilder(); write(v,out,2,0,false); return out.toString(); }
 /** Pretty serialization with 2-space indent. This is the canonical form
  * used by LayoutFormat.serialize. */
 public static String stringifyPretty(Object v) { StringBuilder out=new StringBuilder(); write(v,out,2,0,true); return out.toString(); }
}
