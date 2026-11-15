package com.ramentime.game.controllers.wireless;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Bitmap;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.List;

/** The RAMEN PARTY panel: an AlertDialog over the lobby showing the
 * party state, the QR code, pending approvals, and connected phones.
 * It polls {@link RamenPartyHost} once a second while visible and
 * stops polling on dismiss. Closing the panel never ends the party;
 * the foreground service keeps the server alive.
 *
 * <p>The panel never starts or stops the service itself: the hosting
 * activity owns the permission request flow and the service intents,
 * so the panel takes callbacks for Start, End, and the settings
 * deep-link. The panel renders the exact diagnostics strings from
 * {@link WirelessDiagnostics}; it invents no wording of its own. */
public final class RamenPartyPanel {
 private final Activity activity;
 private final Runnable onStartParty;
 private final Runnable onEndParty;
 private final Runnable onOpenSettings;
 private final Handler handler = new Handler(Looper.getMainLooper());
 private TextView statusView;
 private TextView urlView;
 private ImageView qrView;
 private LinearLayout approvalsView;
 private LinearLayout sessionsView;
 private Button startStopButton;
 private Button settingsButton;
 private AlertDialog dialog;
 private boolean polling = false;
 private final Runnable poll = new Runnable() {
  @Override public void run() {
   if (!polling) return;
   refresh();
   handler.postDelayed(this, 1000);
  }
 };

 public RamenPartyPanel(Activity activity, Runnable onStartParty,
   Runnable onEndParty, Runnable onOpenSettings) {
  this.activity = activity;
  this.onStartParty = onStartParty;
  this.onEndParty = onEndParty;
  this.onOpenSettings = onOpenSettings;
 }

 public void show() {
  LinearLayout content = new LinearLayout(activity);
  content.setOrientation(LinearLayout.VERTICAL);
  content.setPadding(20, 20, 20, 20);
  content.setBackgroundColor(0xff191b22);
  statusView = text(content, "");
  qrView = new ImageView(activity);
  qrView.setVisibility(View.GONE);
  content.addView(qrView);
  urlView = text(content, "");
  urlView.setVisibility(View.GONE);
  text(content, "Phones scan the code, then wait for your approval. "
   + "A phone with the code alone never joins: you approve every player.");
  approvalsView = section(content, "Waiting for approval");
  sessionsView = section(content, "Connected");
  startStopButton = button(content, "Start Party", () -> {
   if (RamenPartyHost.isRunning()) onEndParty.run();
   else onStartParty.run();
   refresh();
  });
  settingsButton = button(content, "Open app settings", onOpenSettings);
  settingsButton.setVisibility(View.GONE);
  text(content, "Closing this panel leaves the party running. "
   + "End Party stops the server and disconnects every phone.");
  ScrollView scroll = new ScrollView(activity);
  scroll.addView(content);
  dialog = new AlertDialog.Builder(activity)
   .setTitle("Ramen Party")
   .setView(scroll)
   .setNegativeButton("Close", null)
   .create();
  dialog.setOnDismissListener(d -> {
   polling = false;
   handler.removeCallbacks(poll);
  });
  dialog.show();
  polling = true;
  refresh();
  handler.postDelayed(poll, 1000);
 }

 private void refresh() {
  WirelessDiagnostics.Snapshot snap = RamenPartyHost.snapshot();
  StringBuilder status = new StringBuilder();
  switch (snap.state) {
   case RUNNING:
    status.append("Party running on ").append(snap.boundAddress)
     .append(":").append(snap.port)
     .append(". ").append(snap.activeSessions).append(" connected, ")
     .append(snap.pendingApprovals).append(" waiting.");
    break;
   case STARTING:
    status.append("Starting...");
    break;
   case FAILED:
    status.append("Party failed to start.");
    break;
   default:
    status.append("Party is off.");
    break;
  }
  if (snap.problem != null) status.append("\n").append(snap.problem);
  statusView.setText(status.toString());
  boolean running = snap.state == WirelessDiagnostics.ServerState.RUNNING;
  startStopButton.setText(running ? "End Party" : "Start Party");
  settingsButton.setVisibility(
   WirelessDiagnostics.PERMISSION_REQUIRED.equals(snap.problem) ? View.VISIBLE : View.GONE);
  if (running) {
   Bitmap qr = RamenPartyHost.qrBitmap();
   if (qr != null) {
    qrView.setImageBitmap(qr);
    qrView.setVisibility(View.VISIBLE);
   } else {
    qrView.setVisibility(View.GONE);
   }
   String url = RamenPartyHost.joinUrl();
   if (url != null) {
    urlView.setText(url);
    urlView.setVisibility(View.VISIBLE);
   } else {
    urlView.setVisibility(View.GONE);
   }
  } else {
   qrView.setVisibility(View.GONE);
   urlView.setVisibility(View.GONE);
  }
  refreshApprovals();
  refreshSessions(snap);
 }

 private void refreshApprovals() {
  approvalsView.removeAllViews();
  List<WirelessSessionManager.PendingView> pending = RamenPartyHost.pendingApprovals();
  if (pending.isEmpty()) {
   TextView none = new TextView(activity);
   none.setText("Nobody is waiting.");
   none.setTextColor(0xfffff5df);
   none.setTextSize(16);
   approvalsView.addView(none);
   return;
  }
  for (WirelessSessionManager.PendingView p : pending) {
   LinearLayout row = new LinearLayout(activity);
   row.setOrientation(LinearLayout.HORIZONTAL);
   TextView name = new TextView(activity);
   String label = (p.name == null || p.name.isEmpty()) ? "Phone" : p.name;
   name.setText(label + " (" + (p.waitingMs / 1000) + "s)");
   name.setTextColor(0xfffff5df);
   name.setTextSize(16);
   name.setPadding(0, 12, 12, 12);
   LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0,
    LinearLayout.LayoutParams.WRAP_CONTENT, 1f);
   row.addView(name, params);
   final int sessionId = p.sessionId;
   Button approve = smallButton("Approve", () -> {
    RamenPartyHost.approve(sessionId);
    refresh();
   });
   Button reject = smallButton("Reject", () -> {
    RamenPartyHost.reject(sessionId);
    refresh();
   });
   row.addView(approve);
   row.addView(reject);
   approvalsView.addView(row);
  }
 }

 private void refreshSessions(WirelessDiagnostics.Snapshot snap) {
  sessionsView.removeAllViews();
  boolean any = false;
  for (WirelessDiagnostics.ConnectionView c : snap.connections) {
   if (!"ACTIVE".equals(c.state) && !"DISCONNECTED".equals(c.state)) continue;
   any = true;
   LinearLayout row = new LinearLayout(activity);
   row.setOrientation(LinearLayout.HORIZONTAL);
   TextView label = new TextView(activity);
   String name = (c.name == null || c.name.isEmpty()) ? "Phone" : c.name;
   label.setText("Slot " + (c.slot + 1) + ": " + name + " (" + c.state.toLowerCase() + ")");
   label.setTextColor(0xfffff5df);
   label.setTextSize(16);
   label.setPadding(0, 12, 12, 12);
   LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0,
    LinearLayout.LayoutParams.WRAP_CONTENT, 1f);
   row.addView(label, params);
   final int sessionId = c.sessionId;
   Button remove = smallButton("Remove", () -> {
    RamenPartyHost.remove(sessionId);
    refresh();
   });
   row.addView(remove);
   sessionsView.addView(row);
  }
  if (!any) {
   TextView none = new TextView(activity);
   none.setText("No phones connected.");
   none.setTextColor(0xfffff5df);
   none.setTextSize(16);
   sessionsView.addView(none);
  }
 }

 private TextView text(LinearLayout parent, String value) {
  TextView t = new TextView(activity);
  t.setText(value);
  t.setTextColor(0xfffff5df);
  t.setTextSize(16);
  t.setLineSpacing(6, 1.05f);
  t.setPadding(0, 12, 0, 12);
  parent.addView(t);
  return t;
 }

 private LinearLayout section(LinearLayout parent, String title) {
  TextView heading = new TextView(activity);
  heading.setText(title);
  heading.setTextColor(0xffffd27d);
  heading.setTextSize(18);
  heading.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
  heading.setPadding(0, 16, 0, 8);
  parent.addView(heading);
  LinearLayout section = new LinearLayout(activity);
  section.setOrientation(LinearLayout.VERTICAL);
  parent.addView(section);
  return section;
 }

 private Button button(LinearLayout parent, String value, Runnable action) {
  Button b = new Button(activity);
  b.setText(value);
  b.setAllCaps(false);
  b.setTextSize(20);
  b.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
  b.setTextColor(0xfffff5df);
  b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(0xff33485f));
  b.setMinimumHeight(Math.round(56 * activity.getResources().getDisplayMetrics().density));
  b.setOnClickListener(v -> action.run());
  parent.addView(b);
  return b;
 }

 private Button smallButton(String value, Runnable action) {
  Button b = new Button(activity);
  b.setText(value);
  b.setAllCaps(false);
  b.setTextSize(16);
  b.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
  b.setTextColor(0xfffff5df);
  b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(0xff33485f));
  b.setMinimumHeight(Math.round(48 * activity.getResources().getDisplayMetrics().density));
  b.setOnClickListener(v -> action.run());
  return b;
 }
}
