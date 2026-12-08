plugins { id("com.android.application") }
android {
 namespace = "com.ramentime.game.controllers"
 compileSdk = 37
 defaultConfig { applicationId = "com.ramentime.controllers"; minSdk = 29; targetSdk = 37; versionCode = 20; versionName = "0.1.20" }
 sourceSets { getByName("main") { java.srcDir("../app/src/main/java/com/ramentime/game/controllers") } }
 compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}
dependencies {
 // Same pins as app/build.gradle.kts, verbatim: this module compiles the
 // shared controller sources, which include the wireless package
 // (BoundedDraft/RamenPartyServer import Java-WebSocket, PartyQrCode
 // imports qrcodegen). slf4j-api is pinned explicitly, as in :app, so no
 // transitive drift is possible. No slf4j binding ships (NOP decision).
 implementation("org.java-websocket:Java-WebSocket:1.6.0")
 implementation("org.slf4j:slf4j-api:2.0.13")
 implementation("io.nayuki:qrcodegen:1.8.0")
 // BtTriggerLink (DualSense Bluetooth triggers, 2026-12-07) imports Shizuku.
 implementation("dev.rikka.shizuku:api:13.1.5")
 implementation("dev.rikka.shizuku:provider:13.1.5")
}
