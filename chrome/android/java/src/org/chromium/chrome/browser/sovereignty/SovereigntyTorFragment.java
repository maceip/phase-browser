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
import org.chromium.components.tor.TorJniBridge;
import org.chromium.components.user_prefs.UserPrefs;

import java.util.Arrays;

/** Fragment containing Tor settings within Sovereignty. */
@NullMarked
public class SovereigntyTorFragment extends ChromeBaseSettingsFragment
        implements Preference.OnPreferenceChangeListener, TorJniBridge.Listener {
    private static final String PREF_TOR_ENABLED = "tor_enabled";
    private static final String PREF_TOR_STATUS = "tor_status";
    private static final String PREF_TOR_SOCKS_PORT = "tor_socks_port";
    private static final String PREF_TOR_CONTROL_PORT = "tor_control_port";
    private static final String PREF_TOR_RUNTIME = "tor_runtime";
    private static final String PREF_TOR_ACTIVITY_LOG = "tor_activity_log";

    private final ObservableSupplierImpl<String> mPageTitle = new ObservableSupplierImpl<>();
    private @Nullable Handler mHandler;
    private final Runnable mRefreshRunnable = this::updateTorStatus;
    private static final int REFRESH_INTERVAL_MS = 2000;

    @Override
    public void onCreatePreferences(@Nullable Bundle savedInstanceState, @Nullable String rootKey) {
        SettingsUtils.addPreferencesFromResource(this, R.xml.sovereignty_tor_preferences);
        mPageTitle.set(getString(R.string.sovereignty_tor_title));

        ChromeSwitchPreference torToggle =
                (ChromeSwitchPreference) findPreference(PREF_TOR_ENABLED);
        if (torToggle != null) {
            torToggle.setOnPreferenceChangeListener(this);
            torToggle.setChecked(
                    getPrefService().getBoolean(SovereigntyRuntimeBridge.NATIVE_TOR_ENABLED));
        }

        // Show Tor version.
        String version = TorJniBridge.getInstance().getVersion();
        Preference statusPref = findPreference(PREF_TOR_STATUS);
        if (statusPref != null && version != null && !version.isEmpty()) {
            statusPref.setTitle(getString(R.string.sovereignty_tor_status) + " (" + version + ")");
        }

        updateTorStatus();
    }

    @Override
    public void onResume() {
        super.onResume();
        TorJniBridge.getInstance().setListener(this);
        mHandler = new Handler(Looper.getMainLooper());
        scheduleRefresh();
    }

    @Override
    public void onPause() {
        super.onPause();
        TorJniBridge.getInstance().setListener(null);
        if (mHandler != null) {
            mHandler.removeCallbacks(mRefreshRunnable);
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        if (PREF_TOR_ENABLED.equals(preference.getKey())) {
            boolean enabled = (boolean) newValue;
            getPrefService().setBoolean(SovereigntyRuntimeBridge.NATIVE_TOR_ENABLED, enabled);
            Preference statusPref = findPreference(PREF_TOR_STATUS);
            if (statusPref != null && enabled) {
                statusPref.setSummary(R.string.sovereignty_tor_waiting_for_service);
            }
            if (mHandler != null) {
                mHandler.postDelayed(this::updateTorStatus, 500);
            }
            return true;
        }
        return false;
    }

    // --- TorJniBridge.Listener callbacks (called on UI thread) ---

    @Override
    public void onTorBootstrapProgress(int percent) {
        Preference statusPref = findPreference(PREF_TOR_STATUS);
        if (statusPref != null) {
            statusPref.setSummary("Connecting\u2026 " + percent + "%");
        }
    }

    @Override
    public void onTorReady(int socksPort, int controlPort) {
        updateTorStatus();
    }

    @Override
    public void onTorStopped() {
        updateTorStatus();
    }

    @Override
    public void onTorError(String message) {
        Preference statusPref = findPreference(PREF_TOR_STATUS);
        if (statusPref != null) {
            statusPref.setSummary("Error: " + message);
        }
    }

    private void updateTorStatus() {
        PrefService prefs = getPrefService();

        SovereigntyRuntimeBridge.TorState state = SovereigntyRuntimeBridge.getTorState(prefs);

        Preference statusPref = findPreference(PREF_TOR_STATUS);
        if (statusPref != null) {
            statusPref.setSummary(getStatusDisplay(state.enabled, state.status, state.bridgeRunning));
        }

        Preference socksPortPref = findPreference(PREF_TOR_SOCKS_PORT);
        if (socksPortPref != null) {
            socksPortPref.setSummary(
                    state.socksPort > 0 ? String.valueOf(state.socksPort) : "\u2014");
        }

        Preference controlPortPref = findPreference(PREF_TOR_CONTROL_PORT);
        if (controlPortPref != null) {
            controlPortPref.setSummary(
                    state.controlPort > 0 ? String.valueOf(state.controlPort) : "\u2014");
        }

        Preference runtimePref = findPreference(PREF_TOR_RUNTIME);
        if (runtimePref != null) {
            runtimePref.setSummary(
                    buildRuntimeSummary(state.enabled, state.status, state.bridgeRunning));
        }

        Preference activityPref = findPreference(PREF_TOR_ACTIVITY_LOG);
        if (activityPref != null) {
            String summary =
                    SovereigntyRuntimeBridge.joinActivitySummary(
                            SovereigntyRuntimeBridge.getRecentActivity(
                                    prefs, Arrays.asList("tor", "system"), 5));
            activityPref.setSummary(summary.isEmpty()
                            ? getString(R.string.sovereignty_activity_log_empty)
                            : summary);
        }

        scheduleRefresh();
    }

    private String getStatusDisplay(boolean enabled, String status, boolean bridgeRunning) {
        if (enabled && !bridgeRunning
                && (status == null || status.isEmpty() || "not_started".equals(status))) {
            return getString(R.string.sovereignty_tor_waiting_for_service);
        }
        if (status == null || status.isEmpty() || "not_started".equals(status)) {
            return "Not started";
        }
        if ("running".equals(status)) return "Connected";
        if ("starting".equals(status)) return "Starting\u2026";
        if ("failed".equals(status)) return "Failed";
        if ("stopped".equals(status)) return "Stopped";
        if ("disabled".equals(status)) return "Disabled";
        if (status.startsWith("bootstrapping")) return "Connecting\u2026 " + status;
        return status;
    }

    private String buildRuntimeSummary(boolean enabled, String status, boolean bridgeRunning) {
        String prefState =
                getString(enabled ? R.string.sovereignty_tor_runtime_enabled
                                  : R.string.sovereignty_tor_runtime_disabled);
        String serviceState = getStatusDisplay(enabled, status, bridgeRunning);
        String bridgeState =
                getString(bridgeRunning ? R.string.sovereignty_tor_runtime_running
                                        : R.string.sovereignty_tor_runtime_stopped);
        return getString(
                R.string.sovereignty_tor_runtime_summary, prefState, serviceState, bridgeState);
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
