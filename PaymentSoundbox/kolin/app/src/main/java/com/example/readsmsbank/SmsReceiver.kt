package com.example.readsmsbank

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.provider.Telephony
import android.telephony.SmsMessage
import android.util.Log
import android.widget.Toast
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.GlobalScope
import kotlinx.coroutines.launch

class SmsReceiver : BroadcastReceiver() {
    // สร้างลิสต์ชื่อธนาคารที่ต้องการกรอง
    private val bankNames = listOf(
        "027777777",         // ธนาคารไทยพาณิชย์
        "KBank",       // ธนาคารกสิกรไทย
        "KTB",         // ธนาคารกรุงไทย
        "BBL",         // ธนาคารกรุงเทพ
        "BAAC",        // ธนาคารเพื่อการเกษตรและสหกรณ์การเกษตร
        "CIMB",        // ธนาคารซีไอเอ็มบี ไทย
        "Krungsri",    // ธนาคารกรุงศรีอยุธยา
        "UOB",         // ธนาคารยูโอบี
        "TMB",         // ธนาคารทหารไทย
        "LHBank",      // ธนาคารแลนด์ แอนด์ เฮ้าส์
        "ICBC",        // ธนาคารไอซีบีซี
        "+66617985453" // ตัวอย่างหมายเลขที่เกี่ยวข้อง
    )

    override fun onReceive(context: Context, intent: Intent) {
        if (Telephony.Sms.Intents.SMS_RECEIVED_ACTION == intent.action) {
            val pdus = intent.extras?.get("pdus") as Array<*>
            val messages = pdus.map {
                SmsMessage.createFromPdu(it as ByteArray)
            }

            for (smsMessage in messages) {
                val sender = smsMessage.originatingAddress ?: "Unknown"
                val messageBody = smsMessage.messageBody ?: "No message"

                // ถ้ามีคำว่า "ถอน/โอน" ให้ return ออกจาก loop นี้
                if (messageBody.contains("ถอน/โอน", ignoreCase = true)) {
                    return
                }

                // ตรวจสอบว่าข้อความมาจากธนาคาร
                if (bankNames.any {
                        sender.contains(
                            it,
                            ignoreCase = true
                        )
                    } || bankNames.any { messageBody.contains(it, ignoreCase = true) }) {
                    val head = messageBody.substringBefore("จาก")
                    val result = head.substringAfter(" ")

                    // ส่งข้อมูลไปยัง MainActivity
                    val smsIntent = Intent("com.example.readsmsbank.SMS_RECEIVED")
                    smsIntent.putExtra("sender", sender)
                    smsIntent.putExtra("message", result)
                    context.sendBroadcast(smsIntent)

                    // ใช้ Coroutine เพื่อทำงานใน background thread
                    GlobalScope.launch(Dispatchers.IO) {
                        val client = OkHttpClient()
                        val mediaType = "application/json".toMediaType()
                        val body = "{\r\n    \"price\":\"${result}\"\r\n}".toRequestBody(mediaType)
                        val request = Request.Builder()
                            .url("https://school.devcm.info/resive")
                            .post(body)
                            .addHeader("Content-Type", "application/json")
                            .build()

                        try {
                            client.newCall(request).execute()
                            Log.d("SmsReceiver", "Data sent successfully")
                        } catch (e: Exception) {
                            Log.e("SmsReceiver", "Error sending data", e)
                        }
                    }

                    // ใช้ Toast เพื่อแจ้งว่า BroadcastReceiver ได้ทำงานแล้ว
                    Toast.makeText(
                        context,
                        "BroadcastReceiver working for SMS from $sender",
                        Toast.LENGTH_SHORT
                    ).show()
                }
            }
        }
    }
}
