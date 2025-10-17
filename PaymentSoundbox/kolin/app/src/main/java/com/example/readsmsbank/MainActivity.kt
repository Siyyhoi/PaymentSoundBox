package com.example.readsmsbank

import android.annotation.SuppressLint
import android.os.Bundle
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.Manifest.permission
import android.content.pm.PackageManager
import android.util.Log
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.GlobalScope
import kotlinx.coroutines.launch
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody

class MainActivity : AppCompatActivity() {

    private lateinit var smsRecyclerView: RecyclerView
    private lateinit var smsAdapter: SmsAdapter
    private val smsList = mutableListOf<SmsMessage>()

    private val SMS_PERMISSION_REQUEST_CODE = 1

    @SuppressLint("UnspecifiedRegisterReceiverFlag")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        val serviceIntent = Intent(this, SmsBackgroundService::class.java)
        startService(serviceIntent)

        // ตรวจสอบสิทธิ์การเข้าถึง SMS
        if (ContextCompat.checkSelfPermission(this, permission.READ_SMS) != PackageManager.PERMISSION_GRANTED ||
            ContextCompat.checkSelfPermission(this, permission.RECEIVE_SMS) != PackageManager.PERMISSION_GRANTED) {
            ActivityCompat.requestPermissions(this, arrayOf(permission.READ_SMS, permission.RECEIVE_SMS), SMS_PERMISSION_REQUEST_CODE)
        }



        smsRecyclerView = findViewById(R.id.recyclerView)
        smsRecyclerView.layoutManager = LinearLayoutManager(this)

        smsAdapter = SmsAdapter(smsList)
        smsRecyclerView.adapter = smsAdapter

        val filter = IntentFilter("com.example.readsmsbank.SMS_RECEIVED")
        registerReceiver(smsReceiver, filter)

    }

    private val smsReceiver = object : BroadcastReceiver() {
        @SuppressLint("NotifyDataSetChanged")
        override fun onReceive(context: Context?, intent: Intent?) {
            val sender = intent?.getStringExtra("sender") ?: "Unknown"
            val message = intent?.getStringExtra("message") ?: "No message"

            // เพิ่มข้อความใหม่ใน List
            smsList.add(SmsMessage(sender, message))

            // อัปเดต RecyclerView
            smsAdapter.notifyDataSetChanged()
        }
    }

    // ตรวจสอบผลลัพธ์จากการขอ permission
    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)

        if (requestCode == SMS_PERMISSION_REQUEST_CODE) {
            if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                // สิทธิ์ได้รับการอนุมัติแล้ว
                Toast.makeText(this, "Permission granted", Toast.LENGTH_SHORT).show()
            } else {
                // สิทธิ์ไม่ได้รับการอนุมัติ
                Toast.makeText(this, "Permission denied", Toast.LENGTH_SHORT).show()
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        unregisterReceiver(smsReceiver)
    }
}