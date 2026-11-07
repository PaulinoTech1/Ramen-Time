# Game design contract

Ramen Time is set in Worcester: commercial storefronts are ramen shops. The first complete encounter must begin at Worcester Public Market with the forced four-ajitama order and a Golden Chicken entrance scattering renewable throwable eggs.

Opening victory must remain possible using eggs without upgrades, with real counterplay and no hidden health floor or forced death. Recognize an opening victory through an explicitly implemented alternate route. The separate practice target is only a mechanics fixture. The current active arena is a one-phase AI prototype; defeating it does not complete the campaign.

Golden Chicken: composed golden fire/electricity/flight/cluck phase; composed Phoenix Flower with black flames, valid teleports and readable warnings; green Poltriumph with no elemental attacks or flight, seeded chaotic choices, readable pecks/grabs/throws, and exploitable environmental collisions. One unprotected poison peck is eventually fatal; a second enables contagion through defined physical interactions. Exact rates and counterplay are unresolved design work, not implemented.

Soy sauce is primary progression and improves survivability without gating mathematical opening victory. Four local players use a shared camera and stable controller assignment. Chef and Customer modes share persistent restaurant state.

Final defeat: green turns white, poison disappears, final scream, ordinary chicken stands and leaves. Only a completed game or explicitly implemented alternate ending unlocks Domain Expansion: Limitless Ajitama. It must one-shot bosses through cleanup-aware rule overrides and use logical infinity for ordering, never numeric overflow.

Future acceptance tests must cover all these invariants. No current target victory grants campaign completion or Domain unlock.

## Current cooperative Phase I tuning

Combat starts with12 eggs per player, capacity24, quick throws10 damage and charged throws up to30 after60 charge ticks. Eight permanent piles replenish3 eggs per15 ticks while nearby, so ammunition cannot be permanently destroyed. This is prototype tuning, not final culinary inventory/progression.

Flight120 ticks between attack cycles replaces stationary recovery transitions; the boss lands before ground attacks. It is damageable throughout flight. Current egg collision remains planar, with assisted visual elevation rather than full3D hit volumes. Phase I retains its composed appearance; later Poltriumph must lose flight completely.

Grounded players separate from one another and the boss; dodge bypasses body obstruction. Downed players have a cross marker. A living teammate holding Cross while stationary within1.75 units for90 uninterrupted ticks revives them to50HP and at least6 eggs, with60 subsequent ticks of damage protection. Movement, damage, attacks, dodge, cancellation or leaving range reset progress. A full team defeat requires restart; no campaign loss or ending is implied by this prototype result.
