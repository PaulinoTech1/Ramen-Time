#include "probe.h"
#include <jni.h>
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_hw_LabActivity_probe(JNIEnv *e, jclass) {
  return e->NewStringUTF(lab::capabilities().c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_hw_LabActivity_bench(JNIEnv *e, jclass,
                                                                             jint n) {
  if (n < 1 || n > 600)
    return e->NewStringUTF("{\"error\":\"frames outside 1..600\"}");
  return e->NewStringUTF(lab::benchmark(static_cast<unsigned>(n)).c_str());
}
