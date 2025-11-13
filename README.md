# Tenergy32Hub Wind Speed Project

รายละเอียดโปรเจกต์และคำอธิบายการทำงานของโค้ด (ภาษาไทย)

## ภาพรวม
โปรเจกต์นี้เป็นเทมเพลตสำหรับพัฒนาโปรแกรมบนบอร์ด TENERGY32HUB (ESP32) ด้วย PlatformIO/VSCode ชื่อโฟลเดอร์ `tenergy32hub_wind_speed` ถูกออกแบบมาเพื่อนำข้อมูลความเร็วลมจากเซนเซอร์ที่เชื่อมต่อผ่าน RS485/Modbus หรืออาจปรับเป็นการนับพัลส์ได้ในอนาคต

ไฟล์หลักที่ควรดู:
- `src/main.cpp` : โปรแกรมหลัก (setup + loop + ฟังก์ชันอ่านความเร็วลม)
- `lib/tenergy32hub/` : ไลบรารีสำหรับควบคุมฮาร์ดแวร์ของบอร์ด (OLED, LED, รีเลย์, สวิตช์ ฯลฯ)
- `platformio.ini` : การตั้งค่า PlatformIO (env, พอร์ตคอนโซล)

## การทำงานหลักของโปรแกรม (สรุป)
1. เริ่มต้น Serial, watchdog (WDT) และไลบรารี `Tenergy32Hub` (object ชื่อ `mcu`) ใน `setup()`
2. แสดงข้อมูลเริ่มต้นบน OLED และสร้าง `unitName` จาก MAC address เพื่อใช้ระบุอุปกรณ์
3. ตั้งค่า RS485 (UART2) สำหรับสื่อสาร Modbus กับเซนเซอร์วัดความเร็วลม
4. ใน `loop()` เรียกฟังก์ชัน `readWindSpeed()` ทุก ๆ 1 วินาที เพื่อนำค่าจาก Modbus มาแปลงและแสดงผลทาง Serial (และสามารถแสดงบน OLED ได้)
5. โปรแกรมมีการรีเซ็ต watchdog ในทุก ๆ รอบเพื่อป้องกันการค้าง

## รายละเอียดการอ่านความเร็วลม (ตามโค้ดใน `src/main.cpp`)
- ใช้ไลบรารี `ModbusMaster` ในโหมด Modbus RTU ผ่านพอร์ต RS485 (UART2)
- ชุดตัวแปรสำคัญในโค้ด:
	- `WIND_SPEED_SENSOR_ID` = 2 (Modbus slave ID ของเซนเซอร์ความเร็วลม)
	- คำสั่งที่ส่ง: `readHoldingRegisters(0x0001, 1)` (อ่าน register ที่ 0x0001 จำนวน 1 word)
	- ผลลัพธ์ที่ได้ถูกนำมา `modbus.getResponseBuffer(0) / 10.0` (สมมติว่าเซนเซอร์ส่งค่าคูณด้วย 10 -> ค่าจริงเป็น m/s)
- ถ้าการอ่านสำเร็จ โปรแกรมจะแสดงค่าเป็น `Wind Speed: x.x m/s` ถ้าไม่สำเร็จจะแสดงรหัสข้อผิดพลาดที่ได้จาก Modbus

## พินและการต่อสายที่เกี่ยวข้อง (จากโค้ดและไลบรารี)
- RS485 (UART2) ใช้พิน RX = 27, TX = 26 (ตั้งค่าใน `main.cpp`) — ให้ต่อสายตามฮาร์ดแวร์ RS485 transceiver ที่ใช้
- OLED, I2C, และอุปกรณ์อื่น ๆ ถูกจัดการโดย `lib/tenergy32hub` ตามค่า default (SDA=21, SCL=22)
- LED, Buzzer, Switch ต่าง ๆ ควบคุมผ่านฟังก์ชันใน `tenergy32hub` library — ห้ามแก้ไขฮาร์ดแวร์โดยไม่ใช้ API ของไลบรารี

## การตั้งค่า PlatformIO และการ build/upload
1. เปิดโปรเจกต์นี้ด้วย VSCode + PlatformIO
2. ตรวจสอบ `platformio.ini` — โดยค่าเริ่มต้น environment คือ `nodemcu-32s` (ESP32) และพอร์ตคอนโซลถูกตั้งไว้ใน `monitor_port` / `upload_port`
3. เลือก environment ที่ต้องการ แล้วกด Build หรือ Upload ใน PlatformIO UI
4. คำสั่งจากเทอร์มินัล (ตัวอย่าง):

```bash
# build
platformio run

# upload (ต้องต่อบอร์ดผ่าน USB และเลือกพอร์ตให้ถูกต้อง)
platformio run --target upload

# ดู serial monitor
platformio device monitor -b 115200
```

หมายเหตุ: หากพอร์ตหรือบอร์ดแตกต่าง ให้แก้ `platformio.ini` ให้ตรงกับฮาร์ดแวร์ของคุณ

## การใช้งานและการสังเกตผล
- เมื่อบอร์ดเริ่มทำงาน จะพิมพ์ header และแสดง `unitName` ที่สร้างจาก MAC address บน Serial และ OLED
- โปรแกรมจะอ่านความเร็วลมทุก ๆ 1 วินาที และพิมพ์ค่าเป็น `Wind Speed[n]: x.x m/s` บน Serial
- หากการอ่าน Modbus ล้มเหลว โค้ดจะแสดงข้อความผิดพลาดเช่น `Response Timed Out`, `Invalid CRC` เป็นต้น

## ดีบักและข้อควรระวัง
- ตรวจสอบการเชื่อมต่อ RS485 (A/B), GND และระดับแรงดันไฟเลี้ยงก่อนทดสอบ
- ตรวจสอบค่า `WIND_SPEED_SENSOR_ID` ให้ตรงกับ Modbus slave ID ของเซนเซอร์จริง
- หากได้ `Response Timed Out` ให้เช็คความเร็วบอด (baud) ของอุปกรณ์และการตั้งค่า UART (ในโค้ดใช้ `rs485.begin(9600, SERIAL_8N1, PIN_RX, PIN_TX);`)
- Watchdog: โค้ดเปิด WDT (10 วินาที) หากโค้ดค้างหรือทำงานนานเกิน WDT จะรีเซ็ตบอร์ด — ระวัง loop ที่ทำงานหนักเกินไปโดยไม่เรียก `esp_task_wdt_reset()`

## ขยายงาน (ideas)
- หากใช้เซนเซอร์วัดลมแบบถ้วยหมุน (pulse output) แทน Modbus สามารถเปลี่ยน `readWindSpeed()` ให้ใช้ interrupt หรือ pulse counting ได้
- เพิ่มการบันทึกค่าลง SD หรือส่งผ่าน LoRa โดยใช้ API ใน `lib/tenergy32hub`

## ใบอนุญาต
โค้ดตัวอย่างนี้เป็นต้นแบบ (template) ผู้ใช้สามารถนำไปปรับแต่งได้ตามต้องการ โปรดตรวจสอบลิขสิทธิ์ของไลบรารีภายนอกที่ใช้งาน

---
ไฟล์สำคัญ: `src/main.cpp`, `lib/tenergy32hub/`, `platformio.ini`

ถ้าต้องการ ผมช่วยต่อยอดให้: เช่น แปลงการอ่านเป็นการนับพัลส์สำหรับเซนเซอร์ถ้วยหมุน (VMS-3000) หรือเพิ่มการส่งข้อมูลผ่าน LoRa ได้ครับ
