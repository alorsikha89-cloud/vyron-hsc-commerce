package com.vyron.study;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

public class MainActivity extends Activity {
    private WebView webView;
    private static final int REQ_NOTIF = 9001;

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // Request POST_NOTIFICATIONS permission safely on Android 13+
        if (Build.VERSION.SDK_INT >= 33) {
            if (checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, REQ_NOTIF);
            }
        }

        // Ensure notification channel and default 07:00 AM alarm on first launch
        VyronAlarmReceiver.ensureChannel(this);
        SharedPreferences sp = getSharedPreferences(VyronAlarmReceiver.PREFS, MODE_PRIVATE);
        if (!sp.contains("initialized")) {
            sp.edit().putBoolean("initialized", true).apply();
            VyronAlarmReceiver.scheduleAlarm(this, 7, 0, "Vyron · পড়াশোনার সময় (HSC Commerce)", false);
        }

        webView = new WebView(this);
        setContentView(webView);

        WebSettings s = webView.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setDatabaseEnabled(true);
        s.setAllowFileAccess(true);
        s.setAllowContentAccess(true);
        s.setBuiltInZoomControls(false);
        s.setDisplayZoomControls(false);
        s.setCacheMode(WebSettings.LOAD_DEFAULT);
        s.setTextZoom(100);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            s.setMixedContentMode(WebSettings.MIXED_CONTENT_COMPATIBILITY_MODE);
        }

        webView.addJavascriptInterface(new VyronBridge(this), "VyronAndroid");
        webView.setWebChromeClient(new WebChromeClient());
        webView.setWebViewClient(new WebViewClient() {
            @Override
            public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                Uri uri = request.getUrl();
                if (uri != null && ("http".equalsIgnoreCase(uri.getScheme()) || "https".equalsIgnoreCase(uri.getScheme()))) {
                    openInBrowser(uri.toString());
                    return true;
                }
                return false;
            }

            @SuppressWarnings("deprecation")
            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                if (url != null && (url.startsWith("http://") || url.startsWith("https://"))) {
                    openInBrowser(url);
                    return true;
                }
                return false;
            }
        });

        // 100% bundled offline UI -> zero white-screen crash even without internet
        webView.loadUrl("file:///android_asset/index.html");
    }

    private void openInBrowser(String url) {
        try {
            Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(intent);
        } catch (Exception ignored) {
        }
    }

    @Override
    public void onBackPressed() {
        if (webView != null && webView.canGoBack()) {
            webView.goBack();
        } else {
            super.onBackPressed();
        }
    }

    private class VyronBridge {
        private final Context ctx;
        VyronBridge(Context ctx) { this.ctx = ctx.getApplicationContext(); }

        @JavascriptInterface
        public void scheduleDailyAlarm(int hour, int minute, String label) {
            String safeLabel = (label == null || label.trim().isEmpty())
                    ? "Vyron · পড়াশোনার সময় (HSC Commerce)" : label.trim();
            VyronAlarmReceiver.scheduleAlarm(ctx, hour, minute, safeLabel, false);
        }

        @JavascriptInterface
        public void cancelDailyAlarm() {
            VyronAlarmReceiver.cancelAlarm(ctx);
        }

        @JavascriptInterface
        public void testNotification(String label) {
            String safeLabel = (label == null || label.trim().isEmpty())
                    ? "Vyron · পড়াশোনার সময় (HSC Commerce)" : label.trim();
            VyronAlarmReceiver.showNotification(ctx, "Vyron · ৭:০০", safeLabel);
        }

        @JavascriptInterface
        public void openExternal(String url) {
            openInBrowser(url);
        }

        @JavascriptInterface
        public boolean isOnline() {
            try {
                ConnectivityManager cm = (ConnectivityManager) ctx.getSystemService(Context.CONNECTIVITY_SERVICE);
                if (cm == null) return false;
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
                    Network net = cm.getActiveNetwork();
                    if (net == null) return false;
                    NetworkCapabilities caps = cm.getNetworkCapabilities(net);
                    return caps != null && caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET);
                } else {
                    @SuppressWarnings("deprecation")
                    NetworkInfo info = cm.getActiveNetworkInfo();
                    return info != null && info.isConnected();
                }
            } catch (Exception e) {
                return false;
            }
        }
    }
}
