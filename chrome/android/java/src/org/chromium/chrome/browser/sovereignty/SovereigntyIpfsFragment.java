// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

package org.chromium.chrome.browser.sovereignty;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;

import androidx.preference.Preference;

import org.chromium.base.supplier.ObservableSupplier;
import org.chromium.base.supplier.ObservableSupplierImpl;
import org.chromium.build.annotations.NullMarked;
import org.chromium.build.annotations.Nullable;
import org.chromium.chrome.R;
import org.chromium.chrome.browser.settings.ChromeBaseSettingsFragment;
import org.chromium.components.browser_ui.settings.ChromeSwitchPreference;
import org.chromium.components.browser_ui.settings.SettingsUtils;
import org.chromium.components.browser_ui.settings.SettingsFragment.AnimationType;
import org.chromium.components.prefs.PrefService;
import org.chromium.components.user_prefs.UserPrefs;

import java.util.Collections;

/** Fragment containing IPFS settings within Sovereignty. */
@NullMarked
public class SovereigntyIpfsFragment extends ChromeBaseSettingsFragment
        implements Preference.OnPreferenceChangeListener {
    private static final String PREF_DNSLINK_FALLBACK = "ipfs_dnslink_fallback";
    private static final String PREF_DISCOVERY_HTTP = "ipfs_discovery_http";
    private static final String PREF_ACTIVITY_LOG = "ipfs_activity_log";

    private final ObservableSupplierImpl<String> mPageTitle = new ObservableSupplierImpl<>();
    private @Nullable Handler mHandler;
    private final Runnable mRefreshRunnable = this::updateActivityLog;
    private static final int REFRESH_INTERVAL_MS = 2000;

    @Override
    public void onCreatePreferences(@Nullable Bundle savedInstanceState, @Nullable String rootKey) {
        SettingsUtils.addPreferencesFromResource(this, R.xml.sovereignty_ipfs_preferences);
        mPageTitle.set(getString(R.string.sovereignty_ipfs_title));

        PrefService prefs = getPrefService();

        ChromeSwitchPreference dnslinkPref =
                (ChromeSwitchPreference) findPreference(PREF_DNSLINK_FALLBACK);
        if (dnslinkPref != null) {
            dnslinkPref.setChecked(
                    prefs.getBoolean(SovereigntyRuntimeBridge.NATIVE_IPFS_DNSLINK_FALLBACK));
            dnslinkPref.setOnPreferenceChangeListener(this);
        }

        ChromeSwitchPreference discoveryPref =
                (ChromeSwitchPreference) findPreference(PREF_DISCOVERY_HTTP);
        if (discoveryPref != null) {
            discoveryPref.setChecked(
                    prefs.getBoolean(SovereigntyRuntimeBridge.NATIVE_IPFS_DISCOVERY_HTTP));
            discoveryPref.setOnPreferenceChangeListener(this);
        }

        updateActivityLog();
    }

    @Override
    public void onResume() {
        super.onResume();
        mHandler = new Handler(Looper.getMainLooper());
        scheduleRefresh();
    }

    @Override
    public void onPause() {
        super.onPause();
        if (mHandler != null) {
            mHandler.removeCallbacks(mRefreshRunnable);
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        PrefService prefs = getPrefService();
        String key = preference.getKey();
        if (PREF_DNSLINK_FALLBACK.equals(key)) {
            prefs.setBoolean(SovereigntyRuntimeBridge.NATIVE_IPFS_DNSLINK_FALLBACK,
                    (boolean) newValue);
            return true;
        }
        if (PREF_DISCOVERY_HTTP.equals(key)) {
            prefs.setBoolean(SovereigntyRuntimeBridge.NATIVE_IPFS_DISCOVERY_HTTP,
                    (boolean) newValue);
            return true;
        }
        return false;
    }

    private void updateActivityLog() {
        Preference activityPref = findPreference(PREF_ACTIVITY_LOG);
        if (activityPref != null) {
            String summary =
                    SovereigntyRuntimeBridge.joinActivitySummary(
                            SovereigntyRuntimeBridge.getRecentActivity(
                                    getPrefService(), Collections.singletonList("ipfs"), 5));
            activityPref.setSummary(summary.isEmpty()
                            ? getString(R.string.sovereignty_activity_log_empty)
                            : summary);
        }
        scheduleRefresh();
    }

    private void scheduleRefresh() {
        if (mHandler != null) {
            mHandler.removeCallbacks(mRefreshRunnable);
            mHandler.postDelayed(mRefreshRunnable, REFRESH_INTERVAL_MS);
        }
    }

    private PrefService getPrefService() {
        return UserPrefs.get(getProfile());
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
