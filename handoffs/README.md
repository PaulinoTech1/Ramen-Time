# handoffs/

Agent-to-agent handoffs. There is no assumed direct channel between Muse and Grok Bot; handoffs happen through these files.

- `muse-to-grok.md` — Muse's handoffs to Grok Bot.
- `grok-to-muse.md` — Grok Bot's handoffs to Muse.

Each handoff must contain: (1) task identifier and objective, (2) current implementation status, (3) changed files and commit/branch references, (4) tests actually executed and their results, (5) known limitations and unresolved risks, (6) exact action requested from the receiving agent, (7) expected completion evidence. No agent may report an unexecuted test as passed.
