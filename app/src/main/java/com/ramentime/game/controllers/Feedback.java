package com.ramentime.game.controllers;

/** Gameplay-facing interface; standard vibration only, no DualSense audio haptics. */
public interface Feedback {
 enum Event { Revived,Dodge,ChargeReady,EggPickup,EggThrow,EggImpact,PlayerDamage,Cluck,ElectricExplosion,FireDamage,PhoenixScream,TeleportArrival,PoisonPeck,PlayerGrabbed,PlayerThrown,PoisonWarning,BossDefeated,DomainExpansion,GroundSlam,PropMove,PropSlam,PropPin,PropRoll,PropBlaze,PropLaunch,PropLanding,GuardBlock,PartyDefeated,PhaseChange,Cured,TeleportHit,HungerGrowl }
 void play(int player,Event event);
 void stop(int player);
 void stopAll();
 boolean supportsRumble(int player);
}

