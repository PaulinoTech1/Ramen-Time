import java.nio.file.*;
import java.util.Arrays;
import java.util.zip.*;
/** AssetManager.openFd requires exact slash paths and ZIP_STORED (method 0). */
class VerifyApkMusic {
 public static void main(String[] args) throws Exception {
  if(args.length!=2) { System.err.println("Usage: java --source 17 VerifyApkMusic.java <apk> <music-dir>"); System.exit(2); }
  try(ZipFile apk=new ZipFile(args[0])) {
   var entries=apk.entries();
   while(entries.hasMoreElements()) if(entries.nextElement().getName().contains("\\")) throw new IllegalStateException("Backslash ZIP path");
   for(String track:new String[]{"hope-battle.ogg","medieval-fair-loop.ogg"}) {
    ZipEntry entry=apk.getEntry("assets/music/"+track);
    if(entry==null || entry.getMethod()!=ZipEntry.STORED) throw new IllegalStateException("Music missing or not ZIP_STORED: "+track);
    try(var input=apk.getInputStream(entry)) {
     if(!Arrays.equals(input.readAllBytes(),Files.readAllBytes(Path.of(args[1],track)))) throw new IllegalStateException("Changed asset: "+track);
    }
   }
  }
  System.out.println("APK music: 2 exact assets, slash paths, ZIP_STORED PASS");
 }
}
