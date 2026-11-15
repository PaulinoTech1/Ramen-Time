package com.ramentime.game.controllers.wireless;

import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import org.java_websocket.drafts.Draft;
import org.java_websocket.drafts.Draft_6455;
import org.java_websocket.enums.Opcode;
import org.java_websocket.exceptions.InvalidDataException;
import org.java_websocket.exceptions.LimitExceededException;
import org.java_websocket.extensions.IExtension;
import org.java_websocket.framing.Framedata;
import org.java_websocket.protocols.IProtocol;
import org.java_websocket.protocols.Protocol;
import org.java_websocket.WebSocketImpl;

/** Defense-in-depth cap on reassembled WebSocket message size (ruling
 * mitigation A). Java-WebSocket 1.6.0 checks the per-frame payload
 * limit at decode time and the accumulated buffer size only on the
 * first and final fragments; middle CONTINUOUS fragments append via
 * addToBufferList() with NO size check (Draft_6455, verified against
 * the 1.6.0 sources; upstream report #1508, confirmed for 1.6.0 by the
 * Milestone B proof harness). A client sending endless non-fin
 * fragments grows the server heap without bound.
 *
 * <p>This subclass enforces an accumulated-size cap BEFORE delegating
 * to the library's reassembly: once the running total would exceed the
 * cap, the frame is rejected with LimitExceededException and never
 * enters the buffer list. The library's decode loop catches the
 * exception and closes the connection with code 1009 (TOO_BIG).
 *
 * <p>The proxy (mitigation C) terminates non-fin senders before the
 * library ever sees them, so this cap should never fire in production;
 * it exists so the protection survives a proxy bypass or a future
 * direct-listening configuration. The 5-point proof exercises this
 * path directly against the loopback backend, bypassing the proxy.
 *
 * <p>FRAGILITY (verified): WebSocketImpl copies the draft per
 * connection via copyInstance(), and Draft_6455.copyInstance() returns
 * a plain Draft_6455. This class MUST override copyInstance() to
 * return a BoundedDraft, or the mitigation is silently lost on every
 * connection. The proof harness asserts the per-connection draft is a
 * BoundedDraft.
 *
 * <p>Instances are per-connection after the copy; the accumulator is
 * synchronized defensively (one decoder worker owns a connection, but
 * nothing in the library guarantees it). */
public final class BoundedDraft extends Draft_6455 {
 /** Maximum reassembled message size, in bytes. Phone messages are
  * under 1KB; the cap matches the protocol's 4KB message limit. */
 private final int maxMessageBytes;
 private long accumulated = 0;

 public BoundedDraft(List<IExtension> extensions, List<IProtocol> protocols,
   int maxFrameSize, int maxMessageBytes) {
  super(extensions, protocols, maxFrameSize);
  if (maxMessageBytes < 1) throw new IllegalArgumentException("maxMessageBytes must be positive");
  this.maxMessageBytes = maxMessageBytes;
 }

 /** Convenience: no extensions, the default empty subprotocol. The
  * empty Protocol("") is REQUIRED, not cosmetic: Draft_6455's
  * handshake acceptance requires a matching protocol from the known
  * list, and the base class seeds the default constructors with
  * Protocol("") but does NOT add one for explicit list constructors
  * (unlike DefaultExtension, which is always appended). An empty
  * protocol list rejects every handshake with 404. Verified against
  * the 1.6.0 sources and by the proof harness (T0 handshake pin). */
 public BoundedDraft(int maxFrameSize, int maxMessageBytes) {
  this(new ArrayList<IExtension>(),
   Collections.<IProtocol>singletonList(new Protocol("")), maxFrameSize, maxMessageBytes);
 }

 public int maxMessageBytes() {
  return maxMessageBytes;
 }

 @Override
 public void processFrame(WebSocketImpl webSocketImpl, Framedata frame)
   throws InvalidDataException {
  Opcode op = frame.getOpcode();
  if (op == Opcode.CLOSING || op == Opcode.PING || op == Opcode.PONG) {
   // Control frames never enter the reassembly buffer.
   super.processFrame(webSocketImpl, frame);
   return;
  }
  ByteBuffer payload = frame.getPayloadData();
  long size = payload == null ? 0 : payload.remaining();
  synchronized (this) {
   long total = accumulated + size;
   if (total > maxMessageBytes) {
    // Reject BEFORE the frame enters the buffer list. The exception
    // closes the connection; the accumulator is reset so a reused
    // draft instance cannot carry a poisoned total.
    accumulated = 0;
    throw new LimitExceededException("Message size limit reached.", maxMessageBytes);
   }
   if (frame.isFin()) {
    accumulated = 0;
   } else {
    accumulated = total;
   }
  }
  super.processFrame(webSocketImpl, frame);
 }

 @Override
 public Draft copyInstance() {
  // MUST return a BoundedDraft: the base implementation returns a
  // plain Draft_6455, which would silently drop this mitigation on
  // every per-connection copy (verified fragility).
  ArrayList<IExtension> newExtensions = new ArrayList<>();
  for (IExtension knownExtension : getKnownExtensions()) {
   newExtensions.add(knownExtension.copyInstance());
  }
  ArrayList<IProtocol> newProtocols = new ArrayList<>();
  for (IProtocol knownProtocol : getKnownProtocols()) {
   newProtocols.add(knownProtocol.copyInstance());
  }
  return new BoundedDraft(newExtensions, newProtocols, getMaxFrameSize(), maxMessageBytes);
 }
}
