package com.twinx.util

import android.os.Build

object DeviceInfo {
    val deviceName: String
        get() = Build.MODEL

    val androidVersion: String
        get() = Build.VERSION.RELEASE

    val isRooted: Boolean
        get() {
            // Simple root check
            return try {
                Runtime.getRuntime().exec("su").waitFor() == 0
            } catch (e: Exception) {
                false
            }
        }
}
