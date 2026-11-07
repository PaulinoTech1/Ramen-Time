pluginManagement { repositories { google(); mavenCentral(); gradlePluginPortal() } }
dependencyResolutionManagement { repositories { google(); mavenCentral() } }
rootProject.name = "Ramen Time"
if (!providers.gradleProperty("diagnosticsOnly").isPresent) include(":app")
include(":controller-diagnostics")
