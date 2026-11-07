plugins { id("com.android.application") }
android {
 namespace = "com.ramentime.game.controllers"
 compileSdk = 37
 defaultConfig { applicationId = "com.ramentime.controllers"; minSdk = 29; targetSdk = 37; versionCode = 1; versionName = "0.1" }
 sourceSets { getByName("main") { java.srcDir("../app/src/main/java/com/ramentime/game/controllers") } }
 compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}
