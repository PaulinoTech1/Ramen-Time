plugins { id("com.android.application") }
android {
 namespace = "com.ramentime.game"
 compileSdk = 37
 ndkVersion = "29.0.14206865"
 defaultConfig {
  applicationId = "com.ramentime.game"
  minSdk = 29
  targetSdk = 37
  versionCode = 1
  versionName = "0.1.0"
  ndk { abiFilters += "arm64-v8a" }
  externalNativeBuild { cmake { cppFlags += listOf("-std=c++20", "-Wall", "-Wextra", "-Werror", "-fstack-protector-strong") } }
 }
 externalNativeBuild { cmake { path = file("../CMakeLists.txt"); version = "3.22.1" } }
 sourceSets { getByName("test") { java.srcDir("../tests/java") } }
 testOptions { unitTests.isReturnDefaultValues = true }
}
dependencies { testImplementation("junit:junit:4.13.2") }

