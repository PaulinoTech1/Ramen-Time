package com.ramentime.game.controllers;
import android.content.Context;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.content.res.ColorStateList;
import android.text.*;
import android.text.style.*;
import android.view.View;
import android.widget.*;
import java.util.regex.*;
/** Native game card: hierarchy, a boss bar and individual party readouts. */
final class GameHudView extends LinearLayout {
 private final TextView title,body,bossStatus;
 private final LinearLayout counterBar;
 private final TextView counterHint;
 void counterControls(boolean shown,String hint) { counterBar.setVisibility(shown?VISIBLE:GONE); if(!counterHint.getText().toString().equals(hint))counterHint.setText(hint); counterHint.setVisibility(shown?VISIBLE:GONE); }
 static final int MAP_PREVIOUS=5,MAP_NEXT=6,MAP_OBJECTIVE=7,MAP_CLOSE=8;
 static final int JOURNAL_PREVIOUS=9,JOURNAL_NEXT=10,JOURNAL_SELECT=11,JOURNAL_MAP=12,JOURNAL_BACK=13;
 static final int PAUSE_PREVIOUS=14,PAUSE_SELECT=15,PAUSE_NEXT=16,PAUSE_BACK=17;
 private final LinearLayout navigationBar, journalBar, pauseBar;
 private final LinearLayout menuBar;
 private final TextView menuActor;
 private final Button menuBack;
 private java.util.function.IntConsumer menuAction=command->{};
 void menuAction(java.util.function.IntConsumer action) { menuAction=action; }
 void navigationControls(boolean map,boolean journal,boolean pickableQuest,boolean mapQuest) {
  navigationBar.setVisibility(map?VISIBLE:GONE);
  journalBar.setVisibility(journal?VISIBLE:GONE);
  enable(journalBar.getChildAt(3),mapQuest);
  enable(journalBar.getChildAt(1),pickableQuest);
 }
 // A tinted glass button keeps its look when disabled, so a disabled
 // journal action read as a broken button (emulator touch pass
 // 2026-12-09: Show on map on the campaign errand). Dim it as well.
 private static void enable(View button,boolean enabled) {
  button.setEnabled(enabled);
  button.setAlpha(enabled?1f:0.4f);
 }
 void pauseControls(boolean shown) { pauseBar.setVisibility(shown?VISIBLE:GONE); }
 void menuControls(boolean shown,boolean back,String actor) { menuBar.setVisibility(shown?VISIBLE:GONE); if(!menuActor.getText().toString().equals(actor))menuActor.setText(actor); menuActor.setVisibility(shown?VISIBLE:GONE); menuBack.setVisibility(back?VISIBLE:GONE); }
 private final ProgressBar bossBar;
 private static final Pattern BOSS_HEALTH=Pattern.compile("(?:PHASE (I{1,3}) )?HP (\\d+)");
 private static final Pattern PARTY_STATS=Pattern.compile("^(P(1[0-2]|[1-9]) .*?) \\| HP (\\d+) \\| Eggs (\\d+)(.*)$");
 private static final Pattern SECTION_HEADING=Pattern.compile("(?m)^(Cook|Menu|Kuru Kuru Ramen)$");
 private static final Pattern QUEST_LINE=Pattern.compile("(?m)^Quest: .+$");
 private static final Pattern MENU_SELECTION=Pattern.compile("(?m)^› .+$");
 private static final Pattern COMBAT_PROMPT=Pattern.compile("(?m)^.*(?:DODGE!|DODGE LEFT!|DODGE RIGHT!|PRESS CONFIRM!|HOLD, THEN RELEASE!|DODGED!|STRUCK!).*$");
 private final LinearLayout party;
 private final Button pauseControl;
 private CharSequence source="";
 private String prevStyled=""; // previous styled body text: the reveal targets the cursor segment on the line that changed (F3 multiplayer panels)
 private int selectionStart=-1; // char offset of the selected menu row in the body text, recorded by setText (-1: no selection styled); revealSelection scrolls it into view.
 private int selectionEnd=-1; // char offset just past the selected row's last character, recorded by setText (N-1: the reveal span runs to the row's last visual line, so a wrapped row reveals whole).
 // A18: the action->label function GameActivity supplies (buttonLabel
 // over the global profile). Null until set: lines then render with
 // the default labels, exactly as before.
 private java.util.function.Function<String,String> labelFn;
 void controlLabels(java.util.function.Function<String,String> labels) { labelFn=labels; }
 private String render(String line) { return labelFn==null?HudText.readable(line):HudText.readable(line,labelFn); }
 private final TextView damageLabel;
 private long damageUntil;
 void damage(int mask,boolean reducedMotion) {
  // Reduced motion does not suppress this label: it is static text naming who was hit, not motion, and removing it would remove the hit confirmation itself (fight readability pass 2).
  StringBuilder names=new StringBuilder(); for(int i=0;i<12;i++) if((mask&(1<<i))!=0) { if(names.length()>0) names.append(" / "); names.append("P").append(i+1); }
  damageLabel.setText(names+" hit!"); damageLabel.setVisibility(VISIBLE); damageUntil=android.os.SystemClock.uptimeMillis()+350;
  postDelayed(()->{ if(android.os.SystemClock.uptimeMillis()>=damageUntil) damageLabel.setVisibility(GONE); },360);
 }
 private int maximum=600;
 private float textScale=1;
 private boolean highContrast;
 private GradientDrawable panelDrawable;
 // UI Scale reaches every text surface in the card (accessibility
 // depth 3): title/body/boss/party rows size in setText, the bars,
 // pause control, actor line, counter hint, and damage label size
 // here. Before this only title/body/boss/party-with-stats scaled,
 // so Large left the touch bars at 11sp.
 void setTextSize(float sp) {
  textScale=sp/16f;
  pauseControl.setTextSize(HudText.scaledSp(11f,textScale));
  menuActor.setTextSize(HudText.scaledSp(11f,textScale));
  counterHint.setTextSize(HudText.scaledSp(13f,textScale));
  damageLabel.setTextSize(HudText.scaledSp(14f,textScale));
  scaleBar(menuBar,11f); scaleBar(navigationBar,11f); scaleBar(journalBar,11f); scaleBar(counterBar,12f); scaleBar(pauseBar,11f); // touch depth 3: the pause bar was the one bar UI Scale never reached
  setText(source);
 }
 private void scaleBar(LinearLayout bar,float baseSp) {
  for(int i=0;i<bar.getChildCount();i++) {
   View child=bar.getChildAt(i);
   if(child instanceof TextView) ((TextView)child).setTextSize(HudText.scaledSp(baseSp,textScale));
  }
 }
 // High contrast reaches the whole card (accessibility depth 3): it
 // previously changed only the dialogue background. Idempotent, so
 // the activity can apply it whenever the preference is read.
 void setHighContrast(boolean value) {
  if(highContrast==value && panelDrawable!=null) return;
  highContrast=value;
  if(panelDrawable!=null) panelDrawable.setColor(GlassTextStylePolicy.panelArgb(highContrast));
  tintBar(menuBar); tintBar(navigationBar); tintBar(journalBar); tintBar(counterBar); tintBar(pauseBar);
  pauseControl.setBackgroundTintList(ColorStateList.valueOf(GlassTextStylePolicy.buttonArgb(highContrast)));
  for(int i=0;i<party.getChildCount();i++) party.getChildAt(i).setBackgroundColor(GlassTextStylePolicy.rowArgb(highContrast));
  setText(source);
 }
 private void tintBar(LinearLayout bar) {
  for(int i=0;i<bar.getChildCount();i++) {
   View child=bar.getChildAt(i);
   if(child instanceof Button) ((Button)child).setBackgroundTintList(ColorStateList.valueOf(GlassTextStylePolicy.buttonArgb(highContrast)));
  }
 }
 GameHudView(Context context) {
  super(context); setOrientation(VERTICAL); setPadding(dp(14),dp(10),dp(14),dp(12));
  GradientDrawable panel=new GradientDrawable(); panelDrawable=panel; panel.setColor(GlassTextStylePolicy.PANEL_ARGB); panel.setCornerRadius(dp(GlassTextStylePolicy.PANEL_CORNER_DP)); panel.setStroke(dp(GlassTextStylePolicy.PANEL_STROKE_DP),GlassTextStylePolicy.PANEL_STROKE_ARGB); setBackground(panel); setElevation(dp(GlassTextStylePolicy.PANEL_ELEVATION_DP));
  LinearLayout heading=new LinearLayout(context); heading.setGravity(android.view.Gravity.CENTER_VERTICAL); addView(heading);
  title=label(18,GlassTextStylePolicy.GOLD_ARGB); title.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL)); heading.addView(title,new LinearLayout.LayoutParams(0,-2,1));
  pauseControl=new Button(context); pauseControl.setAllCaps(false); pauseControl.setTextSize(11); pauseControl.setFocusable(false); pauseControl.setMinWidth(0); pauseControl.setMinimumWidth(0); glassButton(pauseControl); heading.addView(pauseControl,new LinearLayout.LayoutParams(dp(76),dp(48)));
  bossStatus=label(11,GlassTextStylePolicy.MUTED_ARGB); addView(bossStatus);
  bossBar=new ProgressBar(context,null,android.R.attr.progressBarStyleHorizontal); bossBar.setProgressTintList(ColorStateList.valueOf(0xffeaa04c)); bossBar.setProgressBackgroundTintList(ColorStateList.valueOf(GlassTextStylePolicy.BAR_TRACK_ARGB));
  LayoutParams bar=new LayoutParams(-1,dp(7)); bar.topMargin=dp(5); bar.bottomMargin=dp(9); addView(bossBar,bar);
  body=label(14,GlassTextStylePolicy.CREAM_ARGB); body.setLineSpacing(dp(3),1.1f); addView(body);
  damageLabel=label(14,GlassTextStylePolicy.DAMAGE_ARGB); damageLabel.setTypeface(Typeface.DEFAULT_BOLD); damageLabel.setVisibility(GONE); addView(damageLabel);
  party=new LinearLayout(context); party.setOrientation(VERTICAL); LayoutParams players=new LayoutParams(-1,-2); players.topMargin=dp(8); addView(party,players);
  menuActor=label(11,GlassTextStylePolicy.CREAM_ARGB); menuActor.setVisibility(GONE); addView(menuActor);
  menuBar=new LinearLayout(context); menuBar.setVisibility(GONE); addView(menuBar);
  String[] labels={"Up","Select","Down","Back to counter"}; int[] commands={-1,0,1,2};
  Button back=null;
  for(int i=0;i<labels.length;i++) { final int command=commands[i]; Button button=new Button(context); button.setText(labels[i]); button.setAllCaps(false); button.setTextSize(11); button.setFocusable(false); button.setMinWidth(0); button.setMinimumWidth(0); button.setPadding(dp(3),0,dp(3),0); glassButton(button); button.setOnClickListener(v->menuAction.accept(command)); menuBar.addView(button,new LayoutParams(0,dp(48),1)); if(command==2) back=button; }
  counterHint=label(13,GlassTextStylePolicy.GOLD_ARGB); counterHint.setVisibility(GONE); addView(counterHint);
  counterBar=new LinearLayout(context); counterBar.setVisibility(GONE); addView(counterBar);
  String[] shortcuts={"Choose food","Fight option"};
  for(int i=0;i<2;i++) { final int command=i+3; Button button=new Button(context); button.setText(shortcuts[i]); button.setAllCaps(false); button.setTextSize(12); button.setFocusable(false); glassButton(button); button.setOnClickListener(v->menuAction.accept(command)); counterBar.addView(button,new LayoutParams(0,dp(48),1)); }
  removeView(counterHint); removeView(counterBar); addView(counterHint,1); addView(counterBar,2);
  menuBack=back;
  removeView(menuActor); removeView(menuBar); addView(menuActor,1); addView(menuBar,2);
  navigationBar=buildNavigationBar(new String[]{"Previous","Next","Guided route","Close"},
      new int[]{MAP_PREVIOUS,MAP_NEXT,MAP_OBJECTIVE,MAP_CLOSE});
  journalBar=buildNavigationBar(new String[]{"Up","Set / clear","Down","Show on map","Back"},
      new int[]{JOURNAL_PREVIOUS,JOURNAL_SELECT,JOURNAL_NEXT,JOURNAL_MAP,JOURNAL_BACK});
  pauseBar=buildNavigationBar(new String[]{"Up","Select","Down","Back"},
      new int[]{PAUSE_PREVIOUS,PAUSE_SELECT,PAUSE_NEXT,PAUSE_BACK});
  addView(navigationBar,1);
  addView(journalBar,2);
  addView(pauseBar,3);
  setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
 }
 /** Remediation (51998551 partial Sheet 4): hidden HUD text is fully hidden, accessibility included. While the text toggle hides the panel, the whole HUD subtree leaves the accessibility tree so no hidden text node is published; showing the text restores normal accessibility importance. */
 void setAccessibilityHidden(boolean hidden) { setImportantForAccessibility(hidden?View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS:View.IMPORTANT_FOR_ACCESSIBILITY_YES); }
 private LinearLayout buildNavigationBar(String[] labels,int[] commands) {
  LinearLayout bar=new LinearLayout(getContext());
  bar.setVisibility(GONE);
  for(int i=0;i<labels.length;i++) {
   int command=commands[i];
   Button button=new Button(getContext());
   button.setText(labels[i]);
   button.setAllCaps(false);
   button.setTextSize(11);
   button.setMinWidth(0);
   button.setMinimumWidth(0);
   button.setPadding(dp(2),0,dp(2),0);
   glassButton(button);
   button.setOnClickListener(v->menuAction.accept(command));
   bar.addView(button,new LayoutParams(0,dp(48),1));
  }
  return bar;
 }
 private int dp(int value) { return Math.round(value*getResources().getDisplayMetrics().density); }
 private void glassButton(Button button) { button.setTextColor(GlassTextStylePolicy.CREAM_ARGB); button.setBackgroundTintList(ColorStateList.valueOf(GlassTextStylePolicy.BUTTON_ARGB)); button.setElevation(dp(GlassTextStylePolicy.BUTTON_ELEVATION_DP)); }
 private TextView label(int sp,int color) { TextView v=new TextView(getContext()); v.setTextSize(sp); v.setTextColor(color); v.setFontFeatureSettings("tnum"); return v; }
 void bossMaximum(int value) { maximum=Math.max(1,value); }
 void pauseAction(Runnable action) { pauseControl.setOnClickListener(v->action.run()); }
 /** The card's touch Pause/Resume button; hidden while a controller drives P1 (MenuControls.touchChromeShown). */
 void pauseButton(boolean shown) { int v=shown?VISIBLE:GONE; if(pauseControl.getVisibility()!=v) pauseControl.setVisibility(v); }
 CharSequence getText() { return source; }
 private static boolean hasGlyphSpans(CharSequence text) { return text instanceof Spanned && ((Spanned)text).getSpans(0,text.length(),ButtonGlyphSpan.class).length>0; }
 private android.view.ViewTreeObserver.OnGlobalLayoutListener revealListener;
 /** Cancels a pending reveal (N-3): the caller calls this when the scroll was just reset to the top, so a listener registered by an earlier frame cannot fire after the reset and scroll the freshly opened panel back down to its selection. */
 void cancelReveal() {
  if(revealListener!=null) { body.getViewTreeObserver().removeOnGlobalLayoutListener(revealListener); revealListener=null; }
 }
 /** Scrolls the selected menu row into view inside the given ScrollView (pause menus only: the caller gates on paused and on no-reset, PauseScrollPolicy.shouldReveal). The row is the selection span recorded by setText, so the scrolled row is exactly the styled one; the offset follows PauseScrollPolicy (minimal movement, clamped). A one-shot layout listener waits for the post-setText layout pass: reading the layout synchronously here would see stale line positions from the previous text. The scroll is immediate, never animated, so a fast D-pad repeat never lags behind a trailing animation. */
 boolean hasSelection() { return selectionStart>=0; }
 void revealSelection(android.widget.ScrollView scroll) {
  if(selectionStart<0) return;
  if(revealListener!=null) body.getViewTreeObserver().removeOnGlobalLayoutListener(revealListener);
  revealListener=()->{
   body.getViewTreeObserver().removeOnGlobalLayoutListener(revealListener); revealListener=null;
   android.text.Layout layout=body.getLayout();
   if(layout==null || selectionStart<0 || selectionStart>=body.length()) return;
   // N-1: the span covers the whole selected row, first visual line to last (a wrapped row at Large UI scale spans several lines); the old code used the first line for both ends, so only the first wrapped line ever came into view.
   int[] lines=PauseScrollPolicy.selectedRowLines(layout::getLineForOffset,selectionStart,selectionEnd);
   int top=body.getTop()+layout.getLineTop(lines[0]),bottom=body.getTop()+layout.getLineBottom(lines[1]);
   int viewport=scroll.getHeight()-scroll.getPaddingTop()-scroll.getPaddingBottom();
   int target=PauseScrollPolicy.revealScrollY(top,bottom,viewport,scroll.getScrollY(),getHeight());
   if(target!=scroll.getScrollY()) scroll.scrollTo(0,target);
  };
  body.getViewTreeObserver().addOnGlobalLayoutListener(revealListener);
 }
 void setText(CharSequence value) {
  source=value==null?"":value; String raw=source.toString();
  title.setText(HudText.title(raw));
  pauseControl.setText(raw.startsWith("Paused")?"Resume":"Pause");
  Matcher health=BOSS_HEALTH.matcher(raw.split("\n",2)[0]);
  boolean combat=health.find(); bossBar.setVisibility(combat?VISIBLE:GONE); bossStatus.setVisibility(combat?VISIBLE:GONE);
  title.setTextSize(HudText.scaledSp(combat?14f:18f,textScale)); body.setTextSize(HudText.scaledSp(combat?13f:14f,textScale)); bossStatus.setTextSize(HudText.scaledSp(combat?10f:11f,textScale));
  setPadding(dp(combat?10:14),dp(combat?5:10),dp(combat?10:14),dp(combat?6:12));
  LinearLayout.LayoutParams pauseSize=(LinearLayout.LayoutParams)pauseControl.getLayoutParams();
  // Feel Alive A35: the pause target is 48dp tall in both modes (it was
  // 42dp, 32dp in combat). Widths stay mode-specific (76/64dp).
  int pauseHeight=dp(48),pauseWidth=dp(combat?64:76);
  if(pauseSize.height!=pauseHeight || pauseSize.width!=pauseWidth) { pauseSize.height=pauseHeight; pauseSize.width=pauseWidth; pauseControl.setLayoutParams(pauseSize); }
  pauseControl.setMinHeight(0); pauseControl.setMinimumHeight(0); pauseControl.setPadding(dp(4),0,dp(4),0);
  LinearLayout.LayoutParams barSize=(LinearLayout.LayoutParams)bossBar.getLayoutParams();
  barSize.height=dp(combat?4:7); barSize.topMargin=dp(combat?2:5); barSize.bottomMargin=dp(combat?4:9); bossBar.setLayoutParams(barSize);
  if(combat) { int hp=Integer.parseInt(health.group(2)); bossStatus.setText(FightHudPolicy.bossStatusText(health.group(1),hp,maximum)); bossBar.setMax(maximum); bossBar.setProgress(hp); }
  StringBuilder content=new StringBuilder();
  String[] lines=raw.split("\n");
  // Count-aware layout (Phase F, spec section 17): more than four
  // party rows switch to compact sizing (single-line rows, tighter
  // padding and text) so twelve readouts fit without crowding the
  // scene. Fight-text fix: combat rows are compact at every count,
  // so a four-player fight pays the same row height as a twelve-
  // player one. Rows keep the P-number + name identifier, never color
  // alone (spec section 16).
  int partyCount=0; for(int i=1;i<lines.length;i++) if(HudText.partyLine(lines[i])) partyCount++;
  boolean crowded=FightHudPolicy.compactRows(combat,partyCount);
  int partyRow=0;
  // Text depth 2: a long head line renders in the body (see
  // HudText.headInBody); a title-length head stays title-only.
  for(int i=HudText.headInBody(raw)?0:1;i<lines.length;i++) {
   String line=lines[i];
   if(HudText.partyLine(line)) {
    TextView player=(TextView)party.getChildAt(partyRow++);
    if(player==null) {
     player=label(12,GlassTextStylePolicy.CREAM_ARGB);
     player.setBackgroundColor(GlassTextStylePolicy.ROW_ARGB);
     party.addView(player,new LayoutParams(-1,-2));
    }
    player.setVisibility(VISIBLE);
    int rowPadding=dp(crowded?3:5);
    player.setPadding(dp(8),rowPadding,dp(8),rowPadding);
    LayoutParams slot=(LayoutParams)player.getLayoutParams();
    int rowMargin=dp(crowded?2:3);
    if(slot.topMargin!=rowMargin) {
     slot.topMargin=rowMargin;
     player.setLayoutParams(slot);
    }
    Matcher stats=PARTY_STATS.matcher(line);
    boolean hasStats=stats.matches();
    int color=hasStats && Integer.parseInt(stats.group(3))==0
        ?GlassTextStylePolicy.DOWN_ARGB:GlassTextStylePolicy.CREAM_ARGB;
    if(player.getCurrentTextColor()!=color) player.setTextColor(color);
    player.setBackgroundColor(GlassTextStylePolicy.rowArgb(highContrast));
    player.setTextSize(HudText.scaledSp(hasStats&&(combat||crowded)?11f:12f,textScale));
    String row=hasStats
        ?stats.group(1)+(combat||crowded?"   \u00b7   ":"\n")+stats.group(3)+" HP   \u00b7   "+stats.group(4)+" eggs"+render(stats.group(5))
        :render(line);
    if(!android.text.TextUtils.equals(player.getText().toString(),ButtonGlyphs.plain(row)) || ButtonGlyphs.hasMarker(row)!=hasGlyphSpans(player.getText())) player.setText(ButtonGlyphSpan.apply(row));
   } else {
    if(content.length()>0) content.append('\n');
    content.append(render(line));
   }
  }
  for(int i=partyRow;i<party.getChildCount();i++) party.getChildAt(i).setVisibility(GONE);
  selectionStart=-1; selectionEnd=-1;
  // Button symbols (2026-12-14): marked button labels become drawn caps;
  // every offset below is on the plain text, labels included.
  SpannableStringBuilder styled=ButtonGlyphSpan.apply(content.toString().trim());
  int[] cursorSpan=HudText.changedSelectionSpan(prevStyled,styled.toString());
  if(cursorSpan!=null) { selectionStart=cursorSpan[0]; selectionEnd=cursorSpan[1]; }
  prevStyled=styled.toString();
  Matcher quest=QUEST_LINE.matcher(styled);
  while(quest.find()) {
   styled.setSpan(new ForegroundColorSpan(GlassTextStylePolicy.GOLD_ARGB),quest.start(),quest.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new StyleSpan(Typeface.BOLD),quest.start(),quest.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  }
  Matcher section=SECTION_HEADING.matcher(styled);
  while(section.find()) {
   styled.setSpan(new ForegroundColorSpan(GlassTextStylePolicy.GOLD_ARGB),section.start(),section.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new StyleSpan(Typeface.BOLD),section.start(),section.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  }
  Matcher selection=MENU_SELECTION.matcher(styled);
  while(selection.find()) {
   styled.setSpan(new android.text.style.BackgroundColorSpan(GlassTextStylePolicy.selectionArgb(highContrast)),selection.start(),selection.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new ForegroundColorSpan(GlassTextStylePolicy.SELECTION_TEXT_ARGB),selection.start(),selection.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new StyleSpan(Typeface.BOLD),selection.start(),selection.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new RelativeSizeSpan(1.3f),selection.start(),selection.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  }
  // F2 (2026-11-28): inline cursor segments (bare counter, Miss
  // order, Bowl Builder) get the same selection styling as
  // leading-marker rows; the marker glyph plus bold and size carry
  // the cue, never hue alone.
  int[] recordedSpan=selectionStart>=0?new int[]{selectionStart,selectionEnd}:null;
  if(HudText.styleSelectionSpan(styled.toString(),recordedSpan)) {
   styled.setSpan(new android.text.style.BackgroundColorSpan(GlassTextStylePolicy.selectionArgb(highContrast)),selectionStart,selectionEnd,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new ForegroundColorSpan(GlassTextStylePolicy.SELECTION_TEXT_ARGB),selectionStart,selectionEnd,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new StyleSpan(Typeface.BOLD),selectionStart,selectionEnd,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new RelativeSizeSpan(1.3f),selectionStart,selectionEnd,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  }
  Matcher prompt=COMBAT_PROMPT.matcher(styled);
  while(prompt.find()) {
   styled.setSpan(new ForegroundColorSpan(GlassTextStylePolicy.GOLD_ARGB),prompt.start(),prompt.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new RelativeSizeSpan(1.35f),prompt.start(),prompt.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
   styled.setSpan(new StyleSpan(Typeface.BOLD),prompt.start(),prompt.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
  }
  body.setText(styled); body.setVisibility(styled.length()==0?GONE:VISIBLE); party.setVisibility(partyCount==0?GONE:VISIBLE);
 }
}
