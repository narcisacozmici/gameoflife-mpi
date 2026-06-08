#!/usr/bin/env python3
from flask import Flask, Response, jsonify, request, send_from_directory
import subprocess, os, struct, threading, time, json

app = Flask(__name__, static_folder='.')

BASE_DIR    = os.path.expanduser('~/gameoflife/saptamana4')
BINARY      = os.path.join(BASE_DIR, 'gol_mpi_web')
STATE_FILE  = '/tmp/gol_state.bin'
STATUS_FILE = '/tmp/gol_status.txt'

sim_process  = None
sim_running  = False
sim_lock     = threading.Lock()

@app.route('/api/compile', methods=['POST'])
def compile_program():
    src = os.path.join(BASE_DIR, 'gol_mpi_web.c')
    if not os.path.exists(src):
        return jsonify({'ok': False, 'error': f'Fisier sursa negasit: {src}'}), 404
    cmd = ['mpicc', '-O2', '-o', BINARY, src, '-lm']
    result = subprocess.run(cmd, capture_output=True, text=True, cwd=BASE_DIR)
    if result.returncode != 0:
        return jsonify({'ok': False, 'error': result.stderr})
    return jsonify({'ok': True, 'message': 'Compilat cu succes!'})

@app.route('/api/start', methods=['POST'])
def start_simulation():
    global sim_process, sim_running
    data        = request.get_json(force=True) or {}
    processes   = int(data.get('processes',  2))
    generations = int(data.get('generations',50))
    seed        = int(data.get('seed',       42))
    delay_ms    = int(data.get('delay_ms',  150))
    with sim_lock:
        if sim_running:
            return jsonify({'ok': False, 'error': 'Simulare deja in rulare'})
        if not os.path.exists(BINARY):
            return jsonify({'ok': False, 'error': 'Programul nu e compilat inca!'})
        for f in [STATE_FILE, STATUS_FILE]:
            if os.path.exists(f): os.remove(f)
        cmd = ['mpirun', '--oversubscribe', '-np', str(processes),
               BINARY, str(generations), str(seed), str(delay_ms)]
        sim_process = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                                       stderr=subprocess.PIPE, cwd=BASE_DIR)
        sim_running = True
    def wait_finish():
        global sim_running
        sim_process.wait()
        with sim_lock:
            sim_running = False
    threading.Thread(target=wait_finish, daemon=True).start()
    return jsonify({'ok': True, 'message': f'Pornit cu {processes} procese MPI'})

@app.route('/api/stop', methods=['POST'])
def stop_simulation():
    global sim_process, sim_running
    with sim_lock:
        if sim_process and sim_running:
            sim_process.terminate()
            sim_running = False
    return jsonify({'ok': True})

@app.route('/api/status')
def get_status():
    with sim_lock:
        running = sim_running
    gen, alive, done = 0, 0, False
    if os.path.exists(STATUS_FILE):
        try:
            line = open(STATUS_FILE).read().strip()
            if line.startswith('DONE'):
                done = True; gen = int(line.split()[1])
            else:
                parts = line.split(); gen, alive = int(parts[0]), int(parts[1])
        except: pass
    return jsonify({'running': running, 'gen': gen, 'alive': alive, 'done': done})

@app.route('/api/grid')
def get_grid():
    if not os.path.exists(STATE_FILE):
        return jsonify({'ok': False, 'error': 'Nu exista date inca'})
    try:
        with open(STATE_FILE, 'rb') as f:
            rows, cols, gen = struct.unpack('iii', f.read(12))
            data = list(f.read(rows * cols))
        return jsonify({'ok': True, 'rows': rows, 'cols': cols, 'gen': gen, 'cells': data})
    except Exception as e:
        return jsonify({'ok': False, 'error': str(e)})

@app.route('/api/stream')
def stream():
    def generate():
        last_gen = -1
        while True:
            if not os.path.exists(STATE_FILE):
                time.sleep(0.1)
                yield f"data: {json.dumps({'waiting': True})}\n\n"
                continue
            try:
                with open(STATE_FILE, 'rb') as f:
                    rows, cols, gen = struct.unpack('iii', f.read(12))
                    cells = list(f.read(rows * cols))
                if gen != last_gen:
                    last_gen = gen
                    alive, done = 0, False
                    if os.path.exists(STATUS_FILE):
                        line = open(STATUS_FILE).read().strip()
                        if line.startswith('DONE'):
                            done = True
                        else:
                            parts = line.split()
                            if len(parts) >= 2: alive = int(parts[1])
                    payload = json.dumps({'gen': gen, 'rows': rows, 'cols': cols,
                                          'cells': cells, 'alive': alive, 'done': done})
                    yield f"data: {payload}\n\n"
            except: pass
            time.sleep(0.05)
    return Response(generate(), mimetype='text/event-stream',
                    headers={'Cache-Control': 'no-cache', 'X-Accel-Buffering': 'no'})

@app.route('/')
def index():
    return send_from_directory('.', 'gameoflife.html')

@app.route('/<path:filename>')
def static_files(filename):
    return send_from_directory('.', filename)

if __name__ == '__main__':
    print("=" * 50)
    print("  Conway's Game of Life — Server MPI Web")
    print("  Deschide: http://localhost:5000")
    print("=" * 50)
    app.run(host='0.0.0.0', port=5000, debug=False, threaded=True)
