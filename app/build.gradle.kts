plugins { id("com.android.application") }
// Restricted Windows sessions may deny Ninja's process-pipe setup. The
// explicit fallback compiles the same source with the existing pinned NDK tool.
val directNative = providers.gradleProperty("ramenDirectNative").map(String::toBoolean).getOrElse(false)
val emulatorQa = providers.gradleProperty("ramenEmulatorQa").map(String::toBoolean).getOrElse(false)
require(!directNative || !emulatorQa) { "The direct native build targets the ARM64 Pixel. Emulator QA uses CMake." }
android {
 namespace = "com.ramentime.game"
 compileSdk = 37
 ndkVersion = "29.0.14206865"
 defaultConfig {
  applicationId = providers.gradleProperty("ramenApplicationId").getOrElse("com.ramentime.controllers") // override only for side-by-side device test builds
  minSdk = 29
  targetSdk = 37
  versionCode = providers.gradleProperty("ramenVersionCode").map(String::toInt).getOrElse(20) // override only to update a device install that carries a higher code (RT_2 is 26)
  versionName = providers.gradleProperty("ramenVersionName").getOrElse("0.1.20")
  manifestPlaceholders["ramenAppLabel"] = providers.gradleProperty("ramenAppLabel").getOrElse("Ramen Time") // RT_2 device builds pass -PramenAppLabel=RT_2
  testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
  ndk { abiFilters += if (emulatorQa) "x86_64" else "arm64-v8a" }
  if (!directNative) {
   externalNativeBuild { cmake { cppFlags += listOf("-std=c++20", "-Wall", "-Wextra", "-Werror", "-fstack-protector-strong"); arguments += "-DRAMEN_BUILD_VULKAN_V5=ON" } } // Ship both backends: GLES default; debug.ramen.vulkan_backend=1 opts in to Vulkan (research, see docs/research/vulkan-backend-status.md)
  }
 }
 signingConfigs {
  getByName("debug") {
   val keyPath = providers.gradleProperty("ramenDebugKeystore").orNull
    ?: providers.environmentVariable("RAMEN_DEBUG_KEYSTORE").orNull
    ?: error("Supply ramenDebugKeystore or RAMEN_DEBUG_KEYSTORE pointing to the existing Pixel signing key. No key is generated.")
   storeFile = file(keyPath)
   require(storeFile!!.isFile) { "Existing Pixel signing key is missing: $keyPath" }
   storePassword = "android"
   keyAlias = "androiddebugkey"
   keyPassword = "android"
  }
 }
 if (!directNative) {
  externalNativeBuild { cmake { path = file("../CMakeLists.txt"); version = "3.22.1" } }
 } else {
  sourceSets.getByName("main").jniLibs.srcDir(rootProject.file(".tools/native-package/lib"))
 }
 sourceSets { getByName("test") { java.srcDir("../tests/java") } }
 testOptions { unitTests.isReturnDefaultValues = true }
 androidResources { noCompress += "tflite" }
 packaging { jniLibs { useLegacyPackaging = true } }
}
if (directNative) {
 val nativeBuild = tasks.register<Exec>("buildPixelNative") {
  inputs.files(rootProject.fileTree("gameplay") { include("**/*.h") }, fileTree("src/main/cpp") { include("**/*.h", "**/*.cpp") })
  inputs.file(rootProject.file("tools/build-native-direct.ps1"))
  outputs.file(rootProject.file(".tools/native-package/lib/arm64-v8a/libramentime.so"))
  commandLine("powershell.exe", "-NoProfile", "-File", rootProject.file("tools/build-native-direct.ps1").absolutePath)
 }
 tasks.named("preBuild").configure { dependsOn(nativeBuild) }
}
dependencies {
 testImplementation("junit:junit:4.13.2")
 // Tier 2 instrumentation smoke test only; never ships in the app APK.
 androidTestImplementation("androidx.test.ext:junit:1.2.1")
 androidTestImplementation("androidx.test:runner:1.6.2") // provides testInstrumentationRunner (AndroidJUnitRunner); ext:junit does not pull it in
 // Wireless controllers (Milestone B): WebSocket server + QR codes.
 // Versions are pinned; slf4j-api is Java-WebSocket's compile-scope
 // dependency, pinned explicitly so no transitive drift is possible.
 // No slf4j binding ships (documented NOP decision, docs/wireless/).
 implementation("org.java-websocket:Java-WebSocket:1.6.0")
 implementation("org.slf4j:slf4j-api:2.0.13")
 implementation("io.nayuki:qrcodegen:1.8.0")
 // DualSense adaptive triggers over Bluetooth (2026-12-07): Shizuku hosts the
 // shell-identity BtTriggerRelay; absent or stopped Shizuku falls back to USB-C.
 implementation("dev.rikka.shizuku:api:13.1.5")
 implementation("dev.rikka.shizuku:provider:13.1.5")
 // Option 1B Tensor G5 (buenos_b0) SRAM-resident NPC Social Brain runtime.
 // Fail-closed on non-Tensor devices via LiteRtNpcBackend -> deterministic fallback.
 implementation("com.google.ai.edge.litert:litert:2.3.2")
 implementation("com.google.ai.edge.litert:litert-npu-runtime-google-tensor:2.3.2")
}
