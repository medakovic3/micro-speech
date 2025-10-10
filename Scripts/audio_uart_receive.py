import serial
import numpy as np
import wave
import time

# Serial port settings
SERIAL_PORT = '/dev/ttyACM0'
BAUD_RATE = 921600
SAMPLES_PER_FRAME = 480
BYTES_PER_SAMPLE = 2
FRAME_SIZE = SAMPLES_PER_FRAME * BYTES_PER_SAMPLE  # 960 bytes
OUTPUT_WAV_FILE = "received_audio.wav"
SAMPLE_RATE = 16000

def main():
    # Increased timeout for more reliable reception
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1.0)
    time.sleep(2)  # Give STM32 time to stabilize
    ser.reset_input_buffer()  # Clear any startup junk
    
    print(f"Opened serial port {SERIAL_PORT} at {BAUD_RATE} baud")
    print(f"Expecting {SAMPLES_PER_FRAME} samples ({FRAME_SIZE} bytes) per frame")
    
    audio_data = []
    total_bytes = 0
    
    try:
        start_time = time.time()
        print("Receiving audio... Press Ctrl+C to stop and save")
        
        while True:
            # Read exactly one frame
            data = ser.read(FRAME_SIZE)
            
            if len(data) > 0:
                if len(data) % 2 != 0:
                    print(f"Warning: Odd number of bytes ({len(data)}), truncating")
                    data = data[:-1]
                
                total_bytes += len(data)
                samples = np.frombuffer(data, dtype=np.int16)
                audio_data.append(samples)
                
                # Progress update every second
                elapsed = time.time() - start_time
                if int(elapsed) % 1 == 0 and len(audio_data) % 10 == 0:
                    print(f"Received {total_bytes} bytes ({elapsed:.1f}s)")
            
    except KeyboardInterrupt:
        print("\nStopping reception and saving WAV file...")
    
    finally:
        ser.close()
    
    if len(audio_data) == 0:
        print("No audio data received.")
        return
    
    # Concatenate all received samples
    all_samples = np.concatenate(audio_data)
    duration = len(all_samples) / SAMPLE_RATE
    
    # Save to WAV file
    with wave.open(OUTPUT_WAV_FILE, 'wb') as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(all_samples.tobytes())
    
    print(f"Saved {len(all_samples)} samples ({duration:.2f} seconds) to {OUTPUT_WAV_FILE}")

if __name__ == "__main__":
    main()