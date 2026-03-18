package org.chromium.chrome.browser.sovereignty;

import org.chromium.components.prefs.PrefService;
import org.chromium.components.tor.TorJniBridge;

import org.json.JSONArray;
import org.json.JSONObject;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;

final class SovereigntyRuntimeBridge {
    static final String NATIVE_TOR_ENABLED = "sovereignty.tor.enabled";
    static final String NATIVE_TOR_STATUS = "sovereignty.tor.status";
    static final String NATIVE_TOR_SOCKS_PORT = "sovereignty.tor.socks_port";
    static final String NATIVE_TOR_CONTROL_PORT = "sovereignty.tor.control_port";
    static final String NATIVE_IPFS_DNSLINK_FALLBACK =
            "sovereignty.ipfs.dnslink.fallback_to_gateway";
    static final String NATIVE_IPFS_DISCOVERY_HTTP = "sovereignty.ipfs.discovery.http";
    static final String NATIVE_LOG_JSON = "sovereignty.log_json";

    static final class ActivityEntry {
        final String source;
        final String message;
        final String time;

        ActivityEntry(String source, String message, String time) {
            this.source = source;
            this.message = message;
            this.time = time;
        }
    }

    static final class TorState {
        final boolean enabled;
        final String status;
        final int socksPort;
        final int controlPort;
        final boolean bridgeRunning;

        TorState(boolean enabled, String status, int socksPort, int controlPort, boolean bridgeRunning) {
            this.enabled = enabled;
            this.status = status;
            this.socksPort = socksPort;
            this.controlPort = controlPort;
            this.bridgeRunning = bridgeRunning;
        }
    }

    static final class IpfsState {
        final boolean dnslinkFallback;
        final boolean discoveryHttp;

        IpfsState(boolean dnslinkFallback, boolean discoveryHttp) {
            this.dnslinkFallback = dnslinkFallback;
            this.discoveryHttp = discoveryHttp;
        }
    }

    private SovereigntyRuntimeBridge() {}

    static TorState getTorState(PrefService prefs) {
        boolean enabled = prefs.getBoolean(NATIVE_TOR_ENABLED);
        String status = prefs.getString(NATIVE_TOR_STATUS);
        int socksPort = prefs.getInteger(NATIVE_TOR_SOCKS_PORT);
        int controlPort = prefs.getInteger(NATIVE_TOR_CONTROL_PORT);

        TorJniBridge bridge = TorJniBridge.getInstance();
        boolean bridgeRunning = bridge.isRunning();
        if (bridgeRunning && socksPort == 0) {
            socksPort = bridge.getSocksPort();
        }
        return new TorState(enabled, status, socksPort, controlPort, bridgeRunning);
    }

    static IpfsState getIpfsState(PrefService prefs) {
        return new IpfsState(
                prefs.getBoolean(NATIVE_IPFS_DNSLINK_FALLBACK),
                prefs.getBoolean(NATIVE_IPFS_DISCOVERY_HTTP));
    }

    static List<ActivityEntry> getRecentActivity(PrefService prefs, List<String> sources, int limit) {
        List<ActivityEntry> activity = new ArrayList<>();
        String json = prefs.getString(NATIVE_LOG_JSON);
        if (json == null || json.isEmpty()) {
            return activity;
        }

        try {
            JSONArray entries = new JSONArray(json);
            for (int i = entries.length() - 1; i >= 0 && activity.size() < limit; i--) {
                JSONObject entry = entries.getJSONObject(i);
                String source = entry.optString("src", "");
                if (!sources.contains(source)) {
                    continue;
                }
                activity.add(new ActivityEntry(
                        source,
                        entry.optString("msg", ""),
                        formatTimestamp(entry.optDouble("ts", 0))));
            }
        } catch (Exception ignored) {
        }
        return activity;
    }

    static String joinActivitySummary(List<ActivityEntry> entries) {
        if (entries.isEmpty()) {
            return "";
        }
        StringBuilder summary = new StringBuilder();
        for (ActivityEntry entry : entries) {
            if (summary.length() > 0) {
                summary.append('\n');
            }
            if (!entry.time.isEmpty()) {
                summary.append(entry.time).append(' ');
            }
            if (!entry.source.isEmpty()) {
                summary.append('[').append(entry.source).append("] ");
            }
            summary.append(entry.message);
        }
        return summary.toString();
    }

    private static String formatTimestamp(double ts) {
        if (ts <= 0) {
            return "";
        }
        Date date = new Date((long) (ts * 1000));
        return new SimpleDateFormat("HH:mm:ss", Locale.getDefault()).format(date);
    }
}
