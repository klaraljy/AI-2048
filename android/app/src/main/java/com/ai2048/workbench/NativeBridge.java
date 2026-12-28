package com.ai2048.workbench;

import android.content.res.AssetManager;
import android.util.Log;
import android.webkit.JavascriptInterface;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

/**
 * Thin Java-to-JNI transport. Requests are the same JSON messages the browser sends to the
 * Windows WebSocket host; all rules and AI decisions stay in the shared C++ GameSession.
 */
public final class NativeBridge {
    private static final String TAG = "AI2048Native";

    static {
        System.loadLibrary("ai2048_jni");
    }

    private final MainActivity activity;
    private final ExecutorService executor = Executors.newCachedThreadPool();
    private final long handle;
    private volatile boolean disposed = false;

    public NativeBridge(MainActivity activity) {
        this.activity = activity;
        this.handle = nativeCreate(
                activity.getAssets(),
                BuildConfig.AI_ENABLED ? "android-asset:weights/4x6patt-q8-b16.bin" : "");
        if (this.handle == 0L) {
            throw new IllegalStateException("native session creation failed");
        }
    }

    @JavascriptInterface
    public void send(String requestJson) {
        if (disposed) {
            return;
        }
        executor.execute(() -> {
            if (disposed) {
                return;
            }
            String response;
            try {
                response = nativeRequest(handle, requestJson);
            } catch (Throwable error) {
                Log.w(TAG, "native request failed", error);
                response = "{\"id\":0,\"ok\":false,\"error\":{\"code\":\"jni_error\",\"message\":\"native request failed\"}}";
            }
            final String delivered = response;
            activity.runOnUiThread(() -> {
                if (!disposed) {
                    activity.dispatchNativeResponse(delivered);
                }
            });
        });
    }

    @JavascriptInterface
    public void setAutoRunning(boolean running) {
        if (!disposed) {
            activity.setAutoRunning(running);
        }
    }

    /** Lets the shared web assets hide controls that do not exist in this edition. */
    @JavascriptInterface
    public String getEdition() {
        return BuildConfig.EDITION;
    }

    public void dispose() {
        if (disposed) {
            return;
        }
        disposed = true;
        executor.shutdownNow();
        try {
            executor.awaitTermination(500, TimeUnit.MILLISECONDS);
        } catch (InterruptedException interrupted) {
            Thread.currentThread().interrupt();
        }
        nativeDestroy(handle);
    }

    private static native long nativeCreate(AssetManager assetManager, String weightsPath);
    private static native String nativeRequest(long handle, String requestJson);
    private static native void nativeDestroy(long handle);
}
