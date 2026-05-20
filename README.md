# ESP32S3 Decamera

Seeed Studio XIAO ESP32S3 Sense を使用したカメラストリーミングファームウェア。

WiFi (HTTP MJPEG) と USB シリアルの 2 つのモードでカメラ映像をストリーミングできます。

## 対応解像度

| 環境 | 解像度 |
|------|--------|
| `wifi` / `usb` | QVGA (320x240) |
| `wifi_vga` / `usb_vga` | VGA (640x480) |
| `wifi_hd` / `usb_hd` | HD (1280x720) |

## クイックスタート

```bash
# 1. リポジトリをクローン
git clone https://github.com/Aosy0/ESP32S3-Decamera.git
cd ESP32S3-Decamera

# 2. WiFi 設定を編集（USB モードを使う場合はスキップ可）
#    src/main.cpp の ssid / password を環境に合わせて変更

# 3. ビルド & アップロード（例: WiFi QVGA）
pio run -e wifi --target upload

# 4. シリアルモニターで IP アドレスを確認
pio device monitor
```

## セットアップ

### 必要条件

- PlatformIO CLI（`pip install platformio`）— 必須。VSCode 拡張機能でも内部的に CLI が必要です
- Seeed Studio XIAO ESP32S3 Sense を USB で PC に接続

### WiFi 設定

WiFi モードを使用する場合、`src/main.cpp` の以下の箇所を編集してください（USB モードでは不要です）：

```cpp
const char* ssid = "SSID";
const char* password = "password";
```

### ビルド & アップロード

WiFi モード（ブラウザ視聴）:

```bash
pio run -e wifi --target upload       # QVGA (320x240)
pio run -e wifi_vga --target upload   # VGA  (640x480)
pio run -e wifi_hd --target upload    # HD   (1280x720)
```

USB モード（Python ビューア）:

```bash
pio run -e usb --target upload        # QVGA (320x240)
pio run -e usb_vga --target upload    # VGA  (640x480)
pio run -e usb_hd --target upload     # HD   (1280x720)
```

## 使用方法

### WiFi モード

1. ファームウェアをアップロード
2. シリアルモニターで IP アドレスを確認:
   ```bash
   pio device monitor
   ```
3. ブラウザでアクセス: `http://<IPアドレス>`

### USB モード

```bash
pip install -r scripts/requirements.txt
python scripts/viewer.py
```

ポートを明示的に指定する場合:

```bash
python scripts/viewer.py /dev/cu.usbmodem11301
```

`q` キーで終了します。

## ハードウェア要件

- Seeed Studio XIAO ESP32S3 Sense
- OV2640 カメラモジュール（内蔵）
- マイクロ USB ケーブル

## ピン配置

XIAO ESP32S3 Sense のカメラインターフェースは基板内蔵の配線を使用します。

## ライセンス

MIT
