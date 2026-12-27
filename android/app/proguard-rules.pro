# Keep the JavaScript bridge and its annotated methods when minification is enabled later.
-keepclassmembers class com.ai2048.workbench.NativeBridge {
    @android.webkit.JavascriptInterface <methods>;
}
