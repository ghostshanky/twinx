package com.twinx.root

import java.io.DataOutputStream

object RootShell {
    private var process: Process? = null
    private var output: DataOutputStream? = null

    fun init(): Boolean {
        return try {
            process = Runtime.getRuntime().exec("su")
            output = DataOutputStream(process!!.outputStream)
            true
        } catch (e: Exception) {
            false
        }
    }

    fun exec(cmd: String) {
        output?.apply {
            writeBytes("$cmd\n")
            flush()
        }
    }

    fun close() {
        output?.writeBytes("exit\n")
        output?.flush()
        process?.destroy()
    }
}
