TI84 AI (XIAO ESP32-C3)
/
This project connects a TI-84 calculator to OpenAI using a Seeed Studio XIAO ESP32-C3. The ESP32 acts as a secure hardware bridge between a legacy calculator and modern AI.
The calculator communicates through the native TI link port. The ESP32 handles WiFi, TLS-secured HTTPS, time synchronization, and communication with OpenAI.
/
Architecture
TI-84 - TI link cable - XIAO ESP32-C3 - WiFi - OpenAI API
The ESP32 receives text from the calculator, sends it securely to OpenAI, splits the response into chunks, and sends those chunks back to the calculator.
/
Hardware Required
-> TI-84 calculator
-> 2.5mm TRS (TI link) cable
-> Seeed Studio XIAO ESP32-C3
-> Soldering tools
/
Wiring
On the XIAO ESP32-C3:
Tip -> D2 (GPIO4)
Ring -> D3 (GPIO5)
Sleeve -> GND (GND)
/
/
Software Setup
1. Install PlatformIO
Install VS Code and the PlatformIO extension.
/
2. Clone the Repository
git clone https://github.com/ell-0/TI-GPT-XIAO-ESP32C3
Open the folder in VS Code.
/
3. Configure Credentials
Open src/main.cpp and edit:
/
const char* ssid = "WIFI_NAME";
const char* password = "WIFI_PASSWORD";
const char* apiKey = "sk-OPENAI_KEY";
/
Replace them with your real values. Keep it secret.
/
4. Upload Firmware
Connect the XIAO ESP32-C3 via USB.
/
In PlatformIO click the following:
1. Build
2. Upload
3. Open Serial Monitor
4. Press reset on ESP32
/
You should see:
BOOTING XIAO ESP32-C3
Connecting to WiFi...
WiFi Connected
Time synced
TI Link Ready
If you see that, the device is ready.
/
5. Transfer TI Programs
Use TI Connect or TILP to send the programs from the TiFiles folder to your calculator.
/
Usage
1. Run the WiFi program on the calculator
2. Wait for connection confirmation
3. Run the AI program
4. Enter your question
5. Wait for the response
Responses are automatically chunked to fit the calculator display limits.
/
/
Security Notes
- TLS is validated using NTP time synchronization
- HTTPS communication with OpenAI is encrypted
- Never commit WiFi credentials or API keys
/
Purpose
This project demonstrates:
- Hardware protocol bridging
- Embedded TLS validation
- Secure API communication
- Augmentation of legacy systems