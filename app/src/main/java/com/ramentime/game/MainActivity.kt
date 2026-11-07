package com.ramentime.game

import android.app.Activity
import android.os.Bundle
import android.opengl.GLSurfaceView
import android.opengl.GLES30
import android.view.MotionEvent
import android.view.InputDevice
import android.view.KeyEvent
import android.widget.FrameLayout
import android.widget.TextView
import javax.microedition.khronos.opengles.GL10
import javax.microedition.khronos.egl.EGLConfig

class MainActivity : Activity() {
 private lateinit var view: GLSurfaceView
 private lateinit var status: TextView
 @Volatile private var mx=0f
 @Volatile private var mz=0f
 @Volatile private var fire=false
 private var last=0L
 private var accumulator=0.0
 private var frames=0
 external fun initialize(): Boolean
 external fun resize(w:Int,h:Int)
 external fun frame(x:Float,z:Float,fire:Boolean,steps:Int): Int
 override fun onCreate(savedInstanceState: Bundle?) {
  super.onCreate(savedInstanceState)
  status=TextView(this).apply { text="RAMEN TIME\nInitializing native engine…"; setTextColor(-1); textSize=16f; setPadding(24,24,24,24); setBackgroundColor(0x99000000.toInt()) }
  view=GLSurfaceView(this).apply {
   setEGLContextClientVersion(3)
   setRenderer(object: GLSurfaceView.Renderer {
    override fun onSurfaceCreated(gl:GL10?, config:EGLConfig?) {
     check(initialize()) { "Native renderer initialization failed" }
     val renderer=GLES30.glGetString(GLES30.GL_RENDERER)
     last=0; accumulator=0.0
     runOnUiThread { status.text="RAMEN TIME\nENGINE INITIALIZATION SUCCESSFUL\nPlatform: Android\nArchitecture: ${android.os.Build.SUPPORTED_ABIS.first()}\nRenderer: OpenGL ES 3 — $renderer\nInput Devices: ${controllerCount()}\nLeft half: drag to move • Right half: throw\nEgg supply: marked pad • Face target to aim" }
    }
    override fun onSurfaceChanged(gl:GL10?,w:Int,h:Int) { resize(w,h) }
    override fun onDrawFrame(gl:GL10?) {
     val now=System.nanoTime()
     if(last!=0L) accumulator+=((now-last)/1e9).coerceAtMost(.1)
     last=now
     val steps=(accumulator*60).toInt().coerceAtMost(6)
     accumulator-=steps/60.0
     val shot=fire && steps>0
     if(shot) fire=false
     val state=frame(mx,mz,shot,steps)
     if(++frames%30==0) runOnUiThread { title="Ramen Time — Eggs: ${state/1000} Target HP: ${state%1000}" }
    }
   })
  }
  val layout=FrameLayout(this)
  layout.addView(view)
  layout.addView(status,FrameLayout.LayoutParams(-1,-2))
  setContentView(layout)
  view.setOnTouchListener { _,e ->
   if(e.actionMasked==MotionEvent.ACTION_UP || e.actionMasked==MotionEvent.ACTION_CANCEL) { mx=0f; mz=0f }
   else if(e.x<view.width/2) { mx=((e.x/view.width-.25f)*6).coerceIn(-1f,1f); mz=((e.y/view.height-.65f)*4).coerceIn(-1f,1f) }
   else if(e.actionMasked==MotionEvent.ACTION_DOWN) fire=true
   true
  }
 }
 private fun controllerCount()=InputDevice.getDeviceIds().count { id -> InputDevice.getDevice(id)?.let { it.sources and InputDevice.SOURCE_GAMEPAD == InputDevice.SOURCE_GAMEPAD || it.sources and InputDevice.SOURCE_JOYSTICK == InputDevice.SOURCE_JOYSTICK } ?: false }
 override fun onGenericMotionEvent(e:MotionEvent):Boolean {
  if(e.isFromSource(InputDevice.SOURCE_JOYSTICK)) {
   fun axis(a:Int):Float { val v=e.getAxisValue(a); return if(kotlin.math.abs(v)<.2f) 0f else v }
   mx=axis(MotionEvent.AXIS_X); mz=axis(MotionEvent.AXIS_Y); return true
  }
  return super.onGenericMotionEvent(e)
 }
 override fun onKeyDown(keyCode:Int,event:KeyEvent):Boolean {
  if(keyCode==KeyEvent.KEYCODE_BUTTON_A) { if(event.repeatCount==0) fire=true; return true }; return super.onKeyDown(keyCode,event)
 }
 override fun onPause() { mx=0f; mz=0f; fire=false; view.onPause(); super.onPause() }
 override fun onResume() { super.onResume(); last=0; view.onResume() }
 companion object { init { System.loadLibrary("ramentime") } }
}
