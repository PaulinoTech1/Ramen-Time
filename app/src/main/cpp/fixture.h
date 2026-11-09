#pragma once
#include "gameplay/session.h"
namespace ramen {
// RAM-only benchmark. Called solely for explicit gfxProbe scenes 2..9 after
// restoration; Android's diagnostic guard prevents every campaign persistence path.
inline void graphicsFixture(Session &s, int scene) {
  s = Session{};
  s.fortune.campaign = true;
  s.fortune.page = 3;
  s.opening = MarketOpening::afterOrder();
  s.meal.counterOpen = false;
  s.arena = makeOpeningFight();
  s.arena.setPresence(scene == 2 ? 0 : 15);
  for (int i = 0; i < 4; i++) {
    auto &p = s.arena.players[i];
    p.present = scene != 2;
    p.connected = true;
    p.x = float(i) * 2.f - 3.f;
    p.z = 2;
    p.health = 100;
    p.inventory = 6;
  }
  if (scene == 2 || scene == 3) {
    s.opening.stage = OpeningStage::InsideMarket;
    for (int i = 0; i < 4; i++) {
      s.opening.walkers[i].x = float(i) * 2 - 3;
      s.opening.walkers[i].z = 2;
    }
  }
  if (scene == 9)
    s.meal.counterOpen = true;
  auto &boss = s.arena.boss;
  boss.state = BossState::Execute;
  boss.phase = scene == 6 ? 2 : scene == 7 ? 3 : 1;
  boss.attack = scene == 6   ? BossAttack::Scream
                : scene == 7 ? BossAttack::TerribleGeometry
                             : BossAttack::Cluck;
  boss.blackHoleActive = scene == 6;
  boss.blackHoleX = 2;
  boss.blackHoleZ = 0;
  if (scene == 5)
    for (int i = 0; i < 3; i++) {
      auto &f = boss.fireballs[size_t(i)];
      f.active = true;
      f.x = float(i) - 1;
      f.z = 0;
      f.life = 100;
    }
  s.arena.ticks = 600;
}
} // namespace ramen
