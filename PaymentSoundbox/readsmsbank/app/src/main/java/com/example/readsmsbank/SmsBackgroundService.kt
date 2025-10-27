package com.example.readsmsbank

import android.app.*
import android.content.Intent
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import android.util.Log

class SmsBackgroundService : Service() {

    override fun onCreate() {
        super.onCreate()
        Log.d("SmsBackgroundService", "Service started")
        createNotificationChannel()
        startForeground(1, getNotification())
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        Log.d("SmsBackgroundService", "Service running...")
        return START_STICKY
    }

    override fun onDestroy() {
        super.onDestroy()
        Log.d("SmsBackgroundService", "Service stopped")
    }

    override fun onBind(intent: Intent?): IBinder? {
        return null
    }

    private fun createNotificationChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                "sms_service_channel",
                "SMS Service",
                NotificationManager.IMPORTANCE_LOW
            )
            val manager = getSystemService(NotificationManager::class.java)
            manager?.createNotificationChannel(channel)
        }
    }

    private fun getNotification(): Notification {
        val notificationIntent = Intent(this, MainActivity::class.java)
        val pendingIntent = PendingIntent.getActivity(this, 0, notificationIntent, PendingIntent.FLAG_IMMUTABLE)

        return NotificationCompat.Builder(this, "sms_service_channel") // ✅ ใช้ NotificationCompat.Builder
            .setContentTitle("SMS Background Service")
            .setContentText("กำลังทำงาน...")
            .setSmallIcon(R.drawable.ic_launcher_foreground) // ✅ ไอคอนต้องมีใน drawable
            .setContentIntent(pendingIntent)
            .setPriority(NotificationCompat.PRIORITY_LOW) // ✅ ใช้ priority สำหรับ Android < 8.0
            .build()
    }
}
