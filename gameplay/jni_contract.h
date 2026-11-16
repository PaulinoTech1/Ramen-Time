#pragma once
#include <cstdint>
namespace ramen {
// JNI frame contract (expansion Phase D). The Java GameActivity frame()
// packet and the native.cpp guard MUST agree on these sizes: the native
// guard returns silently on mismatch, so this header is the single
// source of truth. native.cpp includes it and the host contract test
// (tests/jni_contract_tests.cpp) pins every value; the Java arrays
// match by inspection (see docs/phase-d-native-expansion.md, verified
// on Grok's compile run). Gameplay headers keep their literal sizes
// (codebase style); the contract test cross-checks the gameplay array
// sizes against kMaxPlayers so a missed site fails the gate.
inline constexpr int kMaxPlayers{12};
inline constexpr unsigned kPresenceMask{(1u<<kMaxPlayers)-1u}; // 4095: presence + collectMask bits
inline constexpr int kFrameInputStride{13}; // x,z,aimX,aimZ,fire,connected,dodge,charge,cancel,interact,guard,lockToggle,aimHold; collect rides in collectMask (13 since DualSense build 1: R3 lock-on, L2 aim)
inline constexpr int kFrameSnapshotStride{10}; // x,z,inventory,health,events,connected,chargeTime,dodgeCooldown,dodgeTime,reviveTicks/90
inline constexpr int kFrameSnapshotGlobals{19}; // boss/opening/counter/diner/truffle globals after the per-player block
inline constexpr int kFrameInputSize{kMaxPlayers*kFrameInputStride}; // 156
inline constexpr int kFrameSnapshotSize{kMaxPlayers*kFrameSnapshotStride+kFrameSnapshotGlobals}; // 139
inline constexpr int kFrameSnapshotGlobalsBase{kMaxPlayers*kFrameSnapshotStride}; // 120
inline constexpr int kFrameMaxSteps{6};
inline constexpr bool validFramePacket(int inputLength,int outputLength) { return inputLength==kFrameInputSize && outputLength==kFrameSnapshotSize; }
}
