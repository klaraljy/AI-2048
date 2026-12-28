package com.ai2048.workbench;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Insets;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;

import org.json.JSONObject;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;

/**
 * Minimal offline WebView shell. Assets/web is generated from the repository's single web/
 * source tree; the page talks to the shared C++ session only through NativeBridge.
 */
public final class MainActivity extends Activity {
    private static final String TAG = "AI2048Main";
    private static final String START_URL =
            "https://appassets.androidplatform.net/assets/web/index.html";

    private WebView webView;
    private NativeBridge bridge;
    private FrameLayout rootView;
    private boolean notificationPermissionRequested = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (BuildConfig.DEBUG) {
            WebView.setWebContentsDebuggingEnabled(true);
        }
        webView = new WebView(this);
        webView.setBackgroundColor(0xFF090E1A);
        webView.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        rootView = new FrameLayout(this);
        rootView.setBackgroundColor(0xFFCF8571);
        rootView.addView(webView);
        rootView.setOnApplyWindowInsetsListener((view, insets) -> {
            int left;
            int top;
            int right;
            int bottom;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                Insets bars = insets.getInsets(
                        WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                left = bars.left;
                top = bars.top;
                right = bars.right;
                bottom = bars.bottom;
            } else {
                left = insets.getSystemWindowInsetLeft();
                top = insets.getSystemWindowInsetTop();
                right = insets.getSystemWindowInsetRight();
                bottom = insets.getSystemWindowInsetBottom();
            }
            view.setPadding(left, top, right, bottom);
            return insets;
        });
        WebSettings settings = webView.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setMediaPlaybackRequiresUserGesture(false);
        settings.setSupportZoom(false);

        webView.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(
                    WebView view, WebResourceRequest request) {
                String path = request.getUrl().getPath();
                if (path == null || !path.startsWith("/assets/web/")) {
                    return null;
                }
                String relative = path.substring("/assets/web/".length());
                if (relative.contains("..") || relative.isEmpty()) {
                    return new WebResourceResponse(
                            "text/plain", "utf-8", 403, "Forbidden", null,
                            new ByteArrayInputStream(new byte[0]));
                }
                try {
                    InputStream input = getAssets().open("web/" + relative);
                    return new WebResourceResponse(
                            mimeType(relative), "utf-8", 200, "OK", null, input);
                } catch (IOException error) {
                    return new WebResourceResponse(
                            "text/plain", "utf-8", 404, "Not Found", null,
                            new ByteArrayInputStream(new byte[0]));
                }
            }
        });

        // The Window's DecorView must exist before getInsetsController() is called.
        // On Android 11 (API 30), calling it before setContentView() throws a NPE.
        setContentView(rootView);
        applySystemBarStyle();
        rootView.requestApplyInsets();

        try {
            bridge = new NativeBridge(this);
            webView.addJavascriptInterface(bridge, "AI2048Native");
            webView.loadUrl(START_URL);
        } catch (Throwable error) {
            Log.e(TAG, "native engine unavailable", error);
            webView.loadDataWithBaseURL(
                    null,
                    "<!doctype html><meta charset='utf-8'>"
                            + "<body style='background:#090e1a;color:#edf2ff;font-family:sans-serif;padding:32px'>"
                            + "<h1>AI-2048-2</h1><p>本地 C++ 引擎加载失败；没有启用 JavaScript 规则回退。</p></body>",
                    "text/html",
                    "utf-8",
                    null);
        }
    }

    private void applySystemBarStyle() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                controller.setSystemBarsAppearance(
                        WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS
                                | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS,
                        WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS
                                | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS);
            }
        } else {
            int flags = View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                flags |= View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
            }
            getWindow().getDecorView().setSystemUiVisibility(flags);
        }
    }

    /** Called from the JS bridge when AI auto-play starts or stops. */
    public void setAutoRunning(final boolean running) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) {
                return;
            }
            if (running) {
                getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                Intent service = new Intent(this, AutoRunService.class);
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                    startForegroundService(service);
                } else {
                    startService(service);
                }
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU
                        && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)
                                != PackageManager.PERMISSION_GRANTED
                        && !notificationPermissionRequested) {
                    notificationPermissionRequested = true;
                    requestPermissions(
                            new String[] {Manifest.permission.POST_NOTIFICATIONS},
                            2048);
                }
            } else {
                getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                stopService(new Intent(this, AutoRunService.class));
            }
        });
    }

    private static String mimeType(String path) {
        if (path.endsWith(".html")) {
            return "text/html";
        }
        if (path.endsWith(".css")) {
            return "text/css";
        }
        if (path.endsWith(".js")) {
            return "text/javascript";
        }
        if (path.endsWith(".json")) {
            return "application/json";
        }
        if (path.endsWith(".wav")) {
            return "audio/wav";
        }
        return "application/octet-stream";
    }

    public void dispatchNativeResponse(String responseJson) {
        if (webView == null || isFinishing() || isDestroyed()) {
            return;
        }
        String quoted = JSONObject.quote(responseJson);
        webView.evaluateJavascript("window.__ai2048NativeOnMessage(" + quoted + ");", null);
    }

    @Override
    protected void onDestroy() {
        stopService(new Intent(this, AutoRunService.class));
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (webView != null) {
            webView.removeJavascriptInterface("AI2048Native");
        }
        if (bridge != null) {
            bridge.dispose();
            bridge = null;
        }
        if (webView != null) {
            webView.destroy();
            webView = null;
        }
        super.onDestroy();
    }
}
