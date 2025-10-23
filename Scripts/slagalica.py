import serial
import random
import string
import time
import threading
import tkinter as tk

# Povezivanje na UART port
ser = serial.Serial("/dev/ttyACM0", 115200, timeout=0.1)

root = tk.Tk()
root.title("Igra - Slagalica")
root.geometry("820x100")
root.resizable(False, False)

CYRILLIC_LETTERS_SUGLASNICI = list("БВГДЂЖЗЈКЛЉМНЊПРСТЋФХЦЧЏШ")
CYRILLIC_LETTERS_SAMOGLASNICI = list("АЕИОУ")

# Lista labela za 12 slova
letters = [tk.Label(root, text="_", font=("Helvetica", 36), width=2) for _ in range(12)]
for i, lbl in enumerate(letters):
    lbl.grid(row=0, column=i, padx=5, pady=40)

current_index = 0
running = True


def update_letters():
    """Nasumično menja trenutno slovo dok ne stigne 'stop'"""
    global current_index, running
    while running:
        # Ako su sva slova zaključana, prekidamo
        if current_index >= len(letters):
            break

        # Nasumično slovo
        if current_index % 2 == 1:
            current_letter = random.choice(CYRILLIC_LETTERS_SAMOGLASNICI)
        else:
            current_letter = random.choice(CYRILLIC_LETTERS_SUGLASNICI)
        letters[current_index].config(text=current_letter)
        time.sleep(0.05)


def serial_listener():
    """Čeka 'stop' sa mikrokontrolera i zaključava slovo"""
    global current_index, running

    while running:
        if ser.in_waiting > 0:
            line = ser.readline().decode(errors="ignore").strip().lower()
            if "stop" in line:
                current_index += 1
                if current_index >= len(letters):
                    running = False
                    print("Sva slova zaključana!")
                    break
        time.sleep(0.05)


def on_close():
    global running
    running = False
    ser.close()
    root.destroy()


# Dve niti — jedna za nasumično menjanje slova, druga za slušanje 'stop' komande
threading.Thread(target=update_letters, daemon=True).start()
threading.Thread(target=serial_listener, daemon=True).start()

root.protocol("WM_DELETE_WINDOW", on_close)
root.mainloop()
