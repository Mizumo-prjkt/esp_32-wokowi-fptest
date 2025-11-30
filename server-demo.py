from flask import Flask, request, jsonify
import sqlite3
from datetime import datetime

app = Flask(__name__)

# --- Database Setup (The Anti-Corruption Log) ---
def init_db():
    conn = sqlite3.connect('attendance.db')
    c = conn.cursor()
    # We store the SERVER time, not the device time
    c.execute('''CREATE TABLE IF NOT EXISTS logs
                 (id INTEGER PRIMARY KEY AUTOINCREMENT,
                  student_id INTEGER,
                  device_id TEXT,
                  timestamp DATETIME DEFAULT CURRENT_TIMESTAMP)''')
    conn.commit()
    conn.close()

init_db()

@app.route('/attendance', methods=['POST'])
def log_attendance():
    data = request.json

    if not data or 'student_id' not in data:
        return jsonify({"status": "error", "message": "No ID provided"}), 400

    student_id = data['student_id']
    device_id = data.get('device_id', 'unknown_gate')

    # --- The Core Logic ---
    conn = sqlite3.connect('attendance.db')
    c = conn.cursor()
    c.execute("INSERT INTO logs (student_id, device_id) VALUES (?, ?)",
              (student_id, device_id))
    conn.commit()
    conn.close()

    print(f"[LOGGED] Student: {student_id} | Device: {device_id} | Time: {datetime.now()}")

    return jsonify({"status": "success", "message": "Attendance Verified"}), 200

# Start server on all interfaces so Wokwi can see it
if __name__ == '__main__':
    print("Server running on port 5000...")
    app.run(host='0.0.0.0', port=5000)
