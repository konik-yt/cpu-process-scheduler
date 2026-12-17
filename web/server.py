"""Local web server for the scheduler's web menu.

Serves the project folder, so http://localhost:8000/ opens web/index.html, and answers two
requests from that page. Each one starts the real C++ program and types menu choices into it,
the same keys a person would press in the console:

  POST /api/run        {"workload", "choice", "quantum"}  gives back the run the program saved
  POST /api/processes  {"workload"}                       gives back the processes it loaded

Build the scheduler with the README command, then from the project folder run:
  python web/server.py
"""

import json
import os
import re
import subprocess
import sys
from http.server import HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MENU = json.loads((ROOT / "web" / "menu.json").read_text(encoding="utf-8"))
RUN_FILE = ROOT / "runs" / "last-run.json"
PORT = 8000

# The program the README command builds. Set SCHEDULER_EXE to use a build somewhere else.
EXE = Path(os.environ.get("SCHEDULER_EXE", ROOT / ("scheduler.exe" if os.name == "nt" else "scheduler")))


class RunError(Exception):
    """A request the page should show as an error, with what the program printed, if anything."""

    def __init__(self, message, output=""):
        super().__init__(message)
        self.output = output


def run_scheduler(workload, keys):
    """Starts the program on a workload, types keys into its menu and returns what it printed."""
    result = subprocess.run([str(EXE), workload], input=keys, capture_output=True, text=True, cwd=ROOT, timeout=10)
    return result.stdout + result.stderr


def check_menu():
    """Warns if menu.json and the menu the program prints give a choice different names."""
    output = run_scheduler(MENU["workloads"][0], f"{MENU['exit']}\n")
    printed = dict(re.findall(r"^(\d+)\. (.+)$", output, re.MULTILINE))
    expected = {a["choice"]: a["name"] for a in MENU["algorithms"]}
    expected[MENU["showProcesses"]] = "Show processes"
    for choice, name in expected.items():
        if printed.get(str(choice)) != name:
            print(f"Warning: menu.json says choice {choice} is {name!r}, the program says {printed.get(str(choice))!r}")


def check_workload(request):
    """Only workloads listed in menu.json can be run."""
    workload = request.get("workload")
    if workload not in MENU["workloads"]:
        raise RunError("Pick a workload that menu.json lists")
    return workload


def run_algorithm(request):
    workload = check_workload(request)
    algorithm = next((a for a in MENU["algorithms"] if a["choice"] == request.get("choice")), None)
    if algorithm is None:
        raise RunError("Pick an algorithm that menu.json lists")

    keys = f"{algorithm['choice']}\n"
    if algorithm["needsQuantum"]:
        quantum = request.get("quantum")
        if type(quantum) is not int or quantum < 1:
            raise RunError("The quantum must be a whole number of 1 or more")
        keys += f"{quantum}\n"
    keys += f"{MENU['exit']}\n"

    RUN_FILE.unlink(missing_ok=True)  # so an older run is never shown as this one
    output = run_scheduler(workload, keys)
    if not RUN_FILE.exists():
        raise RunError("The program saved no run. If its output shows no error, rebuild it with the README command.", output)
    return {"run": json.loads(RUN_FILE.read_text(encoding="utf-8")), "output": output}


def show_processes(request):
    workload = check_workload(request)
    output = run_scheduler(workload, f"{MENU['showProcesses']}\n{MENU['exit']}\n")
    # Rows of the program's process table: pid, arrival, burst and priority.
    rows = re.findall(r"^\s*(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s*$", output, re.MULTILINE)
    if not rows:
        raise RunError("The program listed no processes", output)
    processes = [{"pid": int(p), "arrival": int(a), "burst": int(b), "priority": int(q)} for p, a, b, q in rows]
    return {"processes": processes, "output": output}


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def do_GET(self):
        if self.path == "/":
            self.send_response(302)
            self.send_header("Location", "/web/index.html")
            self.end_headers()
            return
        super().do_GET()

    def do_POST(self):
        routes = {"/api/run": run_algorithm, "/api/processes": show_processes}
        if self.path not in routes:
            self.reply(404, {"error": "Unknown request"})
            return
        try:
            length = int(self.headers.get("Content-Length", 0))
            request = json.loads(self.rfile.read(length) or b"{}")
            if not isinstance(request, dict):
                raise RunError("The request must be a JSON object")
            self.reply(200, routes[self.path](request))
        except json.JSONDecodeError:
            self.reply(400, {"error": "The request is not valid JSON"})
        except RunError as error:
            self.reply(400, {"error": str(error), "output": error.output})
        except (OSError, subprocess.TimeoutExpired) as error:
            self.reply(500, {"error": f"Could not run {EXE.name}: {error}"})

    def reply(self, status, body):
        data = json.dumps(body).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    if not EXE.exists():
        print(f"{EXE} not found. Build it with the README command first.")
        sys.exit(1)
    check_menu()
    print(f"Scheduler web menu: http://localhost:{PORT}/  (Ctrl+C stops it)")
    # HTTPServer answers one request at a time, so two runs never write runs/last-run.json at once.
    HTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
