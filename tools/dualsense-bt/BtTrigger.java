import android.bluetooth.*;
import android.content.*;
import android.os.*;
import java.lang.reflect.*;
import java.util.zip.CRC32;

/**
 * Bench probe, run as the adb shell user:
 *   app_process -cp bt.dex / BtTrigger <force 0..255> [send|set] [R2|L2]
 * Sends a DualSense Bluetooth output report 0x31 with an R2 or L2 continuous
 * resistance effect through the system HID host (BluetoothHidHost).
 */
public final class BtTrigger {
 static void log(String s) { System.out.println(s); }

 static byte[] report(int seq,int force,boolean left) {
  byte[] r=new byte[78];
  r[0]=0x31; r[1]=(byte)((seq&15)<<4); r[2]=0x10; // report id, seq tag, output tag
  int c=3;                                          // common block (USB report without its id)
  r[c]=(byte)(left?0x08:0x04);                      // valid_flag0: left (bit 3) or right (bit 2) trigger effect
  int e=c+(left?21:10);                             // L2 block at common+21, R2 at common+10
  if(force>0) { r[e]=0x01; r[e+1]=0; r[e+2]=(byte)force; } // mode 1 continuous, start 0, force
  CRC32 crc=new CRC32(); crc.update(new byte[]{(byte)0xA2}); crc.update(r,0,74);
  long v=crc.getValue(); for(int i=0;i<4;i++) r[74+i]=(byte)(v>>(8*i));
  return r;
 }
 static String hex(byte[] b) { StringBuilder s=new StringBuilder(); for(byte x:b) s.append(String.format("%02X",x)); return s.toString(); }

 public static void main(String[] a) throws Exception {
  int force=a.length>0?Integer.parseInt(a[0]):200;
  String mode=a.length>1?a[1]:"send";
  boolean left=a.length>2 && a[2].equalsIgnoreCase("L2");
  Looper.prepareMainLooper();
  Class<?> at=Class.forName("android.app.ActivityThread");
  Constructor<?> ctor=at.getDeclaredConstructor(); ctor.setAccessible(true);
  Object thread=ctor.newInstance();
  Field cur=at.getDeclaredField("sCurrentActivityThread"); cur.setAccessible(true); cur.set(null,thread);
  Field sysThread=at.getDeclaredField("mSystemThread"); sysThread.setAccessible(true); sysThread.setBoolean(thread,true);
  Method gsc=at.getDeclaredMethod("getSystemContext"); gsc.setAccessible(true);
  Context sys=(Context)gsc.invoke(thread);
  log("context ok"); try { Method im=at.getDeclaredMethod("initializeMainlineModules"); im.setAccessible(true); im.invoke(null); log("mainline modules initialized"); } catch(Throwable t) { log("initializeMainlineModules failed: "+t); }
  Context ctx=new ContextWrapper(sys) {
   @Override public String getOpPackageName() { return "com.android.shell"; }
   @Override public String getPackageName() { return "com.android.shell"; }
   @Override public AttributionSource getAttributionSource() { return new AttributionSource.Builder(android.os.Process.myUid()).setPackageName("com.android.shell").build(); }
  };
  log("getting adapter"); BluetoothAdapter adapter=ctx.getSystemService(BluetoothManager.class).getAdapter(); if(adapter==null) adapter=BluetoothAdapter.getDefaultAdapter(); log("adapter "+adapter);
  BluetoothDevice pad=null;
  for(BluetoothDevice d:adapter.getBondedDevices()) { String n=d.getName(); if(n!=null && n.contains("DualSense")) pad=d; }
  if(pad==null) { log("NO bonded DualSense"); return; } log("requesting proxy");
  log("pad "+pad.getAddress()+" "+pad.getName());
  final Object[] proxy=new Object[1];
  final BluetoothDevice target=pad;
  adapter.getProfileProxy(ctx,new BluetoothProfile.ServiceListener() {
   public void onServiceConnected(int p,BluetoothProfile prof) {
    try {
     log("HID_HOST proxy "+prof.getClass().getName()+" state="+prof.getConnectionState(target));
     byte[] r=report(1,force,left);
     Method m;
     if(mode.equals("set")) { m=prof.getClass().getMethod("setReport",BluetoothDevice.class,byte.class,String.class); log("setReport -> "+m.invoke(prof,target,(byte)2,hex(r))); }
     else { m=prof.getClass().getMethod("sendData",BluetoothDevice.class,String.class); log("sendData -> "+m.invoke(prof,target,hex(r))); }
    } catch(Throwable t) { log("FAILED "+t+(t.getCause()!=null?" cause "+t.getCause():"")); }
    new Handler(Looper.getMainLooper()).postDelayed(()->{ System.exit(0); },500);
   }
   public void onServiceDisconnected(int p) {}
  },4 /* BluetoothProfile.HID_HOST */);
  new Handler(Looper.getMainLooper()).postDelayed(()->{ log("timeout waiting for proxy"); System.exit(0); },5000);
  Looper.loop();
 }
}
