const express = require("express");
const app = express();
const cors = require("cors");
const PROT = 21001;
const mqtt = require("mqtt");

const brokerUrl = "mqtt://203.159.93.65";
const options = {
    username: "devcm",
    password: "Qwerty@1234",
};

// สร้าง MQTT client โดยใช้ URL ของ broker และ options ที่กำหนด
const client = mqtt.connect(brokerUrl, options);

app.use(cors());
app.use(express.json());

// Event handler เมื่อ client เชื่อมต่อกับ broker สำเร็จ
client.on("connect", () => {
    console.log("Connected to MQTT broker");

    // Subscribe to the MQTT topic
    const topic = "/start";
    client.subscribe(topic, (err) => {
        if (err) {
            console.error(`Failed to subscribe to topic: ${topic}`, err);
            return;
        }
        console.log(`Subscribed to topic: ${topic}`);
    });
    client.subscribe("/sms", (err) => {
        if (err) {
            console.error(`Failed to subscribe to topic: ${topic}`, err);
            return;
        }
        console.log(`Subscribed to topic: ${topic}`);
    });
});

// เมื่อมีข้อความจาก MQTT Broker
client.on("message", (topic, message) => {
    console.log("Received message:");
    console.log("Topic:", topic);
    console.log("Message:", message.toString());

    if (topic === "/sms") {
        // คุณสามารถเพิ่มการประมวลผลข้อความที่ได้รับจาก MQTT ที่นี่
        // ตัวอย่างการส่งข้อความกลับไปยัง MQTT
        const responseMessage = { status: "received", topic: "/start", message: message.toString() };
        client.publish("/response", JSON.stringify(responseMessage), (err) => {
            if (err) {
                console.error("Error publishing message:", err);
            } else {
                console.log("Message successfully published to /response");
            }
        });
    }
});

// Event handler เมื่อเกิด error
client.on("error", (err) => {
    console.error("Connection error:", err);
    client.end();
});

// Event handler เมื่อ client ตัดการเชื่อมต่อ
client.on("close", () => {
    console.log("Disconnected from MQTT broker");
});

app.post("/resive", (req, res) => {
    try {
        const price = req.body.price
        const ref_code = Date.now();
        var d = new Date(ref_code);
        var date_now =
            ("00" + d.getDate()).slice(-2) +
            "/" +
            ("00" + (d.getMonth() + 1)).slice(-2) +
            "/" +
            d.getFullYear();
        var time_now =
            ("00" + d.getHours()).slice(-2) +
            ":" +
            ("00" + d.getMinutes()).slice(-2) +
            ":" +
            ("00" + d.getSeconds()).slice(-2);

        // ส่งข้อมูลไปยัง MQTT
        const topicPush = "/sms";
        const message = {
            price: price,
        };
        client.publish(topicPush, JSON.stringify(message), (err) => {
            if (err) {
                console.error("Error publishing message:", err);
            } else {
                console.log("Message successfully published to /alert");
            }
        });

        res.send({
            title: "Welcome to smart home devcm API",
            day_now: date_now,
            time_now: time_now,
        });
    } catch (error) {
        console.error("Error in / route:", error);
        res.status(500).send({ error: "An error occurred" });
    }
});

app.listen(PROT, () => {
    console.log("Yey, your server is running on port " + PROT);
});
