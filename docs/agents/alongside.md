# Working alongside the other agent

Checked 2026-12-09. The other checkout is `C:\Users\PS5Killer\AndroidStudioProjects\Ramen-Time-play-solo` on `m3-touch-cinematic-prompts` at `df8f773`, in sync with `game/m3-touch-cinematic-prompts`. This file is the lane. The live file list comes from `tools/alongside.py`, which reads that worktree and does not write to it. Re-run it before editing. A claim moves as soon as the other worktree changes.

## Their work

Open stack, both unmerged:

- PR #43, `m3-touch-combat-controls`: touch Guard, Charge, Aim, and Lock-on for fights and Field Manual practice.
- PR #44, `m3-touch-cinematic-prompts`, stacked on #43: touch Confirm, Dodge, Mash, and Hold on cinematic cues.

`game/main` at this check is `e1df884` (PR #42, the M3 checkpoint loader). Their branch has merged main into the combat branch and the combat branch into the cinematic branch. The diff against main is ten files: `native.cpp`, `GameActivity.java`, `PromptLabels.java`, `arena.h`, `moves_tutorial.h`, `qte.h`, `reports/m3-pixel-checkpoints.md`, and the three matching tests. `build-host/` is untracked local output and is not a claim.

Read of that diff, not a build and not a Pixel pass (their PR text says those were deferred, and they were not run here):

- Combat touch publishes Guard on slot 10, Charge on slot 7, and Aim on slots 2, 3, and 12. Lock-on is a click that sets slot 11, and `publish()` keeps that slot when touch is the player. Those match the existing stride. A cancelled charge sets the cancel slot. A normal release of Charge does not.
- Cinematic touch keeps a tap until a simulation step, and a native hold treats cancel as cancel. The new `qte_tests` case and the `PromptLabels` checks describe that. They were not executed here.
- `touchCueSlotAvailable` requires no device and no reserved identity on Player 1. Combat touch and `publish()` only require no device. A reserved disconnected Player 1, which the HDMI session already hit, can use the combat bar and cannot use a cinematic cue.
- The Aim, Lock-on, Charge, and Guard lesson lines used to say that touch had no button and that the lesson could be skipped. They now name the new buttons. The skip input is still Guard plus Aim for 1.5 seconds. The Pixel pass that would show those buttons finish a lesson is still deferred.

That cue mismatch stays on their branch. This lane does not edit those ten files while their claim holds them.

## This lane

Controller playability from the HDMI look, in `rt-pixel\docs\validation\hardware\2026-12-09-pixel-look\`. The emulated pad stayed Player 1 (June). The Act I errand is done. Square was not pressed.

Next code task, while their files stay clear: an open gate's trigger disc has to be reachable. Elm's east bridge and Elm's south yellow frame stopped the party on `NEAR GATE`. Kelley south does cross. The Common's west, south, and east gates said a boss guards them on this save. Do not start those fights to test the disc.

## Before editing

From this worktree:

```
py -3 tools/alongside.py --self . --other C:\Users\PS5Killer\AndroidStudioProjects\Ramen-Time-play-solo --next
```

Exit 0 means the two claims do not share a path. Exit 1 means they do. Take the printed `next` task, on its own branch, and do not take a task marked `theirs` in `alongside-queue.json`.

One topic per branch. Do not merge. Do not edit the play-solo checkout. Do not install over `com.ramentime.game` while a device look is using that save. The phone packages `com.ramentime.m3act1fix`, `com.ramentime.m3act1`, and `com.ramentime.m3audit` belong to the other device sessions.

## Check

From this worktree, in PowerShell:

```
py -3 tools/alongside-selftest.py
py -3 tools/alongside.py --self . --other C:\Users\PS5Killer\AndroidStudioProjects\Ramen-Time-play-solo --next
```

On 2026-12-09 the self-test printed `OK 23`. The live check printed `overlap: none` and `next: gate-disc-reach`. That gate change stays on a later branch. This branch is the checker, the queue, and this note. Exit 1 still prints `next` when some other task is free. That task belongs on its own branch. The overlap has to be cleared or left alone first.
