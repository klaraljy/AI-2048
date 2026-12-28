#include <jni.h>

#include <android/asset_manager_jni.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#if AI2048_ENABLE_AI
#include "ai/tdl2048_bridge.h"
#endif
#include "protocol/protocol.h"
#include "session/game_session.h"

namespace {

std::mutex g_sessions_mutex;
std::unordered_map<jlong, std::shared_ptr<ai2048::session::GameSession>> g_sessions;
jlong g_next_handle = 1;

[[nodiscard]] std::string JavaStringToCpp(JNIEnv* env, jstring value) {
  if (value == nullptr) {
    return {};
  }
  const char* characters = env->GetStringUTFChars(value, nullptr);
  if (characters == nullptr) {
    return {};
  }
  std::string result(characters);
  env->ReleaseStringUTFChars(value, characters);
  return result;
}

[[nodiscard]] jstring CppStringToJava(JNIEnv* env, const std::string& value) {
  return env->NewStringUTF(value.c_str());
}

}  // namespace

extern "C" JNIEXPORT jlong JNICALL Java_com_ai2048_workbench_NativeBridge_nativeCreate(
    JNIEnv* env, jclass /*clazz*/, jobject asset_manager, jstring weights_path) {
  try {
#if AI2048_ENABLE_AI
    ai2048::ai::tdl_bridge::SetAndroidAssetManager(AAssetManager_fromJava(env, asset_manager));
#else
    (void)env;
    (void)asset_manager;
#endif
    auto session =
        std::make_shared<ai2048::session::GameSession>(JavaStringToCpp(env, weights_path));
    const std::lock_guard<std::mutex> lock(g_sessions_mutex);
    const jlong handle = g_next_handle;
    ++g_next_handle;
    g_sessions.emplace(handle, std::move(session));
    return handle;
  } catch (...) {
    return 0;
  }
}

extern "C" JNIEXPORT jstring JNICALL Java_com_ai2048_workbench_NativeBridge_nativeRequest(
    JNIEnv* env, jclass /*clazz*/, jlong handle, jstring request_json) {
  const std::string request_text = JavaStringToCpp(env, request_json);
  std::string parse_error;
  const auto request = ai2048::protocol::ParseRequest(request_text, &parse_error);
  if (!request.has_value()) {
    return CppStringToJava(env, ai2048::protocol::ErrorResponse(0, "bad_json", parse_error));
  }
  std::shared_ptr<ai2048::session::GameSession> session;
  {
    const std::lock_guard<std::mutex> lock(g_sessions_mutex);
    const auto found = g_sessions.find(handle);
    if (found == g_sessions.end()) {
      return CppStringToJava(env,
                             ai2048::protocol::ErrorResponse(request->id, "engine_unavailable",
                                                             "native session is not available"));
    }
    session = found->second;
  }
  try {
    return CppStringToJava(env, session->HandleBlocking(*request));
  } catch (...) {
    return CppStringToJava(
        env, ai2048::protocol::ErrorResponse(request->id, "jni_error", "native request failed"));
  }
}

extern "C" JNIEXPORT void JNICALL Java_com_ai2048_workbench_NativeBridge_nativeDestroy(
    JNIEnv* /*env*/, jclass /*clazz*/, jlong handle) {
  const std::lock_guard<std::mutex> lock(g_sessions_mutex);
  g_sessions.erase(handle);
}
