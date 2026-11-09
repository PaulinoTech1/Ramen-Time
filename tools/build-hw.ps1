param([string]$Sdk="$env:LOCALAPPDATA/Android/Sdk")
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$build=Join-Path $root '.tools/hw'
$java='C:/Program Files/Android/Android Studio/jbr/bin'
$bt=Join-Path $Sdk 'build-tools/36.0.0'
$android=Join-Path $Sdk 'platforms/android-37.0/android.jar'
$ndk=Join-Path $Sdk 'ndk/29.0.14206865'
$cc=Join-Path $ndk 'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe'
function Run([scriptblock]$Command) { & $Command; if($LASTEXITCODE -ne 0) { throw "Tool failed: $Command" } }
New-Item -ItemType Directory -Force "$build/classes","$build/dex","$build/pkg/lib/arm64-v8a" | Out-Null
Run { python "$root/tools/gen-vk.py" }
$shaderText='#pragma once' + "`n"
foreach($stage in @('vert','frag')) {
  Run { & "$ndk/shader-tools/windows-x86_64/glslc.exe" --target-env=vulkan1.1 "$root/lab/native/tri.$stage" -o "$build/tri.$stage.spv" }
  Run { & "$ndk/shader-tools/windows-x86_64/spirv-val.exe" --target-env vulkan1.1 "$build/tri.$stage.spv" }
  $bytes=[IO.File]::ReadAllBytes("$build/tri.$stage.spv")
  $words=for($i=0;$i -lt $bytes.Length;$i+=4) { '0x'+[BitConverter]::ToUInt32($bytes,$i).ToString('x8') }
  $shaderText+='static const uint32_t tri_'+$stage+'[]={'+($words -join ',')+'};'+"`n"
}
[IO.File]::WriteAllText("$build/shaders.inc",$shaderText)
$flags=@('--target=aarch64-linux-android29','-std=c++20','-O2','-g','-Wall','-Wextra','-Werror','-fstack-protector-strong','-static-libstdc++','-Wl,-z,max-page-size=16384','-Wl,-z,relro,-z,now',"-I$root/lab/vendor/include","-I$build")
Run { & $cc @flags -fPIC -shared "$root/lab/native/caps.cpp" "$root/lab/native/bench.cpp" "$root/lab/native/screen.cpp" "$root/lab/native/jni.cpp" -lvulkan -landroid -o "$build/pkg/lib/arm64-v8a/librtlab.so" }
Run { & $cc @flags "$root/lab/native/caps.cpp" "$root/lab/native/bench.cpp" "$root/lab/native/main.cpp" -lvulkan -o "$build/rt-caps" }
Run { & "$java/javac.exe" --release 17 -encoding UTF-8 -classpath $android -d "$build/classes" "$root/lab/android/LabActivity.java" }
Run { & "$java/jar.exe" --create --file "$build/classes.jar" -C "$build/classes" . }
Run { & "$bt/d8.bat" --min-api 29 --lib $android --output "$build/dex" "$build/classes.jar" }
Run { & "$bt/aapt2.exe" link -I $android --manifest "$root/lab/android/AndroidManifest.xml" -o "$build/unsigned.apk" }
Run { & "$java/jar.exe" --update --file "$build/unsigned.apk" -C "$build/dex" classes.dex -C "$build/pkg" lib }
Run { & "$bt/zipalign.exe" -f -p 4 "$build/unsigned.apk" "$build/aligned.apk" }
$key="$build/lab.keystore"
if(!(Test-Path -LiteralPath $key)) {
  Run { & "$java/keytool.exe" -genkeypair -keystore $key -storepass android -keypass android -alias androiddebugkey -dname 'CN=Ramen Hardware Lab Debug' -keyalg RSA -keysize 2048 -validity 3650 }
}
Run { & "$bt/apksigner.bat" sign --ks $key --ks-pass pass:android --key-pass pass:android --out "$build/hw.apk" "$build/aligned.apk" }
Run { & "$bt/apksigner.bat" verify "$build/hw.apk" }
Write-Output "Built separate diagnostic app: $build/hw.apk; native utility: $build/rt-caps"
