#!/usr/bin/env python3
import serial
import cv2
import numpy as np
import sys
import glob
import struct

FRAME_MARKER = 0xFF
FRAME_START = 0xD8
FRAME_END = 0xD9

def find_port():
    if sys.platform.startswith('win'):
        ports = ['COM%s' % (i + 1) for i in range(256)]
    elif sys.platform.startswith('linux') or sys.platform.startswith('cygwin'):
        ports = glob.glob('/dev/ttyUSB*') + glob.glob('/dev/ttyACM*')
    elif sys.platform.startswith('darwin'):
        ports = glob.glob('/dev/tty.usbserial*') + glob.glob('/dev/tty.usbmodem*')
    else:
        raise EnvironmentError('Unsupported platform')

    for port in ports:
        try:
            s = serial.Serial(port, 115200, timeout=1)
            s.close()
            return port
        except:
            pass
    return None

def read_exactly(ser, n):
    data = bytearray()
    while len(data) < n:
        chunk = ser.read(n - len(data))
        if not chunk:
            return None
        data.extend(chunk)
    return bytes(data)

def receive_frame(ser):
    while True:
        b = ser.read(1)
        if not b:
            return None, None, None
        if b[0] == FRAME_MARKER:
            b2 = ser.read(1)
            if not b2:
                return None, None, None
            if b2[0] == FRAME_START:
                meta = read_exactly(ser, 8)
                if not meta:
                    return None, None, None

                w = struct.unpack_from('<H', meta, 0)[0]
                h = struct.unpack_from('<H', meta, 2)[0]
                temp_raw = struct.unpack_from('<H', meta, 4)[0]
                jpeg_len = struct.unpack_from('<H', meta, 6)[0]

                if jpeg_len == 0 or jpeg_len > 200000:
                    continue

                jpeg_data = read_exactly(ser, jpeg_len)
                if not jpeg_data:
                    return None, None, None

                end = ser.read(2)
                if not end or end[0] != FRAME_MARKER or end[1] != FRAME_END:
                    continue

                temp = temp_raw / 10.0
                return jpeg_data, (w, h, temp)

    return None, None, None

def display_info(frame, w, h, temp):
    overlay = frame.copy()
    h_frame, w_frame = frame.shape[:2]

    info_y = 30
    line_height = 30

    info_lines = [
        f"Resolution: {w}x{h}",
        f"Temperature: {temp:.1f}C" if temp > 0 else "Temperature: N/A",
    ]

    for i, line in enumerate(info_lines):
        y = info_y + i * line_height
        (text_w, text_h), _ = cv2.getTextSize(line, cv2.FONT_HERSHEY_SIMPLEX, 0.6, 2)
        cv2.rectangle(frame, (8, y - text_h - 4), (text_w + 16, y + 4), (0, 0, 0), -1)
        cv2.putText(frame, line, (12, y), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)

def main():
    import glob

    port = None
    if len(sys.argv) > 1:
        port = sys.argv[1]
    else:
        print("Searching for ESP32S3 device...")
        port = find_port()

    if not port:
        print("Error: Could not find ESP32S3 device")
        print("Usage: python viewer.py <port>")
        print("Example: python viewer.py /dev/ttyUSB0")
        sys.exit(1)

    print(f"Connecting to {port}...")

    try:
        ser = serial.Serial(port, 115200, timeout=1)
        print("Connected! Press 'q' to quit")
    except Exception as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    cv2.namedWindow('ESP32S3 Camera', cv2.WINDOW_NORMAL)

    while True:
        frame_data, meta = receive_frame(ser)

        if frame_data:
            nparr = np.frombuffer(frame_data, np.uint8)
            frame = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

            if frame is not None and meta:
                w, h, temp = meta
                display_info(frame, w, h, temp)
                cv2.imshow('ESP32S3 Camera', frame)

        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cv2.destroyAllWindows()
    ser.close()

if __name__ == '__main__':
    main()
