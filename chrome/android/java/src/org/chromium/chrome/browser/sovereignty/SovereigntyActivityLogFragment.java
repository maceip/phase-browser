// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

package org.chromium.chrome.browser.sovereignty;

import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import org.chromium.base.supplier.ObservableSupplier;
import org.chromium.base.supplier.ObservableSupplierImpl;
import org.chromium.build.annotations.NullMarked;
import org.chromium.build.annotations.Nullable;
import org.chromium.chrome.R;
import org.chromium.chrome.browser.settings.ChromeBaseSettingsFragment;
import org.chromium.components.browser_ui.settings.SettingsFragment.AnimationType;
import org.chromium.components.prefs.PrefService;
import org.chromium.components.user_prefs.UserPrefs;

import org.json.JSONArray;
import org.json.JSONObject;

import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

@NullMarked
public class SovereigntyActivityLogFragment extends ChromeBaseSettingsFragment {
    private static final String PREF_LOG_JSON = "sovereignty.log_json";
    private final ObservableSupplierImpl<String> mPageTitle = new ObservableSupplierImpl<>();
    private @Nullable LinearLayout mLogContainer;
    private @Nullable TextView mEmptyText;
    private @Nullable Handler mHandler;
    private final Runnable mRefreshRunnable = this::refreshLog;
    private static final int REFRESH_INTERVAL_MS = 3000;
    private @Nullable String mLastJson;

    @Override
    public void onCreatePreferences(@Nullable Bundle savedInstanceState, @Nullable String rootKey) {
        mPageTitle.set(getString(R.string.sovereignty_activity_log_title));
    }

    @Override
    public @Nullable View onCreateView(
            LayoutInflater inflater, @Nullable ViewGroup container,
            @Nullable Bundle savedInstanceState) {
        Context ctx = requireContext();
        ScrollView scrollView = new ScrollView(ctx);
        scrollView.setFillViewport(true);

        LinearLayout root = new LinearLayout(ctx);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dpToPx(16);
        root.setPadding(pad, pad, pad, pad);

        mEmptyText = new TextView(ctx);
        mEmptyText.setText(R.string.sovereignty_activity_log_empty);
        mEmptyText.setPadding(0, dpToPx(32), 0, 0);
        mEmptyText.setTextAlignment(View.TEXT_ALIGNMENT_CENTER);
        root.addView(mEmptyText);

        mLogContainer = new LinearLayout(ctx);
        mLogContainer.setOrientation(LinearLayout.VERTICAL);
        root.addView(mLogContainer);

        scrollView.addView(root);
        return scrollView;
    }

    @Override
    public void onResume() {
        super.onResume();
        mLastJson = null;
        mHandler = new Handler(Looper.getMainLooper());
        refreshLog();
    }

    @Override
    public void onPause() {
        super.onPause();
        if (mHandler != null) {
            mHandler.removeCallbacks(mRefreshRunnable);
        }
    }

    private void refreshLog() {
        if (mLogContainer == null || mEmptyText == null) return;

        String json = "[]";
        try {
            PrefService prefs = UserPrefs.get(getProfile());
            json = prefs.getString(PREF_LOG_JSON);
            if (json == null || json.isEmpty()) json = "[]";
        } catch (Exception e) {
            // Profile may not be loaded yet.
        }

        // Skip rebuild if data hasn't changed.
        if (json.equals(mLastJson)) {
            scheduleRefresh();
            return;
        }
        mLastJson = json;

        mLogContainer.removeAllViews();

        try {
            JSONArray entries = new JSONArray(json);
            mEmptyText.setVisibility(entries.length() == 0 ? View.VISIBLE : View.GONE);

            for (int i = entries.length() - 1; i >= 0; i--) {
                JSONObject entry = entries.getJSONObject(i);
                double ts = entry.optDouble("ts", 0);
                String src = entry.optString("src", "");
                String lvl = entry.optString("lvl", "info");
                String msg = entry.optString("msg", "");

                TextView tv = new TextView(requireContext());
                tv.setTextSize(11);
                tv.setTypeface(android.graphics.Typeface.MONOSPACE);
                tv.setPadding(0, dpToPx(2), 0, dpToPx(2));

                String time = formatTimestamp(ts);
                tv.setText(String.format("%s [%s] %s", time, src, msg));

                // Use theme-appropriate colors via alpha.
                switch (lvl) {
                    case "error":
                        tv.setTextColor(0xFFCC0000);
                        break;
                    case "warn":
                        tv.setTextColor(0xFFCC8800);
                        break;
                    default:
                        // Use default text color from theme.
                        break;
                }
                mLogContainer.addView(tv);
            }
        } catch (Exception e) {
            mEmptyText.setVisibility(View.VISIBLE);
        }

        scheduleRefresh();
    }

    private void scheduleRefresh() {
        if (mHandler != null) {
            mHandler.removeCallbacks(mRefreshRunnable);
            mHandler.postDelayed(mRefreshRunnable, REFRESH_INTERVAL_MS);
        }
    }

    private String formatTimestamp(double ts) {
        if (ts <= 0) return "";
        Date d = new Date((long) (ts * 1000));
        return new SimpleDateFormat("HH:mm:ss", Locale.getDefault()).format(d);
    }

    private int dpToPx(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density);
    }

    @Override
    public @AnimationType int getAnimationType() {
        return AnimationType.PROPERTY;
    }

    @Override
    public ObservableSupplier<String> getPageTitle() {
        return mPageTitle;
    }
}
