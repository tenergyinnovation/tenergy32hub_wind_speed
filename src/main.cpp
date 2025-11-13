/***********************************************************************
 * Project      :     tenergy32hub_wind_speed
 * Description  :     Template coding for tenergy32hub on vscode with platformIO
 * Hardware     :     tenergy32hub
 * Author       :     Tenergy Innovation Co., Ltd.
 * Date         :     27/04/2025
 * Revision     :     1.0
 * Rev1.0       :     Original
 * website      :     http://www.tenergyinnovation.co.th
 * Email        :     uten.boonliam@tenergyinnovation.co.th
 * TEL          :     +66 89-140-7205
 ***********************************************************************/
#include <Arduino.h>
#include <tenergy32hub.h>
#include <esp_task_wdt.h>
#include <esp_system.h> // สำหรับ esp_read_mac
#include <ModbusMaster.h>

/**************************************/
/*          Firmware Version          */
/**************************************/
String version = "0.1";

/**************************************/
/*          Header project            */
/**************************************/
void header_print(void)
{
    Serial.printf("\r\n***********************************************************************\r\n");
    Serial.printf("* Project      :     tenergy32hub_wind_speed\r\n");
    Serial.printf("* Description  :     Template coding for tenergy32hub on vscode with platformIO\r\n");
    Serial.printf("* Hardware     :     tenergy32hub\r\n");
    Serial.printf("* Author       :     Tenergy Innovation Co., Ltd.\r\n");
    Serial.printf("* Date         :     04/07/2022\r\n");
    Serial.printf("* Revision     :     %s\r\n", version);
    Serial.printf("* Rev1.0       :     Origital\r\n");
    Serial.printf("* website      :     http://www.tenergyinnovation.co.th\r\n");
    Serial.printf("* Email        :     uten.boonliam@tenergyinnovation.co.th\r\n");
    Serial.printf("* TEL          :     +66 89-140-7205\r\n");
    Serial.printf("***********************************************************************/\r\n");
}

/**************************************/
/*        define object variable      */
/**************************************/
Tenergy32Hub mcu;
ModbusMaster modbus;     // สร้างอ็อบเจ็กต์ ModbusMaster สำหรับการสื่อสาร Modbus
HardwareSerial rs485(2); // ใช้ UART2 สำหรับ RS485

/**************************************/
/*            GPIO define             */
/**************************************/

/**************************************/
/*       Constand define value        */
/**************************************/
// 10 seconds WDT
#define WDT_TIMEOUT 10

// Modbus Slave ID
#define WIND_DIRECTION_SENSOR_ID 1
#define WIND_SPEED_SENSOR_ID 2

// GPIO define
#define PIN_RX 27 // RX pin for RS485
#define PIN_TX 26 // TX pin for RS485

/**************************************/
/*       eeprom address define        */
/**************************************/

/**************************************/
/*        define global variable      */
/**************************************/

// ตัวแปรสำหรับเก็บชื่อ unitName
String unitName = "";

/**************************************/
/*           define function          */
/**************************************/
float readWindSpeed();

/***********************************************************************
 * FUNCTION:    getUnitNameFromMac
 * DESCRIPTION: สร้างชื่อ unitName จาก MAC Address (6 ตัวหลัง)
 * RETURNED:    String ชื่อบอร์ด tenergy32hub-xxxxxx
 ***********************************************************************/
String getUnitNameFromMac()
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    char macStr[7];
    snprintf(macStr, sizeof(macStr), "%02X%02X%02X", mac[3], mac[4], mac[5]);
    return "tenergy32hub-" + String(macStr);
}

/***********************************************************************
 * FUNCTION:    setup
 * DESCRIPTION: setup process
 * PARAMETERS:  nothing
 * RETURNED:    nothing
 ***********************************************************************/
void setup()
{
    // Initialize serial communication and print the header
    Serial.begin(115200);
    header_print();

    // Initialize and enable the watchdog with a 10-second timeout.
    esp_task_wdt_init(WDT_TIMEOUT, true); // true resets the CPU on WDT timeout
    esp_task_wdt_add(NULL);               // Add current task to watchdog monitoring

    mcu.begin();
    mcu.displayOLEDInfo();
    vTaskDelay(1000);

    // สร้าง unitName จาก MAC Address
    unitName = getUnitNameFromMac();

    // แสดงชื่อ unitName บน Serial และ OLED
    Serial.printf("unitName: %s\r\n", unitName.c_str());
    mcu.displayOLED(unitName.c_str());

    // ตั้งค่า RS485
    Serial.println("Setting RS485 pins...");
    rs485.begin(9600, SERIAL_8N1, PIN_RX, PIN_TX);
}

/***********************************************************************
 * FUNCTION:    loop
 * DESCRIPTION: loop process
 * PARAMETERS:  nothing
 * RETURNED:    nothing
 ***********************************************************************/
void loop()
{
    float _windSpeed = readWindSpeed();
    static uint16_t _counter = 0;
    Serial.printf("Wind Speed[%d]: %.1f m/s\r\n", _counter++, _windSpeed);

    esp_task_wdt_reset();
    vTaskDelay(1000);
}

/***********************************************************************
 * FUNCTION:    readWindSpeed
 * DESCRIPTION: อ่านค่าความเร็วลมจากเซ็นเซอร์ผ่าน Modbus RTU
 * PARAMETERS:  nothing
 * RETURNED:    float ค่าความเร็วลม (m/s)
 ***********************************************************************/
float readWindSpeed()
{
    modbus.begin(WIND_SPEED_SENSOR_ID, rs485);
    uint8_t result = modbus.readHoldingRegisters(0x0001, 1);
    float windSpeed = modbus.getResponseBuffer(0) / 10.0; // ตัวอย่าง: ค่าที่อ่านได้เป็น 0.1 m/s

    String statusLine;
    if (result == modbus.ku8MBSuccess)
    {
        Serial.print("Wind Speed: ");
        Serial.print(windSpeed);
        Serial.println(" m/s");
        statusLine = "Wind Speed: " + String(windSpeed, 1) + " m/s";
    }
    else
    {
        Serial.print("Wind Speed Sensor Error: ");
        switch (result)
        {
        case ModbusMaster::ku8MBIllegalFunction:
            Serial.println("Illegal Function");
            break;
        case ModbusMaster::ku8MBIllegalDataAddress:
            Serial.println("Illegal Data Address");
            break;
        case ModbusMaster::ku8MBIllegalDataValue:
            Serial.println("Illegal Data Value");
            break;
        case ModbusMaster::ku8MBSlaveDeviceFailure:
            Serial.println("Slave Device Failure");
            break;
        case ModbusMaster::ku8MBInvalidSlaveID:
            Serial.println("Invalid Slave ID");
            break;
        case ModbusMaster::ku8MBInvalidFunction:
            Serial.println("Invalid Function");
            break;
        case ModbusMaster::ku8MBResponseTimedOut:
            Serial.println("Response Timed Out");
            break;
        case ModbusMaster::ku8MBInvalidCRC:
            Serial.println("Invalid CRC");
            break;
        default:
            Serial.println("Unknown error");
            break;
        }
        statusLine = "Wind Speed: Error";
    }

    // แสดงผลบน OLED
    // Serial.printf("Wind Speed: %s, Status: %s\r\n", String(windSpeed, 1).c_str(), statusLine.c_str());
    return windSpeed;
}

