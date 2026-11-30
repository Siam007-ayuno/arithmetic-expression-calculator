"""
Arithmetic Expression Calculator — web interface (Flask).

Team: TEAM interpreter — SAIF SIAM (20244103238), TAMIM MIA (20244103209), Farzana Shanjida Shinzu (20244103115)
Course: CSE 324 Compiler Design (Section 6), BUBT

The real work is done by the C program (calculator.c): lexer -> parser -> AST
-> evaluator. This Flask app is only the front end: it takes an expression
from the browser, runs the C binary with --json, and shows the result,
the tokens, and the parse tree.

Run:
    ./venv/bin/python app.py
Then open http://127.0.0.1:5000 in a browser.
"""

import json
import subprocess
from pathlib import Path

from flask import Flask, render_template, request

app = Flask(__name__)

BASE_DIR = Path(__file__).resolve().parent
CALCULATOR = BASE_DIR / "calculator"   # the compiled C binary

MAX_EXPR_LEN = 200

EXAMPLES = [
    "2+3*4",
    "(2+3)*4",
    "10/4",
    "((1+2)*(3+4))/2",
    "100-25*3",
    "2.5*4+1.5",
    "-5+3",
    "10/(2+3)",
]


def tree_to_text(node, depth=0):
    """Render the JSON parse tree as indented plain text."""
    if node is None:
        return ""
    pad = "    " * depth
    if node["type"] == "NUM":
        line = f"{pad}NUM {node['value']}\n"
    else:
        line = f"{pad}{node['type']}\n"
    if "left" in node:
        line += tree_to_text(node["left"], depth + 1)
    if "right" in node:
        line += tree_to_text(node["right"], depth + 1)
    return line


@app.route("/", methods=["GET", "POST"])
def index():
    expr = ""
    result = None
    tokens = None
    tree_text = None
    error = None

    if request.method == "POST":
        expr = request.form.get("expression", "").strip()

        if not expr:
            error = "Please type an expression first."
        elif len(expr) > MAX_EXPR_LEN:
            error = f"Expression is too long (max {MAX_EXPR_LEN} characters)."
        else:
            try:
                # argv list, no shell: the expression can never run commands.
                proc = subprocess.run(
                    [str(CALCULATOR), "--json", expr],
                    capture_output=True, text=True, timeout=5,
                )
            except (OSError, subprocess.TimeoutExpired):
                error = "The calculator program could not be run."
            else:
                if proc.returncode != 0:
                    # The C program prints a clear error on stderr.
                    error = proc.stderr.strip() or "Could not evaluate."
                else:
                    try:
                        data = json.loads(proc.stdout)
                    except json.JSONDecodeError:
                        error = "Unexpected output from the calculator."
                    else:
                        result = data["result"]
                        tokens = data["tokens"]
                        tree_text = tree_to_text(data["tree"])

    return render_template(
        "index.html",
        expression=expr,
        result=result,
        tokens=tokens,
        tree_text=tree_text,
        error=error,
        examples=EXAMPLES,
    )


if __name__ == "__main__":
    if not CALCULATOR.exists():
        print("ERROR: compile the C program first:  gcc -O2 -o calculator calculator.c")
        raise SystemExit(1)
    app.run(host="127.0.0.1", port=5000, debug=False)
