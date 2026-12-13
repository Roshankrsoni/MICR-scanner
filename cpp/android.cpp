#include <jni.h>
#include "reader.hpp"
#include "fields.hpp"
extern "C" JNIEXPORT jstring JNICALL Java_org_openmicr_Engine_read(JNIEnv* env,jclass,jbyteArray gray,jint w,jint h,jstring hint){
 if(!gray||w<=0||h<=0||w>4096||h>4096||env->GetArrayLength(gray)!=w*h)return nullptr;
 auto buf=env->GetByteArrayElements(gray,nullptr);
 if(!buf)return nullptr;
 const char* code=env->GetStringUTFChars(hint,nullptr);
 auto result=micr::readImage(reinterpret_cast<unsigned char*>(buf),w,h,code?code:"");
 if(code)env->ReleaseStringUTFChars(hint,code);
 env->ReleaseByteArrayElements(gray,buf,JNI_ABORT);


 return env->NewStringUTF(result.c_str());
}
