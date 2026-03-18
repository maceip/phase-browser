// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

package org.chromium.components.tor;

import org.chromium.build.annotations.NullMarked;
import org.chromium.build.annotations.Nullable;

import org.jni_zero.CalledByNative;
import org.jni_zero.JNINamespace;
import org.jni_zero.NativeMethods;

/**
 * JNI bridge for the in-process Tor client.
 *
 * On Android, Tor runs in-process via the tor_api.h embedding API rather than
 * as a child process. tor_run_main() blocks on a dedicated native thread;
 * control commands are sent over a socketpair obtained from the API.
 */
@JNINamespace("tor::android")
@NullMarked
public class TorJniBridge {
    private static @Nullable TorJniBridge sInstance;
    private @Nullable Listener mListener;

    /** Callback interface for Tor state changes. */
    public interface Listener {
        void onTorBootstrapProgress(int percent);
        void onTorReady(int socksPort, int controlPort);
        void onTorStopped();
        void onTorError(String message);
    }

    private TorJniBridge() {}

    public static TorJniBridge getInstance() {
        if (sInstance == null) {
            sInstance = new TorJniBridge();
        }
        return sInstance;
    }

    public void setListener(@Nullable Listener listener) {
        mListener = listener;
    }

    /**
     * Start Tor with the given data directory. Non-blocking — Tor runs on a
     * native background thread.
     */
    public void start(String dataDir) {
        TorJniBridgeJni.get().start(dataDir);
    }

    /** Send SIGNAL SHUTDOWN over the control socket. */
    public void stop() {
        TorJniBridgeJni.get().stop();
    }

    /** Returns true if tor_run_main() is currently executing. */
    public boolean isRunning() {
        return TorJniBridgeJni.get().isRunning();
    }

    /** Returns the SOCKS port (0 if not running). */
    public int getSocksPort() {
        return TorJniBridgeJni.get().getSocksPort();
    }

    /** Returns the Tor version string from tor_api_get_provider_version(). */
    public String getVersion() {
        return TorJniBridgeJni.get().getVersion();
    }

    // --- Callbacks from native (called on the UI thread) ---

    @CalledByNative
    private static void onBootstrapProgress(int percent) {
        TorJniBridge instance = sInstance;
        if (instance != null && instance.mListener != null) {
            instance.mListener.onTorBootstrapProgress(percent);
        }
    }

    @CalledByNative
    private static void onTorReady(int socksPort, int controlPort) {
        TorJniBridge instance = sInstance;
        if (instance != null && instance.mListener != null) {
            instance.mListener.onTorReady(socksPort, controlPort);
        }
    }

    @CalledByNative
    private static void onTorStopped() {
        TorJniBridge instance = sInstance;
        if (instance != null && instance.mListener != null) {
            instance.mListener.onTorStopped();
        }
    }

    @CalledByNative
    private static void onTorError(String message) {
        TorJniBridge instance = sInstance;
        if (instance != null && instance.mListener != null) {
            instance.mListener.onTorError(message);
        }
    }

    @NativeMethods
    interface Natives {
        void start(String dataDir);
        void stop();
        boolean isRunning();
        int getSocksPort();
        String getVersion();
    }
}
