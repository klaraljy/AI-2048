package com.ai2048.workbench;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;
import android.view.ViewGroup;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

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

        try {
            bridge = new NativeBridge(this);
            webView.addJavascriptInterface(bridge, "AI2048Native");
            setContentView(webView);
            webView.loadUrl(START_URL);
        } catch (Throwable error) {
            Log.e(TAG, "native engine unavailable", error);
            setContentView(webView);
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
