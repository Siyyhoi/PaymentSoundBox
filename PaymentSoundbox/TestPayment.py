import socket
import json
import time

def send_udp_message(price, target_ip='255.255.255.255', port=8888):
    """ส่ง UDP message ไปยัง ESP32"""
    try:
        # สร้าง UDP socket
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        sock.settimeout(1)  # ตั้ง timeout
        
        # สร้างข้อมูล
        data = {"price": str(price)}
        message = json.dumps(data)
        message_bytes = message.encode('utf-8')
        
        print(f"📤 Sending to {target_ip}:{port}")
        print(f"Message: {message}")
        
        # ส่งข้อมูล
        sock.sendto(message_bytes, (target_ip, port))
        print("✅ Message sent successfully!")
        
        sock.close()
        return True
        
    except Exception as e:
        print(f"❌ Error: {e}")
        return False

def main():
    print("=== UDP Sound Box Tester ===")
    print("ESP32 IP: 192.168.1.15")
    print("Port: 8888")
    print("=" * 40)
    
    while True:
        print("\nเลือกวิธีส่ง:")
        print("1. Broadcast (255.255.255.255)")
        print("2. Direct IP (192.168.1.15)")
        print("3. Exit")
        
        choice = input("เลือก: ")
        
        if choice == "3":
            break
            
        if choice in ["1", "2"]:
            target_ip = '255.255.255.255' if choice == "1" else '192.168.1.15'
            
            price = input("ใส่จำนวนเงิน: ")
            if price.lower() == 'exit':
                break
                
            success = send_udp_message(price, target_ip)
            
            if success:
                print("🔄 Waiting for ESP32 response...")
                time.sleep(2)  # รอ ESP32 ตอบสนอง
            else:
                print("❌ Failed to send message")

if __name__ == "__main__":
    main()