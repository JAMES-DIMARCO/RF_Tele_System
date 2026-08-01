import serial, time
import math
from collections import deque
from vpython import box, vector, rate, canvas, color, button
import matplotlib.pyplot as plt

# Serial setup
ser = serial.Serial('COM5', 115200, timeout=1)

# vpython setup
scene = canvas(title='Orientation', width=500, height=500)
board = box(canvas=scene, length=4, height=0.3, width=2, color=color.orange)

# --- Complementary filter state ---
pitch = 0.0
roll = 0.0
yaw = 0.0
last_time = time.time()
ALPHA = 0.9

# --- Reset offsets ---
pitch_offset = 0.0
roll_offset = 0.0
yaw_offset = 0.0

def reset_orientation(b):
    global pitch_offset, roll_offset, yaw_offset
    pitch_offset = pitch
    roll_offset = roll
    yaw_offset = yaw
    print("Orientation reset")

scene.append_to_caption('\n')
button(text="Reset Orientation", bind=reset_orientation)

# --- Acceleration graph setup ---
WINDOW = 200  # number of samples kept on screen
t_buf = deque(maxlen=WINDOW)
ax_buf = deque(maxlen=WINDOW)
ay_buf = deque(maxlen=WINDOW)
az_buf = deque(maxlen=WINDOW)

plt.ion()
fig, (ax_plot, ay_plot, az_plot) = plt.subplots(3, 1, sharex=True, figsize=(6, 6))
fig.suptitle("Acceleration (m/s^2)")

line_ax, = ax_plot.plot([], [], color='r')
line_ay, = ay_plot.plot([], [], color='g')
line_az, = az_plot.plot([], [], color='b')

ax_plot.set_ylabel("X")
ay_plot.set_ylabel("Y")
az_plot.set_ylabel("Z")
az_plot.set_xlabel("Time (s)")

for a in (ax_plot, ay_plot, az_plot):
    a.set_ylim(-20, 20)  # adjust based on your expected accel range

fig.tight_layout()
start_time = time.time()

def update_accel_plot():
    if len(t_buf) < 2:
        return
    line_ax.set_data(t_buf, ax_buf)
    line_ay.set_data(t_buf, ay_buf)
    line_az.set_data(t_buf, az_buf)
    for a in (ax_plot, ay_plot, az_plot):
        a.set_xlim(t_buf[0], t_buf[-1])
    fig.canvas.draw_idle()
    fig.canvas.flush_events()

def parse_line(line):
    parts = line.split(',')
    if len(parts) != 6:
        return None
    return [float(p) for p in parts]

def read_latest_line(ser):
    line = None
    while ser.in_waiting:
        line = ser.readline().decode(errors='ignore').strip()
    return line

def calibrate_gyro_bias(ser, num_samples=200):
    print("Calibrating gyro bias — keep the board still...")
    gx_sum = gy_sum = gz_sum = 0.0
    count = 0
    while count < num_samples:
        line = read_latest_line(ser)
        if not line:
            continue
        values = parse_line(line)
        if values is None:
            continue
        _, _, _, gx, gy, gz = values
        gx_sum += gx
        gy_sum += gy
        gz_sum += gz
        count += 1
    bias = (gx_sum / count, gy_sum / count, gz_sum / count)
    print(f"Calibration done. Bias (gx, gy, gz): {bias}")
    return bias

gx_bias, gy_bias, gz_bias = calibrate_gyro_bias(ser)

frame_count = 0
PLOT_EVERY_N = 3  # redraw matplotlib every N samples, tune if it feels sluggish

while True:
    rate(200)

    line = read_latest_line(ser)
    if not line:
        continue

    ax, ay, az, gx, gy, gz = map(float, line.split(','))

    gx -= gx_bias
    gy -= gy_bias
    gz -= gz_bias

    now = time.time()
    dt = now - last_time
    last_time = now

    accel_pitch = math.degrees(math.atan2(ay, math.sqrt(ax**2 + az**2)))
    accel_roll  = math.degrees(math.atan2(-ax, az))

    pitch = ALPHA * (pitch + gy * dt) + (1 - ALPHA) * accel_pitch
    roll  = ALPHA * (roll  + gx * dt) + (1 - ALPHA) * accel_roll
    yaw   = yaw + gz * dt

    display_pitch = pitch - pitch_offset
    display_roll = roll - roll_offset
    display_yaw = yaw - yaw_offset

    board.up = vector(0, 1, 0)
    board.axis = vector(1, 0, 0)
    board.rotate(angle=math.radians(display_pitch), axis=vector(1, 0, 0))
    board.rotate(angle=math.radians(-display_roll), axis=vector(0, 0, 1))
    board.rotate(angle=math.radians(display_yaw), axis=vector(0, 1, 0))

    # --- update acceleration buffers ---
    t_buf.append(now - start_time)
    ax_buf.append(ax)
    ay_buf.append(ay)
    az_buf.append(az)

    frame_count += 1
    if frame_count % PLOT_EVERY_N == 0:
        update_accel_plot()