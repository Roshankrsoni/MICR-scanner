#include <jni.h>
#include "micr.hpp"
#include "fields.hpp"
extern "C" JNIEXPORT jstring JNICALL Java_org_openmicr_Engine_read(JNIEnv* env,jclass,jbyteArray gray,jint w,jint h){
 if(!gray||w<=0||h<=0||w>4096||h>4096||env->GetArrayLength(gray)!=w*h)return nullptr;
 auto buf=env->GetByteArrayElements(gray,nullptr);
 if(!buf)return nullptr;
 auto result=micr::scan(reinterpret_cast<unsigned char*>(buf),w,h);
 env->ReleaseByteArrayElements(gray,buf,JNI_ABORT);
 result.raw=micr::fields(result.raw);
 
 return env->NewStringUTF(result.raw.c_str());
}
